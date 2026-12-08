// compilador/analise/preprocessador.h
#pragma once
#include <string>
#include <vector>
#include <stdexcept>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <stdlib.h>
#include <string.h>
#include "../entrada/config.h"
#include "../entrada/lexer.h"
#include "../entrada/diagnostico.h"

// raiz das bibliotecas: variável de ambiente FPB_RAIZ, ou "." se não existir.
inline std::string raizBiblisPadrao() {
    const char* amb = getenv("FPB_RAIZ");
    if(amb && amb[0]) return amb;
    return ".";
}

// única fonte de verdade pra resolver o caminho de um "#incluir"(usada aqui e no CarregadorBiblis).
// "~caminho" e "~/caminho" são relativos a "raizBiblis"; qualquer outro é relativo a "diretorioAtual".
inline std::filesystem::path resolverCaminhoInclusao(const char* caminhoRelativo, const std::string& diretorioAtual, const std::string& raizBiblis) {
    if(caminhoRelativo[0] == '~') {
        const char* resto = caminhoRelativo + 1;
        while(*resto == '/') resto++;
        return std::filesystem::path(raizBiblis) / resto;
    }
    return std::filesystem::path(diretorioAtual) / caminhoRelativo;
}

// roda entre o Lexer e o Analisador: guarda cada "#macro NOME ... #macrofim" numa tabela, troca cada uso de NOME pelo corpo e junta textos adjacentes ("a" "b" vira "ab").
// a tabela é única: o arquivo principal e todas as bibliotecas usam a mesma instância, então uma macro definida numa biblioteca vale em quem a inclui.
// pra isso, ao achar "#incluir", o pré-processador varre o arquivo incluído só pra coletar as macros(os tokens dele são descartados, o CarregadorBiblis lê o arquivo de novo).
class Preprocessador {
public:
    std::vector<std::string> nomes;
    std::vector<std::vector<Token>> corpos; // paralelo a nomes
    std::vector<std::string> arquivosVistos; // caminhos absolutos já varridos
    std::vector<std::string> pilha; // macros sendo expandidas agora, pra barrar recursão
    std::vector<std::string> constantesEnum; // "Enum.CONST" de cada constante de enum já vista, em qualquer arquivo
    std::vector<long> valoresEnum; // paralelo a constantesEnum
    std::string raizBiblis = raizBiblisPadrao(); // raiz das bibliotecas, usada nos "~caminho"

    Preprocessador() = default;
    Preprocessador(const Preprocessador&) = delete;
    Preprocessador& operator=(const Preprocessador&) = delete;

    // devolve "entrada" já expandida. "diretorio" resolve os "#incluir" relativos.
    std::vector<Token> processar(std::vector<Token> entrada, const std::string& diretorio) {
        std::vector<Token> saida;
        size_t pos = 0;

        struct BlocoCond {
            bool paiAtivo;
            bool tomou;
            bool temSenao;
            Token origem;
        };
        std::vector<BlocoCond> conds;
        bool ativo = true;

        while(pos < entrada.size()) {
            Token t = entrada[pos];

            if(t.tipo == TipoToken::PRE_SE) {
                Token origem = t;
                pos++;
                bool cond = lerCondicao(entrada, pos, origem);
                conds.push_back({ativo, ativo && cond, false, origem});
                ativo = ativo && cond;
                continue;
            }
            if(t.tipo == TipoToken::PRE_SENAOSE) {
                if(conds.empty() || conds.back().temSenao) throw erroNoToken(ERRO_PRE, "'#senaose' inesperado", t);
                Token origem = t;
                pos++;
                bool cond = lerCondicao(entrada, pos, origem);
                BlocoCond& topo = conds.back();
                bool toma = topo.paiAtivo && !topo.tomou && cond;
                topo.tomou = topo.tomou || toma;
                ativo = toma;
                continue;
            }
            if(t.tipo == TipoToken::PRE_SENAO) {
                if(conds.empty() || conds.back().temSenao) throw erroNoToken(ERRO_PRE, "'#senao' inesperado", t);
                BlocoCond& topo = conds.back();
                topo.temSenao = true;
                ativo = topo.paiAtivo && !topo.tomou;
                pos++;
                continue;
            }
            if(t.tipo == TipoToken::PRE_FIM) {
                if(conds.empty()) throw erroNoToken(ERRO_PRE, "'#sefim' sem '#se'", t);
                ativo = conds.back().paiAtivo;
                conds.pop_back();
                pos++;
                continue;
            }
            if(!ativo) {
                pos++;
                continue;
            }
            if(t.tipo == TipoToken::MACRO) {
                pos = lerMacro(entrada, pos);
                continue;
            }
            if(t.tipo == TipoToken::MACROFIM) {
                throw erroNoToken(ERRO_PRE, "'#macrofim' sem '#macro'", t);
            }
            if(t.tipo == TipoToken::ENUM) registrarEnum(entrada, pos); // só registra: os tokens seguem pro Analisador
            if(t.tipo == TipoToken::INCLUIR && pos + 1 < entrada.size() && entrada[pos + 1].tipo == TipoToken::TEXTO) {
                varrerInclusao(entrada[pos + 1].valor, diretorio);
                saida.push_back(t);
                saida.push_back(entrada[pos + 1]);
                pos += 2;
                continue;
            }
            if(t.tipo == TipoToken::IDENTIFICADOR) {
                long valorEnum;
                if(buscarConstanteEnum(entrada, pos, valorEnum)) {
                    // "Enum.CONST"(3 tokens) vira só o número, na posição de "Enum"
                    t.valor = std::to_string(valorEnum);
                    t.tipo = TipoToken::NUMERO;
                    saida.push_back(t);
                    pos += 3;
                    continue;
                }
                int indice = buscar(t.valor);
                if(indice >= 0) {
                    pilha.push_back(t.valor);
                    expandir(corpos[indice], t, saida);
                    pilha.pop_back();
                    pos++;
                    continue;
                }
            }
            saida.push_back(t);
            pos++;
        }
        if(!conds.empty()) throw erroNoToken(ERRO_PRE, "'#se' sem '#sefim'", conds.back().origem);
        return juntarTextos(saida);
    }

    // índice da macro "nome", ou -1.
    int buscar(const std::string& nome) const {
        return buscarTexto(nomes, nome);
    }

    // macro do compilador: corpo é só o número "valor". Um "#macro" do usuário com o mesmo nome e corpo diferente dá erro de redefinição.
    void defPredefinida(const char* nome, long valor) {
        std::vector<Token> corpo;
        Token t;
        t.tipo = TipoToken::NUMERO;
        t.valor = std::to_string(valor);
        t.linha = 0;
        corpo.push_back(t);
        Token origem;
        origem.tipo = TipoToken::MACRO;
        origem.linha = 0;
        def(nome, corpo, origem);
    }
private:
    // "enum Nome { A, B = 5, C }" a partir de "pos"(no 'enum'): guarda "Nome.A", "Nome.B"... com o valor de cada um, sem consumir token. Enum sem nome ou mal formado fica pro Analisador.
    void registrarEnum(const std::vector<Token>& e, size_t pos) {
        size_t i = pos + 1;
        if(i >= e.size() || e[i].tipo != TipoToken::IDENTIFICADOR) return;
        std::string nomeEnum = e[i].valor;
        i++;
        if(i >= e.size() || e[i].tipo != TipoToken::ABRE_CHAVE) return;
        i++;
        long proximo = 0;
        while(i < e.size() && e[i].tipo == TipoToken::IDENTIFICADOR) {
            const Token& nome = e[i];
            std::string chave = nomeEnum + "." + nome.valor;
            i++;
            if(i < e.size() && e[i].tipo == TipoToken::IGUAL) {
                i++;
                if(i >= e.size() || e[i].tipo != TipoToken::NUMERO) return;
                proximo = strtol(e[i].valor.c_str(), nullptr, 0);
                i++;
            }
            int indice = buscarTexto(constantesEnum, chave);
            if(indice < 0) {
                constantesEnum.push_back(chave);
                valoresEnum.push_back(proximo);
            } else if(valoresEnum[indice] != proximo) {
                throw erroNoToken(ERRO_PRE, "constante '" + chave + "' do enum redefinida com valor diferente", nome);
            }
            proximo++;
            if(i < e.size() && e[i].tipo == TipoToken::VIRGULA) i++;
        }
    }

    // "Enum.CONST" a partir de "pos": true e o valor em "valor" se for uma constante de enum já registrada.
    bool buscarConstanteEnum(const std::vector<Token>& e, size_t pos, long& valor) {
        if(constantesEnum.empty() || pos + 2 >= e.size()) return false;
        if(e[pos + 1].tipo != TipoToken::PONTO || e[pos + 2].tipo != TipoToken::IDENTIFICADOR) return false;
        std::string chave = e[pos].valor + "." + e[pos + 2].valor;
        int indice = buscarTexto(constantesEnum, chave);
        if(indice < 0) return false;
        valor = valoresEnum[indice];
        return true;
    }

    [[noreturn]] static void falharCondicao(const std::vector<Token>& e, size_t i, const Token& diretiva, const std::string& mensagem) {
        if(i < e.size()) throw erroNoToken(ERRO_PRE, mensagem, e[i], notaEncontrado(e[i]));
        throw erroNoToken(ERRO_PRE, mensagem, diretiva);
    }

    // "(NOME)" ou "(!NOME)" a partir de "pos", logo depois da diretiva. Deixa "pos" depois do ')'.
    bool lerCondicao(const std::vector<Token>& e, size_t& pos, const Token& diretiva) {
        std::string formato = "esperado '(NOME)' ou '(!NOME)' após a diretiva";
        size_t i = pos;
        if(i >= e.size() || e[i].tipo != TipoToken::ABRE_PARENTESE) falharCondicao(e, i, diretiva, formato);
        i++;
        bool nega = i < e.size() && e[i].tipo == TipoToken::EXCLAMACAO;
        if(nega) i++;
        if(i >= e.size() || e[i].tipo != TipoToken::IDENTIFICADOR) falharCondicao(e, i, diretiva, formato);
        bool definido = buscar(e[i].valor) >= 0;
        i++;
        if(i >= e.size() || e[i].tipo != TipoToken::FECHA_PARENTESE) falharCondicao(e, i, diretiva, formato);
        i++;
        pos = i;
        return definido != nega;
    }

    static Token copiarToken(const Token& t, const Token& uso) {
        Token c;
        c.tipo = t.tipo;
        c.valor = t.valor;
        c.linha = uso.linha;
        c.coluna = uso.coluna;
        c.tam = uso.tam;
        c.arquivo = uso.arquivo;
        return c;
    }

    static bool mesmoCorpo(const std::vector<Token>& a, const std::vector<Token>& b) {
        if(a.size() != b.size()) return false;
        for(size_t i = 0; i < a.size(); i++) {
            if(a[i].tipo != b[i].tipo || a[i].valor != b[i].valor) return false;
        }
        return true;
    }

    bool pilhaTem(const std::string& nome) const {
        return buscarTexto(pilha, nome) >= 0;
    }

    // lê "#macro NOME corpo #macrofim" a partir de "pos"(no #macro), registra e devolve a posição depois do #macrofim.
    size_t lerMacro(const std::vector<Token>& entrada, size_t pos) {
        Token origem = entrada[pos];
        pos++;
        if(pos >= entrada.size() || entrada[pos].tipo != TipoToken::IDENTIFICADOR) {
            throw erroNoToken(ERRO_PRE, "esperado nome da macro após '#macro'", pos < entrada.size() ? entrada[pos] : origem);
        }
        std::string nome = entrada[pos].valor;
        pos++;

        std::vector<Token> corpo;
        while(true) {
            if(pos >= entrada.size() || entrada[pos].tipo == TipoToken::FIM_ARQUIVO) {
                throw erroNoToken(ERRO_PRE, "macro '" + nome + "' não foi fechada: falta '#macrofim'", origem);
            }
            if(entrada[pos].tipo == TipoToken::MACRO) {
                throw erroNoToken(ERRO_PRE, "'#macro' dentro da macro '" + nome + "'", entrada[pos]);
            }
            if(entrada[pos].tipo == TipoToken::MACROFIM) break;
            corpo.push_back(entrada[pos]);
            pos++;
        }
        pos++;
        def(nome, corpo, origem);
        return pos;
    }

    // registra a macro. Repetir a mesma definição(biblioteca lida duas vezes) é aceito; corpo diferente é erro.
    void def(const std::string& nome, const std::vector<Token>& corpo, const Token& origem) {
        int indice = buscar(nome);
        if(indice >= 0) {
            if(!mesmoCorpo(corpos[indice], corpo)) {
                throw erroNoToken(ERRO_PRE, "macro '" + nome + "' redefinida com corpo diferente", origem);
            }
            return;
        }
        nomes.push_back(nome);
        corpos.push_back(corpo);
    }

    // copia o corpo pra "saida", expandindo macros dentro dele. Os tokens ganham a linha do ponto de uso, pra mensagens de erro apontarem pro lugar certo.
    void expandir(const std::vector<Token>& corpo, const Token& uso, std::vector<Token>& saida) {
        for(size_t i = 0; i < corpo.size(); i++) {
            const Token& t = corpo[i];
            if(t.tipo == TipoToken::IDENTIFICADOR) {
                int indice = buscar(t.valor);
                if(indice >= 0) {
                    if(pilhaTem(t.valor)) {
                        throw erroNoToken(ERRO_PRE, "macro '" + t.valor + "' se referencia a si mesma", uso);
                    }
                    pilha.push_back(t.valor);
                    expandir(corpos[indice], uso, saida);
                    pilha.pop_back();
                    continue;
                }
            }
            saida.push_back(copiarToken(t, uso));
        }
    }

    // junta TEXTO adjacente: "a" "b" vira "ab".
    std::vector<Token> juntarTextos(const std::vector<Token>& entrada) {
        std::vector<Token> saida;
        for(size_t i = 0; i < entrada.size(); i++) {
            const Token& t = entrada[i];
            if(t.tipo == TipoToken::TEXTO && !saida.empty() && saida.back().tipo == TipoToken::TEXTO) {
                saida.back().valor += t.valor;
                continue;
            }
            saida.push_back(t);
        }
        return saida;
    }

    // lê o arquivo incluído só pra registrar as macros dele(e das que ele inclui). Arquivo que não abre é ignorado aqui: o CarregadorBiblis reporta o erro.
    void varrerInclusao(const std::string& caminhoRelativo, const std::string& diretorio) {
        std::error_code erroCaminho;
        std::filesystem::path caminhoAbsoluto = std::filesystem::canonical(resolverCaminhoInclusao(caminhoRelativo.c_str(), diretorio, raizBiblis), erroCaminho);
        if(erroCaminho) return;
        std::string absolutoStr = caminhoAbsoluto.string();

        if(buscarTexto(arquivosVistos, absolutoStr) >= 0) return;
        arquivosVistos.push_back(absolutoStr);

        std::ifstream arquivo(caminhoAbsoluto);
        if(!arquivo) return;
        std::stringstream conteudoStream;
        conteudoStream << arquivo.rdbuf();
        std::string conteudo = conteudoStream.str();

        int idArquivo = RegistroFontes::instancia().registrar(absolutoStr, conteudo, true);
        Lexer lexer(conteudo.c_str(), idArquivo);
        std::vector<Token> tokens = lexer.tokenizar();
        processar(tokens, caminhoAbsoluto.parent_path().string());
    }
};