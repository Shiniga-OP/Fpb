// util/analise/analise_expressoes.h
#pragma once
#include "../analisador.h"

// operador binario do nivel dado, se o token atual pertencer a ele. Niveis, do mais fraco ao mais forte:
// 0 "|", 1 "^", 2 "&", 3 "<<" ">>", 4 "+" "-", 5 "*" "/" "%". O nivel 6 e a expressao primaria.
inline bool Analisador::operadorDoNivel(int nivel, OperadorAritmetico& op) {
    TipoToken t = atual().tipo;
    if(nivel == 0 && t == TipoToken::OU) op = OperadorAritmetico::OU_BIT;
    else if(nivel == 1 && t == TipoToken::CIRCUNFLEXO) op = OperadorAritmetico::XOU;
    else if(nivel == 2 && t == TipoToken::TAMBEM) op = OperadorAritmetico::E_BIT;
    else if(nivel == 3 && t == TipoToken::MENOR_MENOR) op = OperadorAritmetico::DESL_ESQ;
    else if(nivel == 3 && t == TipoToken::MAIOR_MAIOR) op = OperadorAritmetico::DESL_DIR;
    else if(nivel == 4 && t == TipoToken::MAIS) op = OperadorAritmetico::SOMA;
    else if(nivel == 4 && t == TipoToken::MENOS) op = OperadorAritmetico::SUBTRACAO;
    else if(nivel == 5 && t == TipoToken::VEZES) op = OperadorAritmetico::MULTIPLICACAO;
    else if(nivel == 5 && t == TipoToken::DIVIDIR) op = OperadorAritmetico::DIVISAO;
    else if(nivel == 5 && t == TipoToken::PORCENTAGEM) op = OperadorAritmetico::MODULO;
    else return false;
    return true;
}

// analisa uma expressao binaria no nivel de precedencia dado: cada nivel chama o proximo mais forte pros
// operandos e empilha pra esquerda a cada operador do proprio nivel (associativo a esquerda).
inline Expressao Analisador::analisarBinaria(int nivel) {
    if(nivel == 6) return analisarExpressaoPrimaria();
    Expressao esquerda = analisarBinaria(nivel + 1);
    OperadorAritmetico op = OperadorAritmetico::SOMA;
    while(operadorDoNivel(nivel, op)) {
        pos++;
        Expressao direita = analisarBinaria(nivel + 1);
        
        if(op == OperadorAritmetico::SOMA && esquerda.tipo == Expressao::Tipo::TEXTO_LITERAL && direita.tipo == Expressao::Tipo::TEXTO_LITERAL) {
            size_t a = strlen(esquerda.valor);
            size_t b = strlen(direita.valor);
            char* junto = (char*)malloc(a + b + 1);
            memcpy(junto, esquerda.valor, a);
            memcpy(junto + a, direita.valor, b + 1);
            free(esquerda.valor);
            free(direita.valor);
            esquerda.valor = junto;
            continue;
        }
        Expressao binaria;
        binaria.tipo = Expressao::Tipo::BINARIA;
        binaria.valor = nullptr;
        binaria.operadorAritmetico = op;
        binaria.esquerda = new Expressao(esquerda);
        binaria.direita = new Expressao(direita);
        esquerda = binaria;
    }
    return esquerda;
}

// ponto de entrada de qualquer expressao: operadores aritmeticos e de bit, e "cond ? a : b" no nivel mais fraco(associativo a direita).
// le primeiro como expressao comum; se logo depois vem comparacao, "&&", "||" ou "?", era a condicao de um ternario: volta ao inicio e le como condicao.
// se a leitura comum falhar(ex: "(a == 1 || b == 2) ? x : y", onde o parentese tem uma condicao), tambem tenta como condicao.
inline Expressao Analisador::analisarExpressaoAditiva() {
    size_t inicio = pos;
    Expressao base;
    bool leu = true;
    try {
        base = analisarBinaria(0);
    } catch(const std::runtime_error&) {
        leu = false;
    }
    if(leu && verificar(TipoToken::IGUAL) && ehDestinoAtribuicao(base)) {
        // "destino = expr": associativo a direita. "a = b = c = 0" vira a = (b = (c = 0)).
        pos++;
        Expressao e;
        e.tipo = Expressao::Tipo::ATRIBUICAO;
        e.valor = nullptr;
        e.esquerda = new Expressao(base);
        e.direita = new Expressao(analisarExpressaoAditiva());
        return e;
    }
    if(leu && !ehTokenComparacao(atual().tipo) && !verificar(TipoToken::OU_OU) && !verificar(TipoToken::TAMBEM_TAMBEM) && !verificar(TipoToken::INTERROGACAO)) {
        return base;
    }
    if(leu) base.liberar();
    pos = inicio;
    Expressao e;
    e.tipo = Expressao::Tipo::TERNARIA;
    e.valor = nullptr;
    e.condicaoTernaria = new Condicao(analisarCondicao("?"));
    if(!verificar(TipoToken::INTERROGACAO)) {
        // sem "?": a condição vale como valor, "cond ? 1 : 0"
        e.esquerda = new Expressao(montarNumeroLiteral("1"));
        e.direita = new Expressao(montarNumeroLiteral("0"));
        return e;
    }
    pos++;
    e.esquerda = new Expressao(analisarExpressaoAditiva());
    consumir(TipoToken::DOIS_PONTOS, "esperado ':' no operador ternário");
    e.direita = new Expressao(analisarExpressaoAditiva());
    return e;
}

// expressao sem ternario: usada pelos dois lados de uma comparacao em analisarCondicaoBase(senao "a < b ? x : y" entraria em loop).
inline Expressao Analisador::analisarExpressaoSemTernario() {
    return analisarBinaria(0);
}

// analisa uma conversão de tipo(conversão): (car)expr, (int)expr, (car*)expr
// analisa uma conversão de tipo(conversão): (car)expr, (int)expr, (car*)expr, (nulo*)expr
// ou (Nome*)expr(ponteiro pra espaço). So chamada quando já detectamos "(" seguido de
// um tipo(distingue de uma expressão parentesizada comum, ver
// analisarExpressaoParentesizada logo abaixo).
inline Expressao Analisador::analisarConversao() {
    consumir(TipoToken::ABRE_PARENTESE, "esperado '(' no inicio da conversao de tipo");
    TipoVariavel tipoAlvo;
    char* nomeEspaco = nullptr; // "(Nome*)expr": o resultado carrega o espaço, então "((Nome*)p).metodo()" e "((Nome*)p).campo" funcionam
    if(verificar(TipoToken::NULO)) {
        pos++;
        consumir(TipoToken::VEZES, "esperado '*' apos 'nulo' na conversao de tipo(nulo sozinho nao e' um tipo de valor valido)");
        tipoAlvo = TipoVariavel::NULO_PONTEIRO;
    } else if(verificar(TipoToken::IDENTIFICADOR)) {
        // "(Nome*)expr": ponteiro pra espaço. Em tempo de execução é só um endereço de 8 bytes, igual a "(nulo*)expr"
        nomeEspaco = strdup(atual().valor);
        pos++;
        consumir(TipoToken::VEZES, "esperado '*' apos o nome do espaço na conversao de tipo");
        tipoAlvo = TipoVariavel::NULO_PONTEIRO;
    } else {
        tipoAlvo = analisarTipoValor("esperado 'int', 'longo', 'car', 'bool', 'byte', 'curto' ou 'nulo' na conversao de tipo");
    }
    consumir(TipoToken::FECHA_PARENTESE, "esperado ')' apos tipo da conversao");

    Expressao e;
    e.tipo = Expressao::Tipo::CONVERSAO;
    e.valor = nomeEspaco;
    e.tipoConversao = tipoAlvo;
    e.esquerda = new Expressao(analisarExpressaoPrimaria());
    e.direita = nullptr;
    return e;
}

// analisa "(expr)": parenteses de agrupamento, usados pra forcar
// precedencia(ex: "se((c % d) == 0)") ou so por clareza. So chamada
// quando ja descartamos conversao de tipo(analisarExpressaoPrimaria
// checa "(" seguido de "int/car" primeiro). O parentese em si nao
// gera no novo na AST: "expr" pode ser qualquer expressao aditiva
// (aceita +, -, /, %encadeados), e o resultado e devolvido direto,
// exatamente como se os parenteses nunca tivessem existido.
inline Expressao Analisador::analisarExpressaoParentesizada() {
    consumir(TipoToken::ABRE_PARENTESE, "esperado '(' no inicio da expressao parentesizada");
    Expressao e = analisarExpressaoAditiva();
    consumir(TipoToken::FECHA_PARENTESE, "esperado ')' para fechar a expressao parentesizada");
    return e;
}

// analisa "bytes(int|car|car*|variavel)": tamanho em tempo de compilação,
// resolvido de verdade no GeradorIR(que ja sabe o tipo de cada variável).
// aqui só monta o no da AST guardando se veio de um tipo literal ou de
// um identificador.
inline Expressao Analisador::analisarBytes() {
    pos++; // consome "bytes"
    consumir(TipoToken::ABRE_PARENTESE, "esperado '(' apos 'bytes'");

    Expressao e;
    e.tipo = Expressao::Tipo::BYTES;
    e.valor = nullptr;
    e.bytesNomeVariavel = nullptr;

    if(ehTokenTipoValor(atual().tipo)) {
        e.bytesEhTipoLiteral = true;
        e.bytesTipoLiteral = analisarTipoValor("esperado tipo dentro de 'bytes(...)'");
    } else {
        const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado tipo(int/longo/car/car*/longo*), espaço ou variavel dentro de 'bytes(...)'");
        e.bytesEhTipoLiteral = false;
        e.bytesNomeVariavel = strdup(nome.valor);
    }
    consumir(TipoToken::FECHA_PARENTESE, "esperado ')' apos argumento de 'bytes'");
    return e;
}

// ponto de entrada das expressões primárias: primária + "++"/"--" pós-fixo opcional.
inline Expressao Analisador::analisarExpressaoPrimaria() {
    return analisarPosfixo(analisarPrimariaSemPosfixo());
}