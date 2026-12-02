// util/analise/analise_auxiliares.h
#pragma once
#include "../analisador.h"

inline Expressao montarLiteral(Expressao::Tipo tipo, const char* valor) {
    Expressao e;
    e.tipo = tipo;
    e.valor = strdup(valor);
    return e;
}

inline Expressao montarNumeroLiteral(const char* valor) {
    return montarLiteral(Expressao::Tipo::NUMERO_LITERAL, valor);
}

inline Expressao montarIdentificador(const char* nome) {
    Expressao e = montarLiteral(Expressao::Tipo::IDENTIFICADOR, nome);
    e.esquerda = nullptr;
    e.direita = nullptr;
    return e;
}

inline Expressao montarBinaria(OperadorAritmetico op, const Expressao& esq, const Expressao& dir) {
    Expressao e;
    e.tipo = Expressao::Tipo::BINARIA;
    e.valor = nullptr;
    e.operadorAritmetico = op;
    e.esquerda = new Expressao(esq);
    e.direita = new Expressao(dir);
    return e;
}

inline Expressao montarIndexacao(const Expressao& base, const Expressao& indice) {
    Expressao e;
    e.tipo = Expressao::Tipo::INDEXACAO;
    e.valor = nullptr;
    e.esquerda = new Expressao(base);
    e.direita = new Expressao(indice);
    return e;
}

inline Expressao montarAtribuicao(const Expressao& destino, const Expressao& valor) {
    Expressao e;
    e.tipo = Expressao::Tipo::ATRIBUICAO;
    e.valor = nullptr;
    e.esquerda = new Expressao(destino);
    e.direita = new Expressao(valor);
    return e;
}

// expressão que carrega uma lista de argumentos: CHAMADA_FUNCAO, NOVO ou LISTA("nome" pode ser nullptr).
inline Expressao montarComArgumentos(Expressao::Tipo tipo, const char* nome) {
    Expressao e;
    e.tipo = tipo;
    e.valor = nullptr;
    e.nomeFuncao = nome ? strdup(nome) : nullptr;
    e.argumentosFuncao = new Vetor<Expressao>();
    e.argumentosFuncao->iniciar();
    return e;
}

// destino valido de atribuição: variavel, "nome.campo" ou "nome[indice]" / "nome.campo[indice]".
inline bool ehDestinoAtribuicao(const Expressao& e) {
    return e.tipo == Expressao::Tipo::IDENTIFICADOR || e.tipo == Expressao::Tipo::ACESSO_CAMPO || e.tipo == Expressao::Tipo::INDEXACAO;
}

// true se avaliar "e" duas vezes dá o mesmo resultado (sem chamada de função, atribuição ou chamada de sistema).
inline bool ehExpressaoPura(const Expressao& e) {
    Expressao::Tipo t = e.tipo;
    if(t == Expressao::Tipo::NUMERO_LITERAL || t == Expressao::Tipo::DECIMAL_LITERAL || t == Expressao::Tipo::TEXTO_LITERAL || t == Expressao::Tipo::IDENTIFICADOR || t == Expressao::Tipo::BYTES) return true;
    if(t == Expressao::Tipo::ACESSO_CAMPO || t == Expressao::Tipo::CONVERSAO) return ehExpressaoPura(*e.esquerda);
    if(t == Expressao::Tipo::BINARIA || t == Expressao::Tipo::INDEXACAO) return ehExpressaoPura(*e.esquerda) && ehExpressaoPura(*e.direita);
    return false;
}

// cópia profunda de uma expressão pura (só chamar depois de ehExpressaoPura).
inline Expressao clonarExpressaoPura(const Expressao& e) {
    Expressao c = e;
    Expressao::Tipo t = e.tipo;
    if(t == Expressao::Tipo::CONVERSAO && e.valor) c.valor = strdup(e.valor);
    if(t == Expressao::Tipo::BYTES) {
        if(e.bytesNomeVariavel) c.bytesNomeVariavel = strdup(e.bytesNomeVariavel);
    } else if(t == Expressao::Tipo::NUMERO_LITERAL || t == Expressao::Tipo::DECIMAL_LITERAL || t == Expressao::Tipo::TEXTO_LITERAL || t == Expressao::Tipo::IDENTIFICADOR || t == Expressao::Tipo::ACESSO_CAMPO) {
        c.valor = strdup(e.valor);
    }
    if(t == Expressao::Tipo::ACESSO_CAMPO || t == Expressao::Tipo::CONVERSAO || t == Expressao::Tipo::BINARIA || t == Expressao::Tipo::INDEXACAO) {
        c.esquerda = new Expressao(clonarExpressaoPura(*e.esquerda));
    }
    if(t == Expressao::Tipo::BINARIA || t == Expressao::Tipo::INDEXACAO) {
        c.direita = new Expressao(clonarExpressaoPura(*e.direita));
    }
    return c;
}

// copia pro Comando a posição dele no fonte, pro gerador apontar erros: do token "inicio" até o último consumido(antes de "fim") se ficarem na mesma linha, senão só o primeiro token.
// se/enquanto/por marcam só o cabeçalho, da palavra-chave até o ')' da condição: cada comando do corpo já tem a posição dele.
inline Comando& posicionarComando(Comando& comando, const Vetor<Token>& tokens, size_t inicio, size_t fim) {
    if(inicio >= (size_t)tokens.tam) return comando;
    const Token& primeiro = tokens[inicio];
    comando.arquivo = primeiro.arquivo;
    comando.linha = primeiro.linha;
    comando.coluna = primeiro.coluna;
    comando.tam = primeiro.tam;
    size_t ultimo = fim > inicio ? fim - 1 : inicio;
    if(comando.tipo == Comando::Tipo::SE || comando.tipo == Comando::Tipo::ENQUANTO || comando.tipo == Comando::Tipo::POR) {
        int profundidade = 0;
        size_t i = inicio + 1;
        for(; i < fim; i++) {
            if(tokens[i].tipo == TipoToken::ABRE_PARENTESE) profundidade++;
            else if(tokens[i].tipo == TipoToken::FECHA_PARENTESE && --profundidade == 0) break;
        }
        if(i >= fim) return comando;
        ultimo = i;
    }
    const Token& derradeiro = tokens[ultimo];
    int tamanho = derradeiro.coluna + derradeiro.tam - primeiro.coluna;
    if(derradeiro.arquivo == primeiro.arquivo && derradeiro.linha == primeiro.linha && tamanho > 0) comando.tam = tamanho;
    return comando;
}

// true se "tipo" e um operador composto de bit: &=, |=, ^=, <<=, >>=.
inline bool ehAtribuicaoComposta(TipoToken tipo) {
    return tipo == TipoToken::TAMBEM_IGUAL || tipo == TipoToken::OU_IGUAL || tipo == TipoToken::CIRCUNFLEXO_IGUAL || tipo == TipoToken::MENOR_MENOR_IGUAL || tipo == TipoToken::MAIOR_MAIOR_IGUAL || tipo == TipoToken::VEZES_IGUAL || tipo == TipoToken::DIVIDIR_IGUAL || tipo == TipoToken::PORCENTAGEM_IGUAL;
}

// operador que um operador composto representa: "x op= e" vira "x = x op e" (e "x++" / "x--" viram soma / subtração de 1).
inline OperadorAritmetico operadorDaAtribuicaoComposta(TipoToken tipo) {
    if(tipo == TipoToken::MAIS_IGUAL || tipo == TipoToken::MAIS_MAIS) return OperadorAritmetico::SOMA;
    if(tipo == TipoToken::MENOS_IGUAL || tipo == TipoToken::MENOS_MENOS) return OperadorAritmetico::SUBTRACAO;
    if(tipo == TipoToken::TAMBEM_IGUAL) return OperadorAritmetico::E_BIT;
    if(tipo == TipoToken::OU_IGUAL) return OperadorAritmetico::OU_BIT;
    if(tipo == TipoToken::CIRCUNFLEXO_IGUAL) return OperadorAritmetico::XOU;
    if(tipo == TipoToken::MENOR_MENOR_IGUAL) return OperadorAritmetico::DESL_ESQ;
    if(tipo == TipoToken::VEZES_IGUAL) return OperadorAritmetico::MULTIPLICACAO;
    if(tipo == TipoToken::DIVIDIR_IGUAL) return OperadorAritmetico::DIVISAO;
    if(tipo == TipoToken::PORCENTAGEM_IGUAL) return OperadorAritmetico::MODULO;
    return OperadorAritmetico::DESL_DIR;
}