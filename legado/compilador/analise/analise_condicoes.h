// compilador/analise/analise_condicoes.h
#pragma once
#include "analisador.h"

// analisa um dos seis operadores de comparacao aceitos na condicao de
// "se"/"enquanto": ==, !=, >, <, >=, <=. Extraida numa funcao unica pra
// nao duplicar a mesma lista em analisarSe e analisarEnquanto.
struct ParComparacao {
    TipoToken token;
    OperadorComparacao operador;
};

// operador de comparação do token, se o token for um dos seis.
inline bool operadorDoToken(TipoToken token, OperadorComparacao& operador) {
    static const ParComparacao tabela[] = {
        {TipoToken::IGUAL_IGUAL, OperadorComparacao::IGUAL},
        {TipoToken::DIFERENTE, OperadorComparacao::DIFERENTE},
        {TipoToken::MAIOR_IGUAL, OperadorComparacao::MAIOR_IGUAL},
        {TipoToken::MENOR_IGUAL, OperadorComparacao::MENOR_IGUAL},
        {TipoToken::MAIOR, OperadorComparacao::MAIOR},
        {TipoToken::MENOR, OperadorComparacao::MENOR},
    };
    for(const ParComparacao& par : tabela) {
        if(par.token == token) {
            operador = par.operador;
            return true;
        }
    }
    return false;
}

inline OperadorComparacao Analisador::analisarOperadorComparacao(const char* nomeConstrucao) {
    OperadorComparacao operador = OperadorComparacao::IGUAL;
    if(operadorDoToken(atual().tipo, operador)) {
        pos++;
        return operador;
    }
    std::string msg = std::string("esperado '==', '!=', '>', '<', '>=' ou '<=' na condição do '") + nomeConstrucao + "'";
    erro(msg.c_str());
}

inline bool Analisador::ehTokenComparacao(TipoToken tipo) {
    OperadorComparacao ignorado;
    return operadorDoToken(tipo, ignorado);
}

// "(" no início de uma condição: agrupamento de condição, "(a == 1 || b == 2)", ou início de uma expressão, "(c % d) == 0" / "(int)x == 0"?
// Conversão de tipo é sempre expressão. Senão, acha o ")" correspondente: se logo depois vem um operador de comparação, é expressão.
inline bool Analisador::ehCondicaoAgrupada() {
    TipoToken seguinte = tipoEm(1);
    if(seguinte == TipoToken::NULO || ehTokenTipoValor(seguinte)) return false;
    int profundidade = 0;
    size_t i = pos;
    while(tokens[i].tipo != TipoToken::FIM_ARQUIVO) {
        if(tokens[i].tipo == TipoToken::ABRE_PARENTESE) profundidade++;
        else if(tokens[i].tipo == TipoToken::FECHA_PARENTESE) {
            profundidade--;
            if(profundidade == 0) break;
        }
        i++;
    }
    if(tokens[i].tipo == TipoToken::FIM_ARQUIVO) return false;
    TipoToken depois = tokens[i + 1].tipo;
    return depois == TipoToken::FECHA_PARENTESE || depois == TipoToken::OU_OU || depois == TipoToken::TAMBEM_TAMBEM || depois == TipoToken::PONTO_VIRGULA || depois == TipoToken::INTERROGACAO;
}

inline Condicao Analisador::montarCondicaoLogica(Condicao::Tipo tipo, const Condicao& esq, const Condicao& dir) {
    Condicao c;
    c.tipo = tipo;
    c.condEsquerda = new Condicao(esq);
    c.condDireita = new Condicao(dir);
    return c;
}

// condicao := e ("||" e)*
inline Condicao Analisador::analisarCondicao(const char* nomeConstrucao) {
    Condicao esq = analisarCondicaoE(nomeConstrucao);
    while(verificar(TipoToken::OU_OU)) {
        pos++;
        Condicao dir = analisarCondicaoE(nomeConstrucao);
        esq = montarCondicaoLogica(Condicao::Tipo::OU, esq, dir);
    }
    return esq;
}

// e := base ("&&" base)*
inline Condicao Analisador::analisarCondicaoE(const char* nomeConstrucao) {
    Condicao esq = analisarCondicaoBase(nomeConstrucao);
    while(verificar(TipoToken::TAMBEM_TAMBEM)) {
        pos++;
        Condicao dir = analisarCondicaoBase(nomeConstrucao);
        esq = montarCondicaoLogica(Condicao::Tipo::E, esq, dir);
    }
    return esq;
}

inline OperadorComparacao inverterOperadorComparacao(OperadorComparacao operador) {
    if(operador == OperadorComparacao::IGUAL) return OperadorComparacao::DIFERENTE;
    if(operador == OperadorComparacao::DIFERENTE) return OperadorComparacao::IGUAL;
    if(operador == OperadorComparacao::MAIOR) return OperadorComparacao::MENOR_IGUAL;
    if(operador == OperadorComparacao::MENOR) return OperadorComparacao::MAIOR_IGUAL;
    if(operador == OperadorComparacao::MAIOR_IGUAL) return OperadorComparacao::MENOR;
    return OperadorComparacao::MAIOR;
}

// "!cond" sem nó novo: inverte o operador da comparação e, em E/OU, aplica De Morgan(E vira OU, OU vira E, nos dois lados).
inline void negarCondicao(Condicao& cond) {
    if(cond.tipo == Condicao::Tipo::COMPARACAO) {
        cond.operador = inverterOperadorComparacao(cond.operador);
        return;
    }
    negarCondicao(*cond.condEsquerda);
    negarCondicao(*cond.condDireita);
    cond.tipo = (cond.tipo == Condicao::Tipo::E) ? Condicao::Tipo::OU : Condicao::Tipo::E;
}

// base := "(" condicao ")" | expressao OP expressao | expressao
inline Condicao Analisador::analisarCondicaoBase(const char* nomeConstrucao) {
    if(verificar(TipoToken::EXCLAMACAO)) {
        pos++;
        Condicao interna = analisarCondicaoBase(nomeConstrucao);
        negarCondicao(interna);
        return interna;
    }
    if(verificar(TipoToken::ABRE_PARENTESE) && ehCondicaoAgrupada()) {
        pos++;
        Condicao interna = analisarCondicao(nomeConstrucao);
        consumir(TipoToken::FECHA_PARENTESE, "esperado ')' para fechar a condição agrupada");
        return interna;
    }
    Condicao c;
    c.tipo = Condicao::Tipo::COMPARACAO;
    c.esquerda = analisarExpressaoSemTernario();
    if(!ehTokenComparacao(atual().tipo)) {
        // sem operador: "se(sim())" vale "se(sim() != 0)"(qualquer valor diferente de zero é verdadeiro)
        c.operador = OperadorComparacao::DIFERENTE;
        c.direita.tipo = Expressao::Tipo::NUMERO_LITERAL;
        c.direita.valor = "0";
        return c;
    }
    c.operador = analisarOperadorComparacao(nomeConstrucao);
    c.direita = analisarExpressaoSemTernario();
    return c;
}