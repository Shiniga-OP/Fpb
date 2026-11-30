// util/analise/analise_atribuicoes.h
#pragma once
#include "../analisador.h"

// "x op= e", "x++" e "x--": devolve "lido OP operando", com o token do operador já consumido. Em "++"/"--" o operando é 1; senão é a expressão que vem a seguir.
inline Expressao Analisador::montarOperacaoComposta(TipoToken op, const Expressao& lido) {
    Expressao operando;
    if(op == TipoToken::MAIS_MAIS || op == TipoToken::MENOS_MENOS) operando = montarNumeroLiteral("1");
    else operando = analisarExpressaoAditiva();
    Expressao binaria;
    binaria.tipo = Expressao::Tipo::BINARIA;
    binaria.valor = nullptr;
    binaria.operadorAritmetico = operadorDaAtribuicaoComposta(op);
    binaria.esquerda = new Expressao(lido);
    binaria.direita = new Expressao(operando);
    return binaria;
}

// monta "destino = destino OP 1" (nó ATRIBUICAO, que devolve o valor NOVO).
inline Expressao Analisador::montarIncremento(const Expressao& destino, OperadorAritmetico op) {
    if(!ehExpressaoPura(destino)) erro("'++'/'--' não aceita destino com efeito colateral (ex: a[f()]++ ou a[i++]++): use uma variável auxiliar");
    Expressao nova;
    nova.tipo = Expressao::Tipo::BINARIA;
    nova.valor = nullptr;
    nova.operadorAritmetico = op;
    nova.esquerda = new Expressao(clonarExpressaoPura(destino));
    nova.direita = new Expressao(montarNumeroLiteral("1"));
    Expressao atrib;
    atrib.tipo = Expressao::Tipo::ATRIBUICAO;
    atrib.valor = nullptr;
    atrib.esquerda = new Expressao(destino);
    atrib.direita = new Expressao(nova);
    return atrib;
}

// "x++" / "x--" pós-fixo: devolve o valor ANTIGO, ou seja, "(x = x + 1) - 1".
inline Expressao Analisador::analisarPosfixo(Expressao base) {
    if((verificar(TipoToken::MAIS_MAIS) || verificar(TipoToken::MENOS_MENOS)) && ehDestinoAtribuicao(base)) {
        bool soma = verificar(TipoToken::MAIS_MAIS);
        pos++;
        Expressao atrib = montarIncremento(base, soma ? OperadorAritmetico::SOMA : OperadorAritmetico::SUBTRACAO);
        Expressao antigo;
        antigo.tipo = Expressao::Tipo::BINARIA;
        antigo.valor = nullptr;
        antigo.operadorAritmetico = soma ? OperadorAritmetico::SUBTRACAO : OperadorAritmetico::SOMA;
        antigo.esquerda = new Expressao(atrib);
        antigo.direita = new Expressao(montarNumeroLiteral("1"));
        return antigo;
    }
    return base;
}

// analisa: nome[indice] = expressao;
inline AtribuicaoIndexada Analisador::analisarAtribuicaoIndexada() {
    AtribuicaoIndexada atr;
    atr.iniciar();
    const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado nome do ponteiro");
    atr.nome = strdup(nome.valor);
    if(verificar(TipoToken::PONTO)) {
        pos++;
        const Token& campo = consumir(TipoToken::IDENTIFICADOR, "esperado nome do campo após '.'");
        atr.campo = strdup(campo.valor);
    }
    consumir(TipoToken::ABRE_COLCHETE, "esperado '[' após nome do ponteiro");
    atr.indice = analisarExpressaoAditiva();
    consumir(TipoToken::FECHA_COLCHETE, "esperado ']' após índice");
    
    TipoToken op = atual().tipo;
    if(op == TipoToken::IGUAL) {
        pos++;
        atr.valor = analisarExpressaoAditiva();
    } else if(ehTokenReatribuicao(op)) {
        // "a[i] += e" / "a[i]++" viram "a[i] = a[i] op e"
        if(!ehExpressaoPura(atr.indice)) erro("operador composto em posição de array exige índice sem efeito colateral");
        pos++;
        Expressao ponteiro;
        if(atr.campo) {
            ponteiro = montarAcessoCampo(atr.nome, atr.campo);
        } else {
            ponteiro.tipo = Expressao::Tipo::IDENTIFICADOR;
            ponteiro.valor = strdup(atr.nome);
        }
        Expressao lido;
        lido.tipo = Expressao::Tipo::INDEXACAO;
        lido.valor = nullptr;
        lido.esquerda = new Expressao(ponteiro);
        lido.direita = new Expressao(clonarExpressaoPura(atr.indice));
        atr.valor = montarOperacaoComposta(op, lido);
    } else {
        erro("esperado '=' ou operador composto na atribuição indexada");
    }
    if(verificar(TipoToken::PONTO_VIRGULA)) {
        consumir(TipoToken::PONTO_VIRGULA, "esperado ';' após atribuição indexada");
    }
    return atr;
}

// analisa: nome.campo = expressao;(ou +=, -=, ++, --, &=, |=, ^=, <<=, >>=, desdobrados como em analisarReatribuicao)
inline AtribuicaoCampo Analisador::analisarAtribuicaoCampo() {
    AtribuicaoCampo atr;
    atr.iniciar();
    const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado nome da variável");
    atr.nome = strdup(nome.valor);
    consumir(TipoToken::PONTO, "esperado '.' após nome da variável");
    const Token& campo = consumir(TipoToken::IDENTIFICADOR, "esperado nome do campo após '.'");
    atr.campo = strdup(campo.valor);
    TipoToken op = atual().tipo;
    if(op == TipoToken::IGUAL) {
        pos++;
        atr.valor = analisarExpressaoAditiva();
    } else if(ehTokenReatribuicao(op)) {
        pos++;
        atr.valor = montarOperacaoComposta(op, montarAcessoCampo(atr.nome, atr.campo));
    } else {
        erro("esperado '=', '+=', '-=', '*=', '%=', '/=', '++', '--' ou operador de bit composto na atribuição de campo");
    }
    if(verificar(TipoToken::PONTO_VIRGULA)) {
        consumir(TipoToken::PONTO_VIRGULA, "esperado ';' após atribuição de campo");
    }
    return atr;
}

// analisa: nome = expressao;
inline Reatribuicao Analisador::analisarReatribuicao() {
    Reatribuicao reat;
    reat.iniciar();
    const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado nome da variável");
    reat.nome = strdup(nome.valor);
    TipoToken op = atual().tipo;
    if(op == TipoToken::IGUAL) {
        pos++;
        reat.valor = analisarExpressaoAditiva();
    } else if(ehTokenReatribuicao(op)) {
        // "x += e" vira "x = x + e"; "x++" vira "x = x + 1" (idem pra -=, -- e os de bit: &=, |=, ^=, <<=, >>=): sem nó novo na AST.
        pos++;
        Expressao variavel;
        variavel.tipo = Expressao::Tipo::IDENTIFICADOR;
        variavel.valor = strdup(reat.nome);
        reat.valor = montarOperacaoComposta(op, variavel);
    } else {
        erro("esperado '=', '+=', '*=', '%=', '/=', '-=', '&=', '|=', '^=', '<<=', '>>=', '++' ou '--' na reatribuição");
    }
    if(verificar(TipoToken::PONTO_VIRGULA)) {
        consumir(TipoToken::PONTO_VIRGULA, "esperado ';' após reatribuição");
    }
    return reat;
}

// true se "tipo" pode vir logo depois do nome numa reatribuição: =, +=, -=, ++, --, &=, |=, ^=, <<=, >>=.
inline bool Analisador::ehTokenReatribuicao(TipoToken tipo) {
    return tipo == TipoToken::IGUAL || tipo == TipoToken::MAIS_IGUAL || tipo == TipoToken::MENOS_IGUAL || tipo == TipoToken::MAIS_MAIS || tipo == TipoToken::MENOS_MENOS || ehAtribuicaoComposta(tipo);
}