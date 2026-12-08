// compilador/ir/carregadorbiblis.h
#pragma once

#include <string>
#include <vector>
#include <stdexcept>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <algorithm>
#include <string.h>
#include <stdlib.h>
#include "../entrada/config.h"
#include "../entrada/ast.h"
#include "../entrada/lexer.h"
#include "../analise/preprocessador.h"
#include "../analise/modelos.h"
#include "../analise/analisador.h"

// tokens de uma biblioteca já lida, esperando a expansão dos modelos e o parse
struct Pendente {
    std::vector<Token> tokens;
    std::string caminhoRelativo;
};

// Localiza, le e faz o parsing dos arquivos .fpb incluidos via "#incluir".
// Não sabe nada sobre IR nem sobre tabelas de funções: só devolve as ASTs
// (Programa) das bibliotecas, na ordem em que foram carregadas(pre-ordem:
// uma biblioteca vem antes das que ela mesma inclui).
//
// DONO das ASTs: o CarregadorBiblis precisa viver até o fim de
// GeradorIR::gerar(), porque GeradorIR::corposFuncoesUsuario guarda
// ponteiros pra dentro dos Programa mantidos aqui.
class CarregadorBiblis {
public:
    std::vector<std::string> caminhosJaIncluidos; // caminhos absolutos ja processados, pra não incluir o mesmo arquivo duas vezes
    std::vector<Programa*> programas; // dono: CarregadorBiblis. mesma ordem de "origens"
    std::vector<std::string> origens; // caminho relativo, como escrito no #incluir, de cada item de "programas"(usado só em mensagens de erro)
    Preprocessador* preprocessador = nullptr;
    std::string raizBiblis = raizBiblisPadrao(); // raiz das bibliotecas, usada nos "~caminho"
    std::vector<Pendente> pendentes; // bibliotecas tokenizadas e ainda não parseadas(só durante prepararPrincipal)

    CarregadorBiblis() = default;

    // o carregador é dono de ponteiros crus: copiar causaria delete duplo.
    CarregadorBiblis(const CarregadorBiblis&) = delete;
    CarregadorBiblis& operator=(const CarregadorBiblis&) = delete;

    ~CarregadorBiblis() {
        for(size_t i = 0; i < programas.size(); i++) {
            delete programas[i];   // Programa é RAII agora: o destructor cuida de tudo
        }
    }

    std::string origem(int i) { return origens[i]; }

    [[noreturn]] void falharAbrir(const std::string& mensagem, const Inclusao* inclusao) {
        if(inclusao) throw ErroCompilacao(ERRO_INCLUSAO, mensagem, inclusao->arquivo, inclusao->linha, inclusao->coluna, inclusao->tam);
        throw std::runtime_error(mensagem);
    }

    bool lerNovaBiblioteca(const std::string& caminhoRelativo, const std::string& diretorioAtual, const Inclusao* inclusao, std::filesystem::path& absoluto, std::string& conteudo) {
        std::filesystem::path caminho = resolverCaminhoInclusao(caminhoRelativo.c_str(), diretorioAtual, raizBiblis);
        std::error_code erroCaminho;
        absoluto = std::filesystem::canonical(caminho, erroCaminho);
        if(erroCaminho) {
            falharAbrir("não foi possível achar a biblioteca '" + caminho.string() + "'", inclusao);
        }
        std::string absolutoStr = absoluto.string();
        if(std::find(caminhosJaIncluidos.begin(), caminhosJaIncluidos.end(), absolutoStr) != caminhosJaIncluidos.end()) return false;

        caminhosJaIncluidos.push_back(absolutoStr);
        std::ifstream arquivo(absoluto);
        if(!arquivo) {
            falharAbrir("não foi possível abrir a biblioteca '" + absolutoStr + "'", inclusao);
        }
        std::stringstream conteudoStream;
        conteudoStream << arquivo.rdbuf();
        conteudo = conteudoStream.str();
        return true;
    }

    void coletar(const std::string& caminhoRelativo, const std::string& diretorioAtual, const Inclusao* inclusao) {
        std::filesystem::path absoluto;
        std::string conteudo;
        if(!lerNovaBiblioteca(caminhoRelativo, diretorioAtual, inclusao, absoluto, conteudo)) return;
        Lexer lexer(conteudo.c_str(), RegistroFontes::instancia().registrar(absoluto.string(), conteudo, true));
        std::vector<Token> tokens = lexer.tokenizar();
        if(preprocessador) tokens = preprocessador->processar(tokens, absoluto.parent_path().string());
        coletarInclusoes(tokens, absoluto.parent_path().string());
        Pendente p;
        p.tokens = std::move(tokens);
        p.caminhoRelativo = caminhoRelativo;
        pendentes.push_back(std::move(p));
    }

    void coletarInclusoes(std::vector<Token>& tokens, const std::string& diretorioAtual) {
        for(size_t i = 0; i + 1 < tokens.size(); i++) {
            if(tokens[i].tipo != TipoToken::INCLUIR || tokens[i + 1].tipo != TipoToken::TEXTO) continue;
            const Token& t = tokens[i + 1];
            Inclusao inclusao;
            inclusao.caminho = t.valor;
            inclusao.linha = t.linha;
            inclusao.coluna = t.coluna;
            inclusao.tam = t.tam;
            inclusao.arquivo = t.arquivo;
            coletar(t.valor, diretorioAtual, &inclusao);
        }
    }

    void prepararPrincipal(std::vector<Token>& tokensPrincipal, const std::string& diretorioPrincipal) {
        coletarInclusoes(tokensPrincipal, diretorioPrincipal);
        std::vector<std::vector<Token>*> arquivos;
        for(size_t i = 0; i < pendentes.size(); i++) arquivos.push_back(&pendentes[i].tokens);
        arquivos.push_back(&tokensPrincipal);
        expandirModelosTodos(arquivos);
        for(size_t i = 0; i < pendentes.size(); i++) {
            Analisador analisador(pendentes[i].tokens);
            Programa* programa = new Programa();
            *programa = analisador.analisar();
            programas.push_back(programa);
            origens.push_back(pendentes[i].caminhoRelativo);
            // Token é RAII agora: nada a fazer aqui
        }
        pendentes.clear();
    }

    void carregar(const std::string& caminhoRelativo, const std::string& diretorioAtual, const Inclusao* inclusao = nullptr) {
        std::filesystem::path caminhoAbsoluto;
        std::string conteudo;
        if(!lerNovaBiblioteca(caminhoRelativo, diretorioAtual, inclusao, caminhoAbsoluto, conteudo)) return;

        Lexer lexer(conteudo.c_str(), RegistroFontes::instancia().registrar(caminhoAbsoluto.string(), conteudo, true));
        std::vector<Token> tokens = lexer.tokenizar();
        if(preprocessador) tokens = preprocessador->processar(tokens, caminhoAbsoluto.parent_path().string());
        Analisador analisador(tokens);

        Programa* bibliotecaPrograma = new Programa();
        *bibliotecaPrograma = analisador.analisar();

        programas.push_back(bibliotecaPrograma);
        origens.push_back(caminhoRelativo);

        std::string diretorioDestaBiblioteca = caminhoAbsoluto.parent_path().string();
        for(size_t i = 0; i < bibliotecaPrograma->inclusoes.size(); i++) {
            carregar(bibliotecaPrograma->inclusoes[i].caminho, diretorioDestaBiblioteca, &bibliotecaPrograma->inclusoes[i]);
        }
        // Token é RAII agora: nada a fazer aqui
    }
};