// compilador/analise/modelos.h
#pragma once
#include <string>
#include <vector>
#include "../entrada/config.h"
#include "../entrada/diagnostico.h"

// classe ou função com "<A, B>"
struct ModeloClasse {
    std::string nome;
    std::vector<std::string> parametros;
    std::vector<Token> corpo; // a declaração sem o "<A, B>", até o "}" final
};

inline Token novoIdentificador(const std::string& nome, const Token& base) {
    Token t = base;
    t.tipo = TipoToken::IDENTIFICADOR;
    t.valor = nome;
    return t;
}

// copia pra "corpo" os tokens de "j" até o "}" que fecha o primeiro "{". Devolve a posição seguinte
inline size_t copiarBloco(const std::vector<Token>& entrada, size_t j, ModeloClasse& m) {
    int chaves = 0;
    bool abriu = false;
    while(j < entrada.size() && entrada[j].tipo != TipoToken::FIM_ARQUIVO) {
        if(entrada[j].tipo == TipoToken::ABRE_CHAVE) {
            chaves++;
            abriu = true;
        } else if(entrada[j].tipo == TipoToken::FECHA_CHAVE) {
            chaves--;
        }
        m.corpo.push_back(entrada[j]);
        j++;
        if(abriu && chaves == 0) break;
    }
    if(!abriu || chaves != 0) falhar("modelo '", m.nome, "' não foi fechado");
    return j;
}

// true se t[i] começa "nome<A, B>(...) {": "abre" fica no '('
inline bool ehModeloFuncao(const std::vector<Token>& t, size_t i, std::vector<std::string>& params, size_t& abre) {
    if(t[i].tipo != TipoToken::IDENTIFICADOR || i + 1 >= t.size() || t[i + 1].tipo != TipoToken::MENOR) return false;
    size_t j = i + 2;
    while(j + 1 < t.size() && t[j].tipo == TipoToken::IDENTIFICADOR) {
        params.push_back(t[j].valor);
        j++;
        if(t[j].tipo != TipoToken::VIRGULA) break;
        j++;
    }
    if(params.empty() || j + 1 >= t.size() || t[j].tipo != TipoToken::MAIOR || t[j + 1].tipo != TipoToken::ABRE_PARENTESE) return false;
    abre = j + 1;
    int parenteses = 0;
    for(size_t k = abre; k + 1 < t.size(); k++) {
        if(t[k].tipo == TipoToken::ABRE_PARENTESE) parenteses++;
        else if(t[k].tipo == TipoToken::FECHA_PARENTESE) parenteses--;
        if(parenteses == 0) return t[k + 1].tipo == TipoToken::ABRE_CHAVE;
    }
    return false;
}

// índice em "r" onde começa o tipo de retorno que está no fim de "r"
inline size_t inicioDoRetorno(const std::vector<Token>& r) {
    size_t i = r.size();
    if(i > 0 && r[i - 1].tipo == TipoToken::VEZES) i--;
    if(i > 0 && (r[i - 1].tipo == TipoToken::MAIOR || r[i - 1].tipo == TipoToken::MAIOR_MAIOR)) {
        int niveis = 0;
        while(i > 0) {
            i--;
            if(r[i].tipo == TipoToken::MAIOR) niveis++;
            else if(r[i].tipo == TipoToken::MAIOR_MAIOR) niveis += 2;
            else if(r[i].tipo == TipoToken::MENOR) niveis--;
            if(niveis == 0) break;
        }
    }
    if(i > 0) i--;
    if(i > 0 && r[i - 1].tipo == TipoToken::FINAL) i--;
    return i;
}

struct ModeloMetodo {
    std::string classe;
    ModeloClasse modelo;
};

// um "x.nome<A>(...)" já reescrito, esperando as classes que têm o método "nome"
struct PedidoMetodo {
    std::string receptor; // o que vem antes do '.', ou vazio
    std::string nome;
    std::string nomeGerado;
    std::vector<std::vector<Token>> args;
    Token uso;
};

struct Expansor {
    std::vector<ModeloClasse> modelos;
    std::vector<ModeloMetodo> metodos;
    std::vector<PedidoMetodo> pedidos;
    std::vector<std::string> nomesMetodos;
    std::vector<std::string> classes;
    std::vector<std::pair<std::string, std::vector<Token>>> metodosProntos; // classe e tokens do método
    std::vector<std::string> instanciados;
    std::vector<std::vector<Token>> fila;

    ModeloClasse* buscarModelo(const std::string& nome) {
        for(size_t i = 0; i < modelos.size(); i++) {
            if(modelos[i].nome == nome) return &modelos[i];
        }
        return nullptr;
    }

    bool ehNomeMetodo(const std::string& nome) const {
        return buscarNome(nomesMetodos, nome) >= 0;
    }

    static bool abreClasse(const std::vector<Token>& t, size_t i) {
        return (t[i].tipo == TipoToken::CLASSE || t[i].tipo == TipoToken::ESPACO) && i + 1 < t.size() && t[i + 1].tipo == TipoToken::IDENTIFICADOR;
    }

    // anota o nome dos métodos genéricos, inclusive os de classes genéricas ainda não instanciadas
    void anotarNomesMetodos(const std::vector<Token>& t) {
        for(size_t i = 0; i < t.size(); i++) {
            std::vector<std::string> params;
            size_t abre = 0;
            if(ehModeloFuncao(t, i, params, abre) && !ehNomeMetodo(t[i].valor)) nomesMetodos.push_back(t[i].valor);
        }
    }

    // tira os métodos genéricos de dentro das classes de "entrada" e guarda em "metodos"
    std::vector<Token> extrairMetodos(const std::vector<Token>& entrada) {
        std::vector<Token> resto;
        std::string classe;
        std::string pendente;
        int profundidade = 0;
        int profundidadeClasse = 0;
        size_t i = 0;
        while(i < entrada.size()) {
            std::vector<std::string> params;
            size_t abre = 0;
            if(!classe.empty() && profundidade == profundidadeClasse && ehModeloFuncao(entrada, i, params, abre)) {
                ModeloMetodo mm;
                mm.classe = classe;
                mm.modelo.nome = entrada[i].valor;
                mm.modelo.parametros = params;
                size_t inicio = inicioDoRetorno(resto);
                while(inicio > 0 && (resto[inicio - 1].valor == "estatico" || resto[inicio - 1].valor == "final")) inicio--;
                mm.modelo.corpo.assign(resto.begin() + inicio, resto.end());
                resto.erase(resto.begin() + inicio, resto.end());
                mm.modelo.corpo.push_back(entrada[i]);
                i = copiarBloco(entrada, abre, mm.modelo);
                metodos.push_back(mm);
                continue;
            }
            if(abreClasse(entrada, i)) {
                pendente = entrada[i + 1].valor;
                classes.push_back(pendente);
            } else if(entrada[i].tipo == TipoToken::ABRE_CHAVE) {
                profundidade++;
                if(!pendente.empty()) {
                    classe = pendente;
                    profundidadeClasse = profundidade;
                    pendente.clear();
                }
            } else if(entrada[i].tipo == TipoToken::FECHA_CHAVE) {
                if(profundidade == profundidadeClasse) classe.clear();
                profundidade--;
            }
            resto.push_back(entrada[i]);
            i++;
        }
        return resto;
    }

    // tira as classes e funções genéricas do fluxo e guarda em "modelos"
    std::vector<Token> extrairModelos(std::vector<Token>& entrada) {
        std::vector<Token> resto;
        int profundidade = 0;
        size_t i = 0;
        while(i < entrada.size()) {
            std::vector<std::string> params;
            size_t abre = 0;
            if(profundidade == 0 && ehModeloFuncao(entrada, i, params, abre)) {
                ModeloClasse m;
                m.nome = entrada[i].valor;
                m.parametros = params;
                size_t inicio = inicioDoRetorno(resto);
                m.corpo.assign(resto.begin() + inicio, resto.end());
                resto.erase(resto.begin() + inicio, resto.end());
                m.corpo.push_back(entrada[i]);
                i = copiarBloco(entrada, abre, m);
                modelos.push_back(m);
                continue;
            }
            bool ehClasse = entrada[i].tipo == TipoToken::CLASSE && i + 2 < entrada.size() && entrada[i + 1].tipo == TipoToken::IDENTIFICADOR && entrada[i + 2].tipo == TipoToken::MENOR;
            if(!ehClasse) {
                if(entrada[i].tipo == TipoToken::ABRE_CHAVE) profundidade++;
                else if(entrada[i].tipo == TipoToken::FECHA_CHAVE) profundidade--;
                resto.push_back(entrada[i]);
                i++;
                continue;
            }
            ModeloClasse m;
            m.nome = entrada[i + 1].valor;
            m.corpo.push_back(entrada[i]);
            m.corpo.push_back(entrada[i + 1]);
            size_t j = i + 3;
            while(true) {
                if(j >= entrada.size() || entrada[j].tipo != TipoToken::IDENTIFICADOR) {
                    falhar("esperado nome do parâmetro de tipo em '", m.nome, "'");
                }
                m.parametros.push_back(entrada[j].valor);
                j++;
                if(j < entrada.size() && entrada[j].tipo == TipoToken::VIRGULA) {
                    j++;
                    continue;
                }
                break;
            }
            if(j >= entrada.size() || entrada[j].tipo != TipoToken::MAIOR) {
                falhar("esperado '>' após os parâmetros de tipo de '", m.nome, "'");
            }
            i = copiarBloco(entrada, j + 1, m);
            modelos.push_back(m);
        }
        return resto;
    }

    // lê um tipo em t[j]: palavra de tipo ou nome (com <...> se for modelo), mais "*" opcional.
    // "tipo" recebe os tokens e "parte" o pedaço do nome gerado
    bool lerTipo(std::vector<Token>& t, size_t& j, std::vector<Token>& tipo, std::string& parte) {
        if(j >= t.size()) return false;
        TipoToken tp = t[j].tipo;
        if(ehTokenTipoValor(tp)) {
            tipo.push_back(t[j]);
            parte = t[j].valor;
            j++;
        } else if(tp == TipoToken::IDENTIFICADOR) {
            if(j + 1 < t.size() && t[j + 1].tipo == TipoToken::MENOR && buscarModelo(t[j].valor)) {
                size_t k = j;
                if(!lerUso(t, k, parte)) return false;
                tipo.push_back(novoIdentificador(parte, t[j]));
                j = k;
            } else {
                tipo.push_back(t[j]);
                parte = t[j].valor;
                j++;
            }
        } else {
            return false;
        }
        if(j < t.size() && t[j].tipo == TipoToken::VEZES) {
            tipo.push_back(t[j]);
            parte += "Ptr";
            j++;
        }
        return true;
    }

    // t[i] é o nome e t[i + 1] é '<'. Lê os tipos e deixa "j" depois do '>'
    bool lerArgs(std::vector<Token>& t, size_t i, size_t& j, std::vector<std::vector<Token>>& args, std::string& nomeGerado) {
        nomeGerado = t[i].valor;
        j = i + 2;
        while(true) {
            std::vector<Token> tipo;
            std::string parte;
            if(!lerTipo(t, j, tipo, parte)) return false;
            args.push_back(tipo);
            nomeGerado += "_" + parte;
            if(j < t.size() && t[j].tipo == TipoToken::VIRGULA) {
                j++;
                continue;
            }
            break;
        }
        if(j >= t.size()) return false;
        if(t[j].tipo == TipoToken::MAIOR) {
            j++;
        } else if(t[j].tipo == TipoToken::MAIOR_MAIOR) {
            // "Par<Lista<int>>": o '>>' vira um '>' que sobra pro modelo de fora
            t[j].valor = ">";
            t[j].tipo = TipoToken::MAIOR;
        } else {
            return false;
        }
        return true;
    }

    // uso de classe ou função genérica. Em caso de sucesso, "i" aponta pro token depois do '>'
    bool lerUso(std::vector<Token>& t, size_t& i, std::string& nomeGerado) {
        std::string nome = t[i].valor;
        size_t j = 0;
        std::vector<std::vector<Token>> args;
        if(!lerArgs(t, i, j, args, nomeGerado)) return false;
        instanciar(*buscarModelo(nome), nomeGerado, args, t[i]);
        i = j;
        return true;
    }

    // "com T = Pessoa*, usado em arquivo:linha:coluna"
    std::string descreverInstancia(const ModeloClasse& m, const std::string& rotulo, const std::vector<std::vector<Token>>& args, const Token& uso) {
        std::string texto = "em '" + rotulo + "' com ";
        for(size_t i = 0; i < args.size(); i++) {
            if(i > 0) texto += ", ";
            texto += m.parametros[i] + " = ";
            for(const Token& t : args[i]) texto += t.valor;
        }
        const ArquivoFonte* fonte = RegistroFontes::instancia().obter(uso.arquivo);
        if(fonte) texto += juntar(", usado em ", caminhoCurto(fonte->caminho), ":", uso.linha, ":", uso.coluna);
        return texto;
    }

    void instanciar(ModeloClasse& m, const std::string& nomeGerado, std::vector<std::vector<Token>>& args, const Token& uso) {
        if(buscarNome(instanciados, nomeGerado) >= 0) return;
        instanciados.push_back(nomeGerado);
        if(!m.corpo.empty() && m.corpo[0].tipo == TipoToken::CLASSE) classes.push_back(nomeGerado);
        fila.push_back(expandir(m, m.nome, nomeGerado, args, uso));
    }

    // cria os métodos que os pedidos ainda não têm
    void atenderPedidos() {
        for(size_t p = 0; p < pedidos.size(); p++) {
            const PedidoMetodo& pedido = pedidos[p];
            bool receptorEhClasse = buscarNome(classes, pedido.receptor) >= 0;
            for(size_t i = 0; i < metodos.size(); i++) {
                const ModeloMetodo& mm = metodos[i];
                if(mm.modelo.nome != pedido.nome || (receptorEhClasse && mm.classe != pedido.receptor)) continue;
                std::string chave = mm.classe + "." + pedido.nomeGerado;
                if(buscarNome(instanciados, chave) >= 0) continue;
                instanciados.push_back(chave);
                metodosProntos.push_back({mm.classe, expandir(mm.modelo, mm.classe + "." + mm.modelo.nome, pedido.nomeGerado, pedido.args, pedido.uso)});
            }
        }
    }

    // copia o corpo do modelo trocando os parâmetros de tipo pelos argumentos
    std::vector<Token> expandir(const ModeloClasse& m, const std::string& rotulo, const std::string& nomeGerado, const std::vector<std::vector<Token>>& args, const Token& uso) {
        if(args.size() != m.parametros.size()) {
            throw erroNoToken(ERRO_SEMANTICO, juntar("o modelo '", rotulo, "' espera ", m.parametros.size(), " tipo(s), mas recebeu ", args.size()), uso);
        }
        std::string contexto = descreverInstancia(m, rotulo, args, uso);
        bool ehClasse = !m.corpo.empty() && m.corpo[0].tipo == TipoToken::CLASSE;
        std::vector<int> originais;
        std::vector<int> virtuais;
        std::vector<Token> expandido;
        // cada arquivo do modelo ganha um id próprio desta instância: qualquer erro nesses tokens mostra o contexto
        auto marcar = [&](Token t) {
            size_t k = 0;
            while(k < originais.size() && originais[k] != t.arquivo) k++;
            if(k == originais.size()) {
                originais.push_back(t.arquivo);
                virtuais.push_back(RegistroFontes::instancia().registrarInstancia(t.arquivo, contexto));
            }
            t.arquivo = virtuais[k];
            return t;
        };
        for(size_t i = 0; i < m.corpo.size(); i++) {
            const Token& tk = m.corpo[i];
            if(tk.tipo == TipoToken::IDENTIFICADOR) {
                int p = -1;
                for(size_t k = 0; k < m.parametros.size(); k++) {
                    if(m.parametros[k] == tk.valor) p = (int)k;
                }
                if(p >= 0) {
                    // o tipo assume a posição do "T": o erro aponta pra dentro do modelo
                    for(const Token& arg : args[p]) {
                        Token t = tk;
                        t.tipo = arg.tipo;
                        t.valor = arg.valor;
                        expandido.push_back(marcar(t));
                    }
                    continue;
                }
                bool proximoEhMenor = i + 1 < m.corpo.size() && m.corpo[i + 1].tipo == TipoToken::MENOR;
                bool depoisDePonto = i > 0 && m.corpo[i - 1].tipo == TipoToken::PONTO;
                bool ehUsoDoNome = ehClasse || (i + 1 < m.corpo.size() && m.corpo[i + 1].tipo == TipoToken::ABRE_PARENTESE);
                if(m.nome == tk.valor && ehUsoDoNome && !proximoEhMenor && !depoisDePonto) {
                    expandido.push_back(marcar(novoIdentificador(nomeGerado, tk)));
                    continue;
                }
            }
            expandido.push_back(marcar(tk));
        }
        return expandido;
    }

    // troca cada "Modelo<...>" por "Modelo_..." em "t" e joga o resultado em "saida"
    void reescrever(std::vector<Token>& t, std::vector<Token>& saida) {
        size_t i = 0;
        while(i < t.size()) {
            bool abreTipos = t[i].tipo == TipoToken::IDENTIFICADOR && i + 1 < t.size() && t[i + 1].tipo == TipoToken::MENOR;
            bool depoisDePonto = i > 0 && t[i - 1].tipo == TipoToken::PONTO;
            if(abreTipos && ehNomeMetodo(t[i].valor) && (depoisDePonto || !buscarModelo(t[i].valor))) {
                PedidoMetodo pedido;
                size_t j = 0;
                // só é uso se vier '(' depois do '>': senão é uma comparação
                if(lerArgs(t, i, j, pedido.args, pedido.nomeGerado) && j < t.size() && t[j].tipo == TipoToken::ABRE_PARENTESE) {
                    if(depoisDePonto && saida.size() >= 2) pedido.receptor = saida[saida.size() - 2].valor;
                    pedido.nome = t[i].valor;
                    pedido.uso = t[i];
                    pedidos.push_back(pedido);
                    saida.push_back(novoIdentificador(pedido.nomeGerado, t[i]));
                    i = j;
                    continue;
                }
            }
            if(abreTipos && buscarModelo(t[i].valor)) {
                std::string nomeGerado;
                size_t j = i;
                if(lerUso(t, j, nomeGerado)) {
                    saida.push_back(novoIdentificador(nomeGerado, t[i]));
                    i = j;
                    continue;
                }
            }
            saida.push_back(t[i]);
            i++;
        }
    }
};

// põe "metodo" antes do '}' que fecha a classe "nome". false se ela não está em "t"
inline bool inserirNaClasse(std::vector<Token>& t, const std::string& nome, const std::vector<Token>& metodo) {
    for(size_t i = 0; i < t.size(); i++) {
        if(!Expansor::abreClasse(t, i) || t[i + 1].valor != nome) continue;
        int chaves = 0;
        for(size_t j = i + 2; j < t.size(); j++) {
            if(t[j].tipo == TipoToken::ABRE_CHAVE) {
                chaves++;
            } else if(t[j].tipo == TipoToken::FECHA_CHAVE) {
                chaves--;
                if(chaves == 0) {
                    t.insert(t.begin() + j, metodo.begin(), metodo.end());
                    return true;
                }
            }
        }
    }
    return false;
}

// "Tipo Classe.metodo(params) { ... }" fora da classe: a definição vai pra dentro da classe, no lugar do protótipo
inline void moverMetodosExternos(std::vector<std::vector<Token>*>& arquivos) {
    std::vector<std::pair<std::string, std::vector<Token>>> externos;
    for(size_t a = 0; a < arquivos.size(); a++) {
        const std::vector<Token>& t = *arquivos[a];
        std::vector<Token> resto;
        int profundidade = 0;
        size_t i = 0;
        while(i < t.size()) {
            bool ehExterno = profundidade == 0 && i + 3 < t.size() && t[i].tipo == TipoToken::IDENTIFICADOR && t[i + 1].tipo == TipoToken::PONTO && t[i + 2].tipo == TipoToken::IDENTIFICADOR && t[i + 3].tipo == TipoToken::ABRE_PARENTESE;
            if(ehExterno) {
                size_t k = i + 3;
                int parenteses = 0;
                for(; k + 1 < t.size(); k++) {
                    if(t[k].tipo == TipoToken::ABRE_PARENTESE) parenteses++;
                    else if(t[k].tipo == TipoToken::FECHA_PARENTESE && --parenteses == 0) break;
                }
                ehExterno = k + 1 < t.size() && t[k + 1].tipo == TipoToken::ABRE_CHAVE;
            }
            if(ehExterno) {
                size_t inicio = inicioDoRetorno(resto);
                ModeloClasse m;
                m.nome = t[i].valor + "." + t[i + 2].valor;
                m.corpo.assign(resto.begin() + inicio, resto.end());
                resto.erase(resto.begin() + inicio, resto.end());
                std::string classe = t[i].valor;
                i = copiarBloco(t, i + 2, m);
                externos.push_back({classe, m.corpo});
                continue;
            }
            if(t[i].tipo == TipoToken::ABRE_CHAVE) profundidade++;
            else if(t[i].tipo == TipoToken::FECHA_CHAVE) profundidade--;
            resto.push_back(t[i]);
            i++;
        }
        *arquivos[a] = resto;
    }

    for(const auto& externo : externos) {
        const std::string& classe = externo.first;
        const std::vector<Token>& metodo = externo.second;
        size_t n = 0;
        while(n + 1 < metodo.size() && metodo[n + 1].tipo != TipoToken::ABRE_PARENTESE) n++;
        const std::string nome = metodo[n].valor;
        bool achou = false;
        for(size_t a = 0; a < arquivos.size() && !achou; a++) {
            std::vector<Token>& t = *arquivos[a];
            for(size_t i = 0; i + 1 < t.size() && !achou; i++) {
                if((t[i].tipo != TipoToken::CLASSE && t[i].tipo != TipoToken::ESPACO) || t[i + 1].valor != classe) continue;
                int chaves = 0;
                for(size_t j = i + 2; j < t.size(); j++) {
                    if(t[j].tipo == TipoToken::ABRE_CHAVE) {
                        chaves++;
                    } else if(t[j].tipo == TipoToken::FECHA_CHAVE) {
                        chaves--;
                        if(chaves == 0) {
                            // sem protótipo: entra antes do '}' da classe
                            t.insert(t.begin() + j, metodo.begin(), metodo.end());
                            achou = true;
                            break;
                        }
                    } else if(chaves == 1 && t[j].valor == nome && j + 1 < t.size() && t[j + 1].tipo == TipoToken::ABRE_PARENTESE) {
                        size_t k = j + 1;
                        while(k + 1 < t.size() && t[k].tipo != TipoToken::FECHA_PARENTESE) k++;
                        if(k + 1 >= t.size() || t[k + 1].tipo != TipoToken::PONTO_VIRGULA) continue;
                        std::vector<Token> antes(t.begin(), t.begin() + j);
                        size_t inicio = inicioDoRetorno(antes);
                        t.erase(t.begin() + inicio, t.begin() + k + 2);
                        t.insert(t.begin() + inicio, metodo.begin(), metodo.end());
                        achou = true;
                        break;
                    }
                }
            }
        }
        if(!achou) falhar("classe '", classe, "' não encontrada para o método '", nome, "'");
    }
}

// o último de "arquivos" é o principal: todas as instâncias vão pra ele, sem repetir
inline void expandirModelosTodos(std::vector<std::vector<Token>*>& arquivos) {
    moverMetodosExternos(arquivos);
    Expansor ex;
    std::vector<std::vector<Token>> restos;
    for(size_t i = 0; i < arquivos.size(); i++) restos.push_back(ex.extrairModelos(*arquivos[i]));
    for(const ModeloClasse& m : ex.modelos) ex.anotarNomesMetodos(m.corpo);
    for(size_t i = 0; i < arquivos.size(); i++) ex.anotarNomesMetodos(restos[i]);
    if(ex.modelos.empty() && ex.nomesMetodos.empty()) return;
    for(size_t i = 0; i < arquivos.size(); i++) restos[i] = ex.extrairMetodos(restos[i]);
    std::vector<Token> fins;
    std::vector<std::vector<Token>> saidas(arquivos.size());
    for(size_t i = 0; i < arquivos.size(); i++) {
        fins.push_back(restos[i].back());
        restos[i].pop_back();
        ex.reescrever(restos[i], saidas[i]);
    }
    std::vector<Token>& principal = saidas.back();
    std::vector<std::pair<std::string, std::vector<Token>>> reescritos;
    // as filas crescem durante o laço: uma expansão pode pedir outra
    size_t k = 0;
    size_t n = 0;
    while(true) {
        ex.atenderPedidos();
        if(k < ex.fila.size()) {
            std::vector<Token> expandido = ex.extrairMetodos(ex.fila[k++]);
            ex.reescrever(expandido, principal);
        } else if(n < ex.metodosProntos.size()) {
            std::string classe = ex.metodosProntos[n].first;
            std::vector<Token> expandido = ex.metodosProntos[n++].second;
            std::vector<Token> saida;
            ex.reescrever(expandido, saida);
            reescritos.push_back({classe, saida});
        } else {
            break;
        }
    }
    for(const auto& metodo : reescritos) {
        for(size_t i = 0; i < saidas.size(); i++) {
            if(inserirNaClasse(saidas[i], metodo.first, metodo.second)) break;
        }
    }
    for(size_t i = 0; i < arquivos.size(); i++) {
        saidas[i].push_back(fins[i]);
        *arquivos[i] = saidas[i];
    }
}