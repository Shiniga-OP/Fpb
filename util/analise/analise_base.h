// util/analise/analise_base.h
#pragma once
#include "../analisador.h"

inline Programa Analisador::analisar() {
    Programa programa;
    programa.iniciar();
    while(!verificar(TipoToken::FIM_ARQUIVO)) {
        size_t inicio = pos;
        try {
            if(verificar(TipoToken::INCLUIR)) {
                programa.inclusoes.empurrar(analisarInclusao());
            } else if(verificar(TipoToken::LIGAR)) {
                programa.ligacoes.empurrar(analisarInclusao(TipoToken::LIGAR));
            } else if(verificar(TipoToken::ALVO)) {
                programa.alvo = analisarInclusao(TipoToken::ALVO).caminho;
            } else if(verificar(TipoToken::ESPACO)) {
                programa.espacos.empurrar(analisarEspaco());
            } else if(verificar(TipoToken::CLASSE) || verificar(TipoToken::INTERFACE)) {
                analisarClasse(programa);
            } else if(verificar(TipoToken::ENUM)) {
                analisarEnum();
            } else if(verificar(TipoToken::FINAL) || verificar(TipoToken::NULO) || ehTokenTipoValor(atual().tipo) || (verificar(TipoToken::IDENTIFICADOR) && tipoEm(1) == TipoToken::VEZES)) {
                programa.funcoes.empurrar(analisarFuncao());
            } else if(ehAnotacao("exportar") || ehAnotacao("nua") || ehAnotacao("excecao")) {
                // anotações em qualquer ordem antes da declaração: "@exportar", "@nua", "@excecao"
                bool exportar = false;
                bool nua = false;
                bool excecao = false;
                while(true) {
                    if(consumirAnotacao("exportar")) exportar = true;
                    else if(consumirAnotacao("nua")) nua = true;
                    else if(consumirAnotacao("excecao")) excecao = true;
                    else break;
                }
                if(verificar(TipoToken::CLASSE) || verificar(TipoToken::INTERFACE)) {
                    if(nua || excecao) erro("'@nua' e '@excecao' só valem para função");
                    analisarClasse(programa, true);
                } else {
                    DeclaracaoFuncao funcao = analisarFuncao();
                    funcao.ehExportada = exportar;
                    funcao.ehNua = nua;
                    funcao.ehExcecao = excecao;
                    programa.funcoes.empurrar(funcao);
                }
            } else if(ehAnotacao("alinhado")) {
                pos += 2;
                consumir(TipoToken::ABRE_PARENTESE, "esperado '(' depois de '@alinhado'");
                int alinhamento = atoi(consumir(TipoToken::NUMERO, "esperado o alinhamento em bytes, ex: @alinhado(2048)").valor);
                if(alinhamento <= 0 || (alinhamento & (alinhamento - 1)) != 0) {
                    pos--;
                    erro("o alinhamento precisa ser uma potência de 2");
                }
                consumir(TipoToken::FECHA_PARENTESE, "esperado ')' depois do alinhamento");
                if(!verificar(TipoToken::ESTATICO)) erro("'@alinhado' só vale antes de 'estatico'");
                pos++;
                DeclaracaoVariavel global = analisarDeclaracaoVariavel(true);
                global.alinhamento = alinhamento;
                programa.variaveisGlobais.empurrar(global);
            } else if(verificar(TipoToken::ESTATICO)) {
                pos++;
                programa.variaveisGlobais.empurrar(analisarDeclaracaoVariavel(true));
            } else {
                erro("Esperado '#incluir' ou declaração de função");
            }
        } catch(const ErroCompilacao& e) {
            registrarDiagnostico(e);
            sincronizar(inicio, true);
        }
    }
    return programa;
}

inline const Token& Analisador::atual() {
    return tokens[pos];
}

// tipo do token "desl" posições à frente de "pos"; fora do vetor devolve FIM_ARQUIVO.
inline TipoToken Analisador::tipoEm(int desl) {
    size_t i = pos + desl;
    if(i >= (size_t)tokens.tam) return TipoToken::FIM_ARQUIVO;
    return tokens[i].tipo;
}

inline bool Analisador::verificar(TipoToken tipo) {
    return atual().tipo == tipo;
}

inline const Token& Analisador::consumir(TipoToken tipo, const char* mensagemErro) {
    if(!verificar(tipo)) erro(mensagemErro);
    return tokens[pos++];
}

// o ';' final é opcional em quase todo comando.
inline void Analisador::pularPontoVirgula() {
    if(verificar(TipoToken::PONTO_VIRGULA)) pos++;
}

// true se o token atual é "@nome".
inline bool Analisador::ehAnotacao(const char* nome) {
    return verificar(TipoToken::ARROBA) && tipoEm(1) == TipoToken::IDENTIFICADOR && strcmp(tokens[pos + 1].valor, nome) == 0;
}

// consome "@nome" se ele for o atual.
inline bool Analisador::consumirAnotacao(const char* nome) {
    if(!ehAnotacao(nome)) return false;
    pos += 2;
    return true;
}

inline void Analisador::erro(const char* mensagem) {
    throw erroNoToken(ERRO_SINTAXE, mensagem, atual(), notaEncontrado(atual()));
}

inline Inclusao Analisador::analisarInclusao(TipoToken diretiva) {
    pos++;
    const Token& caminho = consumir(TipoToken::TEXTO, "esperado texto entre aspas após a diretiva");
    pularPontoVirgula();
    Inclusao inc;
    inc.caminho = strdup(caminho.valor);
    inc.linha = caminho.linha;
    inc.coluna = caminho.coluna;
    inc.tam = caminho.tam;
    inc.arquivo = caminho.arquivo;
    return inc;
}

inline bool Analisador::ehTokenTipoValor(TipoToken tipo) {
    return tipo == TipoToken::INT || tipo == TipoToken::LONGO || tipo == TipoToken::CAR || tipo == TipoToken::BOOL || tipo == TipoToken::BYTE || tipo == TipoToken::CURTO || tipo == TipoToken::FLUTUANTE || tipo == TipoToken::DOBRO;
}

// consome um tipo de valor(int, longo, car, bool, byte, curto) seguido de "*" opcional, e devolve o TipoVariavel correspondente. "nulo" não entra aqui: cada chamador trata antes.
inline TipoVariavel Analisador::analisarTipoValor(const char* mensagemErro) {
    TipoToken base = atual().tipo;
    if(!ehTokenTipoValor(base)) erro(mensagemErro);
    pos++;
    TipoVariavel tipo;
    if(base == TipoToken::INT) tipo = TipoVariavel::INT;
    else if(base == TipoToken::LONGO) tipo = TipoVariavel::LONGO;
    else if(base == TipoToken::CAR) tipo = TipoVariavel::CAR;
    else if(base == TipoToken::FLUTUANTE) tipo = TipoVariavel::FLUTUANTE;
    else if(base == TipoToken::DOBRO) tipo = TipoVariavel::DOBRO;
    else if(base == TipoToken::BOOL) tipo = TipoVariavel::BOOL;
    else if(base == TipoToken::BYTE) tipo = TipoVariavel::BYTE;
    else tipo = TipoVariavel::CURTO;
    if(verificar(TipoToken::VEZES)) {
        pos++;
        tipo = ponteiroDoTipo(tipo);
        // "car**": único ponteiro duplo(argv/env). Só car* ganha o segundo '*'
        if(tipo == TipoVariavel::CAR_PONTEIRO && verificar(TipoToken::VEZES)) {
            pos++;
            return TipoVariavel::CAR_PONTEIRO2;
        }
    }
    return tipo;
}

// pula tokens até um ponto seguro pra voltar a analisar depois de um erro. "inicio" é onde o trecho começou: serve pra contar as chaves e parênteses já abertos.
// topo: recomeça depois do '}' ou ';' que fecha a declaração, ou numa diretiva(#incluir, #espaco...).
// senão(dentro de bloco): recomeça depois do ';' ou '}' do comando, ou num comando novo, e para ANTES do '}' que fecha o bloco.
// sempre anda pelo menos um token, então o laço de quem chama nunca trava.
inline void Analisador::sincronizar(size_t inicio, bool topo) {
    int chaves = 0;
    int parenteses = 0;
    for(size_t i = inicio; i < pos && i < (size_t)tokens.tam; i++) {
        TipoToken t = tokens[i].tipo;
        if(t == TipoToken::ABRE_CHAVE) chaves++;
        else if(t == TipoToken::FECHA_CHAVE && chaves > 0) chaves--;
        else if(t == TipoToken::ABRE_PARENTESE) parenteses++;
        else if(t == TipoToken::FECHA_PARENTESE && parenteses > 0) parenteses--;
    }
    bool primeiro = pos == inicio;
    while(!verificar(TipoToken::FIM_ARQUIVO)) {
        TipoToken t = atual().tipo;
        if(!primeiro) {
            if(chaves == 0 && parenteses == 0) {
                if(topo && (t == TipoToken::INCLUIR || t == TipoToken::LIGAR || t == TipoToken::ALVO || t == TipoToken::ESPACO || t == TipoToken::CLASSE || t == TipoToken::INTERFACE || t == TipoToken::ENUM)) return;
                if(!topo && (t == TipoToken::SE || t == TipoToken::ENQUANTO || t == TipoToken::POR || t == TipoToken::RETORNE || t == TipoToken::APAGAR || t == TipoToken::PARE || t == TipoToken::CONTINUE || t == TipoToken::TENTAR || t == TipoToken::LANCAR)) return;
            }
            if(!topo && t == TipoToken::FECHA_CHAVE && chaves == 0) return;
        }
        primeiro = false;
        pos++;
        if(t == TipoToken::ABRE_CHAVE) {
            chaves++;
        } else if(t == TipoToken::ABRE_PARENTESE) {
            parenteses++;
        } else if(t == TipoToken::FECHA_PARENTESE) {
            if(parenteses > 0) parenteses--;
        } else if(t == TipoToken::FECHA_CHAVE) {
            if(chaves > 0) chaves--;
            if(chaves == 0 && parenteses == 0) return;
        } else if(t == TipoToken::PONTO_VIRGULA && chaves == 0 && parenteses == 0) {
            return;
        }
    }
}

// um comando de um bloco: se der erro, registra, pula pro próximo comando e segue.
inline void Analisador::analisarComandoSeguro(Vetor<Comando>& corpo) {
    size_t inicio = pos;
    try {
        corpo.empurrar(analisarComando());
    } catch(const ErroCompilacao& e) {
        registrarDiagnostico(e);
        sincronizar(inicio, false);
    }
}