// util/analise/analise_declaracoes.h
#pragma once
#include "../analisador.h"

// lê "v1, v2, ... }" de uma lista de inicialização(o '{' já foi consumido por quem chama) e marca temLista.
inline void Analisador::analisarListaInicial(DeclaracaoVariavel& decl) {
    while(!verificar(TipoToken::FECHA_CHAVE)) {
        decl.listaInicial.empurrar(analisarExpressaoAditiva());
        if(verificar(TipoToken::VIRGULA)) pos++;
    }
    consumir(TipoToken::FECHA_CHAVE, "esperado '}' para fechar a lista de inicialização");
    decl.temLista = true;
}

// analisa: int nome = expressao; ou car nome = expressao;(caractere) ou car* nome = expressao;(ponteiro de texto)
inline DeclaracaoVariavel Analisador::analisarDeclaracaoVariavel(bool global) {
    DeclaracaoVariavel decl;
    decl.iniciar();
    if(verificar(TipoToken::FINAL)) {
        pos++;
        decl.ehFinal = true;
    }
    if(verificar(TipoToken::NULO)) {
        pos++;
        consumir(TipoToken::VEZES, "esperado '*' apos 'nulo' na declaração de variável(nulo sozinho nao e' um tipo de valor valido)");
        decl.tipo = TipoVariavel::NULO_PONTEIRO;
    } else if(verificar(TipoToken::IDENTIFICADOR)) {
        // "Nome nome" = espaço por valor(corpo no frame); "Nome* nome" = ponteiro pra espaço.
        decl.nomeEspaco = strdup(atual().valor);
        pos++;
        if(verificar(TipoToken::VEZES)) {
            pos++;
            decl.tipo = TipoVariavel::ESPACO_PONTEIRO;
        } else {
            decl.tipo = TipoVariavel::ESPACO;
        }
    } else {
        decl.tipo = analisarTipoValor("esperado 'int', 'longo', 'car', 'bool', 'byte' ou 'curto' no início da declaração de variável");
    }
    bool ehArray = false;
    int tamArray = 0;
    if(verificar(TipoToken::ABRE_COLCHETE)) {
        pos++;
        const Token& tam = consumir(TipoToken::NUMERO, "esperado tamanho do array");
        tamArray = atoi(tam.valor);
        consumir(TipoToken::FECHA_COLCHETE, "esperado ']' após tamanho do array");
        ehArray = true;
    }
    const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado nome da variável");
    decl.nome = strdup(nome.valor);
    if(decl.ehFinal) {
        if(ehArray) erro("'final' não vale para array");
        if(decl.tipo == TipoVariavel::ESPACO || decl.tipo == TipoVariavel::ESPACO_PONTEIRO) erro("'final' só vale para tipos de valor e ponteiros de valor");
    }
    if(ehArray) {
        decl.tamArray = tamArray;
        TipoVariavel tipoArray = ponteiroDoTipo(decl.tipo);
        if(tipoArray == decl.tipo) erro("array só aceita int, longo, car, bool, byte, curto, flu ou dobro");
        decl.tipo = tipoArray;
        decl.ehArray = true;
        if(verificar(TipoToken::IGUAL)) {
            // "flu[2] x = { 1f, 1f };": cada valor vira uma escrita no elemento; os que faltam ficam zerados
            pos++;
            consumir(TipoToken::ABRE_CHAVE, "array só pode ser inicializado com uma lista: { valor1, valor2, ... }");
            analisarListaInicial(decl);
            if(decl.listaInicial.tam > tamArray) erro("a lista de inicialização tem mais valores que o tamanho do array");
        }
        pularPontoVirgula();
        return decl;
    }
    if(decl.tipo == TipoVariavel::ESPACO) {
        // espaço por valor: "Nome nome;"(campos sem valor) ou "Nome nome = { e1, e2, ... };"
        if(!verificar(TipoToken::IGUAL)) {
            pularPontoVirgula();
            return decl;
        }
        pos++;
        if(!verificar(TipoToken::ABRE_CHAVE)) {
            // "Nome nome = expr;": a expressão fica sozinha em listaInicial(temLista continua false). O GeradorIR chama o construtor "Nome_criar" ou copia, se expr for outro espaço do mesmo tipo.
            decl.listaInicial.empurrar(analisarExpressaoAditiva());
            pularPontoVirgula();
            return decl;
        }
        pos++;
        analisarListaInicial(decl);
        pularPontoVirgula();
        return decl;
    }
    if(decl.tipo == TipoVariavel::ESPACO_PONTEIRO && verificar(TipoToken::IGUAL) && tipoEm(1) == TipoToken::ABRE_CHAVE) {
        pos += 2;
        analisarListaInicial(decl);
        pularPontoVirgula();
        return decl;
    }
    if(global && decl.tipo == TipoVariavel::ESPACO_PONTEIRO && (verificar(TipoToken::PONTO_VIRGULA) || (verificar(TipoToken::IGUAL) && tipoEm(1) == TipoToken::NULO))) {
        // "estatico Nome* x;" e "estatico Nome* x = nulo;": ponteiro global começa nulo(0)
        if(verificar(TipoToken::IGUAL)) pos += 2;
        pularPontoVirgula();
        decl.valorInicial = montarNumeroLiteral("0");
        return decl;
    }
    if(global && !decl.ehFinal && verificar(TipoToken::PONTO_VIRGULA)) {
        // "estatico longo x;": global sem valor começa em zero
        pos++;
        decl.valorInicial = montarNumeroLiteral("0");
        return decl;
    }
    consumir(TipoToken::IGUAL, "esperado '=' após nome da variável ('final' exige valor inicial)");
    if(decl.ehFinal && verificar(TipoToken::CHAMADA_SISTEMA)) erro("'final' não aceita #chamada_sistema: o valor precisa ser constante");
    if(verificar(TipoToken::CHAMADA_SISTEMA)) {
        decl.ehChamadaSistema = true;
        decl.chamadaSistemaInicial = analisarChamadaSistemaCrua();
        return decl; // analisarChamadaSistemaCrua ja consome o ';' final
    }
    decl.valorInicial = analisarExpressaoAditiva();
    pularPontoVirgula();
    return decl;
}