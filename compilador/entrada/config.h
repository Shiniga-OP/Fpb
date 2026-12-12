// compilador/entrada/config.h
#pragma once
#include <string>
#include <vector>
#include <memory>
#include <cstddef>

enum class TipoToken {
    // pré processadores:
    INCLUIR, CHAMADA_SISTEMA, MACRO, MACROFIM, MACRORM,
    ESPACO, CLASSE, INTERFACE, LIGAR, ALVO,
    PRE_SE, PRE_SENAOSE, PRE_SENAO, PRE_FIM,
    // tipagem:
    NULO, INT, LONGO, CAR,
    BOOL, BYTE, CURTO, FLUTUANTE, DOBRO,
    IDENTIFICADOR, TEXTO, NUMERO, DECIMAL,
    // estrutura:
    ABRE_PARENTESE, FECHA_PARENTESE, ABRE_CHAVE,
    FECHA_CHAVE, ABRE_COLCHETE, FECHA_COLCHETE,
    // pontuação:
    VIRGULA, PONTO_VIRGULA, RETICENCIAS, PONTO,
    ARROBA, INTERROGACAO, DOIS_PONTOS,
    // operadores:
    IGUAL, MAIS, MENOS, VEZES, DIVIDIR, PORCENTAGEM,
    // operadores compostos:
    MAIS_MAIS, MENOS_MENOS, MAIS_IGUAL, MENOS_IGUAL,
    VEZES_IGUAL, DIVIDIR_IGUAL, PORCENTAGEM_IGUAL,
    // operadores de bit:
    MAIOR_MAIOR, MENOR_MENOR, OU, TAMBEM, CIRCUNFLEXO,
    TIL,
    // operadores de bit compostos:
    TAMBEM_IGUAL, OU_IGUAL, CIRCUNFLEXO_IGUAL,
    MENOR_MENOR_IGUAL, MAIOR_MAIOR_IGUAL,
    // condição:
    SE, SENAO, IGUAL_IGUAL, EXCLAMACAO, DIFERENTE,
    OU_OU, TAMBEM_TAMBEM, MAIOR, MENOR, MAIOR_IGUAL,
    MENOR_IGUAL, ESCOLHER, CASO,
    // laço:
    ENQUANTO, POR, APAGAR, PARE, TENTAR, PEGAR, LANCAR,
    CONTINUE,
    // definição:
    RETORNE, SEM_SINAL, HERDA, ESTATICO, FINAL, ENUM,
    NOVO, REPRESENTANTE,
    // assembly:
    LER_REG, ESCREVER_REG, INSTRUCAO,
    // fim:
    FIM_ARQUIVO
};

struct Token {
    TipoToken tipo{};
    std::string valor;
    int linha = 0;
    int coluna = 0;
    int tam = 0;
    int arquivo = -1;
};

// ponteiro dono com cópia profunda: quebra a recursão de tamanho (Expressao dentro de Expressao) sem new/delete manual.
// Copiar um Ptr copia o objeto apontado.
template <typename T>
struct Ptr {
    std::unique_ptr<T> p;

    Ptr() = default;
    Ptr(std::nullptr_t) {}
    Ptr(const T& v) : p(new T(v)) {}
    Ptr(T&& v) : p(new T(std::move(v))) {}
    Ptr(const Ptr& o) : p(o.p ? new T(*o.p) : nullptr) {}
    Ptr(Ptr&&) = default;
    Ptr& operator=(const Ptr& o) {
        if(this != &o) p.reset(o.p ? new T(*o.p) : nullptr);
        return *this;
    }
    Ptr& operator=(Ptr&&) = default;
    Ptr& operator=(T* bruto) {
        p.reset(bruto);
        return *this;
    }
    T* operator->() const { return p.get(); }
    T& operator*() const { return *p; }
    explicit operator bool() const { return (bool)p; }
    bool operator==(std::nullptr_t) const { return !p; }
    bool operator!=(std::nullptr_t) const { return (bool)p; }
};

// índice de "nome" em "nomes", ou -1 se não existir.
inline int buscarNome(const std::vector<std::string>& nomes, const std::string& nome) {
    for(size_t i = 0; i < nomes.size(); i++) {
        if(nomes[i] == nome) return (int)i;
    }
    return -1;
}

// true pra int, longo, car, bool, byte, curto, flu e dobro(o "*" opcional vem depois, em quem chama)
inline bool ehTokenTipoValor(TipoToken tipo) {
    return tipo == TipoToken::INT || tipo == TipoToken::LONGO || tipo == TipoToken::CAR || tipo == TipoToken::BOOL || tipo == TipoToken::BYTE || tipo == TipoToken::CURTO || tipo == TipoToken::FLUTUANTE || tipo == TipoToken::DOBRO;
}