// compilador/entrada/lexer.h
#pragma once
#include <stdexcept>
#include <string>
#include <vector>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include "config.h"
#include "diagnostico.h"

inline bool ehInicioIdentificador(char c) {
    unsigned char u = (unsigned char)c;
    return isalpha(u) || u == '_' || u >= 128;
}

inline bool ehCorpoIdentificador(char c) {
    unsigned char u = (unsigned char)c;
    return isalnum(u) || u == '_' || u >= 128;
}

// texto -> tipo de token, pras tabelas de diretivas e palavras-chave abaixo. Busca linear: são poucas.
struct PalavraReservada {
    const char* texto;
    TipoToken tipo;
};

static const PalavraReservada DIRETIVAS[] = {
    {"#incluir", TipoToken::INCLUIR},
    {"#macro", TipoToken::MACRO},
    {"#macrofim", TipoToken::MACROFIM},
    {"#macrorm", TipoToken::MACRORM},
    {"#se", TipoToken::PRE_SE},
    {"#senaose", TipoToken::PRE_SENAOSE},
    {"#senao", TipoToken::PRE_SENAO},
    {"#sefim", TipoToken::PRE_FIM},
    {"#espaco", TipoToken::ESPACO},
    {"#classe", TipoToken::CLASSE},
    {"#interface", TipoToken::INTERFACE},
    {"#chamada_sistema", TipoToken::CHAMADA_SISTEMA},
    {"#ligar", TipoToken::LIGAR},
    {"#alvo", TipoToken::ALVO},
    {"#ler_reg", TipoToken::LER_REG},
    {"#escrever_reg", TipoToken::ESCREVER_REG},
    {"#instrucao", TipoToken::INSTRUCAO},
};

// "verdade"/"falso" não estão aqui: viram NUMERO(1/0) direto em lerIdentificadorOuPalavraChave.
static const PalavraReservada PALAVRAS_CHAVE[] = {
    {"nulo", TipoToken::NULO},
    {"int", TipoToken::INT},
    {"longo", TipoToken::LONGO},
    {"car", TipoToken::CAR},
    {"bool", TipoToken::BOOL},
    {"byte", TipoToken::BYTE},
    {"curto", TipoToken::CURTO},
    {"flu", TipoToken::FLUTUANTE},
    {"dobro", TipoToken::DOBRO},
    {"se", TipoToken::SE},
    {"senao", TipoToken::SENAO},
    {"senão", TipoToken::SENAO},
    {"enq", TipoToken::ENQUANTO},
    {"enquanto", TipoToken::ENQUANTO},
    {"por", TipoToken::POR},
    {"pare", TipoToken::PARE},
    {"retorne", TipoToken::RETORNE},
    {"sem_sinal", TipoToken::SEM_SINAL},
    {"apagar", TipoToken::APAGAR},
    {"herda", TipoToken::HERDA},
    {"novo", TipoToken::NOVO},
    {"estatico", TipoToken::ESTATICO},
    {"final", TipoToken::FINAL},
    {"enum", TipoToken::ENUM},
    {"representante", TipoToken::REPRESENTANTE},
    {"tentar", TipoToken::TENTAR},
    {"pegar", TipoToken::PEGAR},
    {"lancar", TipoToken::LANCAR},
    {"continue", TipoToken::CONTINUE},
    {"escolher", TipoToken::ESCOLHER},
    {"caso", TipoToken::CASO},
};

// procura "texto" em "tabela"(de "tam" entradas). Devolve true e preenche *saida se achar.
inline bool buscarPalavraReservada(const std::string& texto, const PalavraReservada* tabela, int tam, TipoToken* saida) {
    for(int i = 0; i < tam; i++) {
        if(texto == tabela[i].texto) {
            *saida = tabela[i].tipo;
            return true;
        }
    }
    return false;
}

// símbolos de 1 a 3 caracteres, do mais longo pro mais curto: o primeiro que casar com o fonte vence.
static const PalavraReservada SIMBOLOS[] = {
    {"<<=", TipoToken::MENOR_MENOR_IGUAL}, {">>=", TipoToken::MAIOR_MAIOR_IGUAL}, {"...", TipoToken::RETICENCIAS},
    {"==", TipoToken::IGUAL_IGUAL}, {"!=", TipoToken::DIFERENTE}, {"++", TipoToken::MAIS_MAIS}, {"--", TipoToken::MENOS_MENOS},
    {"+=", TipoToken::MAIS_IGUAL}, {"-=", TipoToken::MENOS_IGUAL}, {"*=", TipoToken::VEZES_IGUAL}, {"/=", TipoToken::DIVIDIR_IGUAL},
    {"%=", TipoToken::PORCENTAGEM_IGUAL}, {"&=", TipoToken::TAMBEM_IGUAL}, {"|=", TipoToken::OU_IGUAL}, {"^=", TipoToken::CIRCUNFLEXO_IGUAL},
    {"&&", TipoToken::TAMBEM_TAMBEM}, {"||", TipoToken::OU_OU}, {">=", TipoToken::MAIOR_IGUAL}, {"<=", TipoToken::MENOR_IGUAL},
    {">>", TipoToken::MAIOR_MAIOR}, {"<<", TipoToken::MENOR_MENOR},
    {"(", TipoToken::ABRE_PARENTESE}, {")", TipoToken::FECHA_PARENTESE}, {"{", TipoToken::ABRE_CHAVE}, {"}", TipoToken::FECHA_CHAVE},
    {"[", TipoToken::ABRE_COLCHETE}, {"]", TipoToken::FECHA_COLCHETE}, {",", TipoToken::VIRGULA}, {";", TipoToken::PONTO_VIRGULA},
    {"=", TipoToken::IGUAL}, {"+", TipoToken::MAIS}, {"-", TipoToken::MENOS}, {"*", TipoToken::VEZES}, {"/", TipoToken::DIVIDIR},
    {"%", TipoToken::PORCENTAGEM}, {"!", TipoToken::EXCLAMACAO}, {"&", TipoToken::TAMBEM}, {"|", TipoToken::OU}, {">", TipoToken::MAIOR},
    {"<", TipoToken::MENOR}, {"^", TipoToken::CIRCUNFLEXO}, {".", TipoToken::PONTO}, {"~", TipoToken::TIL}, {"@", TipoToken::ARROBA},
    {"?", TipoToken::INTERROGACAO}, {":", TipoToken::DOIS_PONTOS},
};

class Lexer {
public:
    char* fonte; // não possui: apenas le, quem chamou e dono
    size_t tamFonte;
    size_t pos = 0;
    int linha = 1;
    size_t inicioLinha = 0;
    int colunaToken = 1;
    int arquivo;

    explicit Lexer(const char* fonte, int arquivo = -1) {
        this->fonte = (char*)fonte;
        this->tamFonte = strlen(fonte);
        this->arquivo = arquivo;
    }

    int colunaAtual() {
        return (int)(pos - inicioLinha) + 1;
    }

    [[noreturn]] void erro(const std::string& mensagem, int linhaErro, int colunaErro, int tamTrecho) {
        throw ErroCompilacao(ERRO_LEXICO, mensagem, arquivo, linhaErro, colunaErro, tamTrecho);
    }

    std::vector<Token> tokenizar() {
        std::vector<Token> tokens;

        while(!fimDoArquivo()) {
            pularEspacosEComentarios();
            if(fimDoArquivo()) break;

            char c = atual();
            int linhaAtual = linha;
            colunaToken = colunaAtual();
            size_t posInicio = pos;
            Token t;
            if(c == '#') {
                t = lerDiretiva(linhaAtual);
            } else if(ehInicioIdentificador(c)) {
                t = lerIdentificadorOuPalavraChave(linhaAtual);
            } else if(isdigit((unsigned char)c)) {
                t = lerNumero(linhaAtual);
            } else if(c == '"') {
                t = lerTexto(linhaAtual);
            } else if(c == '\'') {
                t = lerCaractere(linhaAtual);
            } else {
                t = lerSimbolo(linhaAtual);
            }
            t.coluna = colunaToken;
            t.tam = (int)(pos - posInicio);
            t.arquivo = arquivo;
            tokens.push_back(t);
        }
        Token fim;
        fim.tipo = TipoToken::FIM_ARQUIVO;
        fim.arquivo = arquivo;
        fim.tam = 1;
        if(!tokens.empty()) {
            // aponta pro fim do último token real, onde o que faltava deveria estar
            fim.linha = tokens.back().linha;
            fim.coluna = tokens.back().coluna + tokens.back().tam;
        } else {
            fim.linha = linha;
            fim.coluna = 1;
        }
        tokens.push_back(fim);
        return tokens;
    }

    bool fimDoArquivo() {
        return pos >= tamFonte;
    }
    char atual() {
        return fonte[pos];
    }

    char avancar() {
        char c = fonte[pos++];
        if(c == '\n') {
            linha++;
            inicioLinha = pos;
        }
        return c;
    }

    void pularEspacosEComentarios() {
        while(!fimDoArquivo()) {
            char c = atual();
            if(c == ' ' || c == '\t' || c == '\r' || c == '\n') {
                avancar();
            } else if(c == '/' && pos + 1 < tamFonte && fonte[pos + 1] == '/') {
                while(!fimDoArquivo() && atual() != '\n') avancar();
            } else if(c == '/' && pos + 1 < tamFonte && fonte[pos + 1] == '*') {
                int linhaAbertura = linha;
                int colunaAbertura = colunaAtual();
                avancar(); // '/'
                avancar(); // '*'
                bool fechou = false;
                while(!fimDoArquivo()) {
                    if(atual() == '*' && pos + 1 < tamFonte && fonte[pos + 1] == '/') {
                        avancar(); // '*'
                        avancar(); // '/'
                        fechou = true;
                        break;
                    }
                    avancar(); // usa avancar() pra manter "linha" correta mesmo atravessando '\n' dentro do comentario
                }
                if(!fechou) {
                    erro("comentário de bloco não fechado", linhaAbertura, colunaAbertura, 2);
                }
            } else {
                break;
            }
        }
    }

    Token lerDiretiva(int linhaAtual) {
        std::string texto;
        texto.push_back(avancar()); // '#'
        while(!fimDoArquivo() && (isalnum((unsigned char)atual()) || atual() == '_')) {
            texto.push_back(avancar());
        }
        Token t;
        t.linha = linhaAtual;
        if(buscarPalavraReservada(texto, DIRETIVAS, (int)(sizeof(DIRETIVAS) / sizeof(DIRETIVAS[0])), &t.tipo)) {
            t.valor = texto;
            if(t.tipo == TipoToken::INSTRUCAO) {
                t.valor = lerCorpoInstrucao(linhaAtual);
            }
            return t;
        }
        erro("diretiva desconhecida '" + texto + "'", linhaAtual, colunaToken, (int)texto.size());
    }

    // "#instrucao<NOME>": o nome vira o valor do próprio token da diretiva(sem passar pelos SIMBOLOS)
    std::string lerCorpoInstrucao(int linhaAtual) {
        while(!fimDoArquivo() && (atual() == ' ' || atual() == '\t')) avancar();
        if(fimDoArquivo() || atual() != '<') erro("esperado '<' depois de #instrucao", linhaAtual, colunaToken, 10);
        avancar();
        std::string texto;
        while(!fimDoArquivo() && atual() != '>' && atual() != '\n') texto.push_back(avancar());
        if(fimDoArquivo() || atual() != '>') {
            erro("#instrucao não fechada: faltou '>'", linhaAtual, colunaToken, 10);
        }
        avancar();
        return texto;
    }

    Token lerIdentificadorOuPalavraChave(int linhaAtual) {
        std::string texto;
        while(!fimDoArquivo() && ehCorpoIdentificador(atual())) {
            texto.push_back(avancar());
        }
        Token t;
        t.linha = linhaAtual;
        // literais booleanos viram numero na hora: verdade = 1, falso = 0
        if(texto == "verdade" || texto == "falso") {
            t.tipo = TipoToken::NUMERO;
            t.valor = texto == "verdade" ? "1" : "0";
            return t;
        }
        if(!buscarPalavraReservada(texto, PALAVRAS_CHAVE, (int)(sizeof(PALAVRAS_CHAVE) / sizeof(PALAVRAS_CHAVE[0])), &t.tipo)) t.tipo = TipoToken::IDENTIFICADOR;
        t.valor = texto;
        return t;
    }

    Token lerNumero(int linhaAtual) {
        if(atual() == '0' && pos + 1 < tamFonte && (fonte[pos + 1] == 'x' || fonte[pos + 1] == 'X')) {
            // hexadecimal(ex: 0x1F00): vira o número decimal equivalente, pra o resto do compilador só enxergar NUMERO decimal
            avancar();
            avancar();
            std::string digitos;
            while(!fimDoArquivo() && isxdigit((unsigned char)atual())) {
                digitos.push_back(avancar());
            }
            if(digitos.empty()) {
                erro("número hexadecimal sem dígitos", linhaAtual, colunaToken, 2);
            }
            bool sufixoLongo = false;
            if(!fimDoArquivo() && atual() == 'L') {
                avancar();
                sufixoLongo = true;
            }
            Token tHex;
            tHex.tipo = TipoToken::NUMERO;
            tHex.valor = std::to_string((long)strtoull(digitos.c_str(), nullptr, 16)) + (sufixoLongo ? "L" : "");
            tHex.linha = linhaAtual;
            return tHex;
        }
        std::string texto;
        while(!fimDoArquivo() && isdigit((unsigned char)atual())) {
            texto.push_back(avancar());
        }
        bool decimal = false;
        if(!fimDoArquivo() && atual() == '.' && pos + 1 < tamFonte && isdigit((unsigned char)fonte[pos + 1])) {
            decimal = true;
            texto.push_back(avancar());
            while(!fimDoArquivo() && isdigit((unsigned char)atual())) texto.push_back(avancar());
        }
        if(!fimDoArquivo() && atual() == 'f') {
            decimal = true;
            texto.push_back(avancar());
        }
        if(!fimDoArquivo() && atual() == 'L') {
            if(decimal) {
                erro("o sufixo 'L' só vale para números inteiros", linhaAtual, colunaToken, (int)texto.size() + 1);
            }
            texto.push_back(avancar());
        }
        Token t;
        t.tipo = decimal ? TipoToken::DECIMAL : TipoToken::NUMERO;
        t.valor = texto;
        t.linha = linhaAtual;
        return t;
    }

    // lê o que vem depois de '\' (a barra já foi consumida) e devolve o byte.
    // Aceita: \n \t \r \a \b \f \v \e(27), \xNN(1 ou 2 dígitos hexadecimais) e octal \N, \NN, \NNN (\0 vale 0, \033 vale 27).
    // Qualquer outro caractere vale ele mesmo (\\ \' \" ...).
    unsigned char lerEscape(int linhaAtual) {
        char e = avancar();
        switch(e) {
            case 'n': return '\n';
            case 't': return '\t';
            case 'r': return '\r';
            case 'a': return 7;
            case 'b': return 8;
            case 'f': return 12;
            case 'v': return 11;
            case 'e': return 27;
            default: break;
        }
        if(e == 'x') {
            int valor = 0;
            int digitos = 0;
            while(digitos < 2 && !fimDoArquivo()) {
                char h = atual();
                int d;
                if(h >= '0' && h <= '9') d = h - '0';
                else if(h >= 'a' && h <= 'f') d = h - 'a' + 10;
                else if(h >= 'A' && h <= 'F') d = h - 'A' + 10;
                else break;
                avancar();
                valor = valor * 16 + d;
                digitos++;
            }
            if(digitos == 0) erro("esperado ao menos um dígito hexadecimal depois de '\\x'", linhaAtual, colunaToken, 1);
            return (unsigned char)valor;
        }
        if(e >= '0' && e <= '7') {
            int valor = e - '0';
            int digitos = 1;
            while(digitos < 3 && !fimDoArquivo() && atual() >= '0' && atual() <= '7') {
                valor = valor * 8 + (avancar() - '0');
                digitos++;
            }
            return (unsigned char)valor;
        }
        return (unsigned char)e;
    }

    Token lerTexto(int linhaAtual) {
        avancar(); // abre aspas
        std::string texto;
        while(!fimDoArquivo() && atual() != '"') {
            char c = avancar();
            if(c == '\\' && !fimDoArquivo()) {
                texto.push_back((char)lerEscape(linhaAtual));
            } else {
                texto.push_back(c);
            }
        }
        if(fimDoArquivo()) {
            erro("texto não fechado: faltou '\"' para fechar", linhaAtual, colunaToken, 1);
        }
        avancar(); // fecha aspas
        Token t;
        t.tipo = TipoToken::TEXTO;
        t.valor = texto;
        t.linha = linhaAtual;
        return t;
    }

    // le um literal de caractere: 'x' ou um escape('\n', '\r', '\e', '\x1b', '\033'...: ver lerEscape). Vira um
    // token NUMERO com o valor numerico do byte como texto(ex: 'A' -> "65"),
    // assim o parser/AST nao precisam de um tipo de expressao novo: um
    // literal de caractere e so um jeito mais legivel de escrever um
    // numero, igual (car)65 e 'A' produzem o mesmo IMEDIATO.
    Token lerCaractere(int linhaAtual) {
        avancar(); // abre aspas simples
        if(fimDoArquivo()) {
            erro("literal de caractere não fechado", linhaAtual, colunaToken, 1);
        }
        unsigned char valor;
        char c = avancar();
        if(c == '\\' && !fimDoArquivo()) {
            valor = lerEscape(linhaAtual);
        } else {
            valor = (unsigned char)c;
        }
        if(fimDoArquivo() || atual() != '\'') {
            erro("esperado apenas um caractere entre aspas simples", linhaAtual, colunaToken, 1);
        }
        avancar(); // fecha aspas simples

        Token t;
        t.tipo = TipoToken::NUMERO;
        t.valor = std::to_string((int)valor);
        t.linha = linhaAtual;
        return t;
    }

    Token lerSimbolo(int linhaAtual) {
        Token t;
        t.linha = linhaAtual;
        for(const PalavraReservada& simbolo : SIMBOLOS) {
            size_t tamSimbolo = strlen(simbolo.texto);
            if(pos + tamSimbolo > tamFonte || strncmp(fonte + pos, simbolo.texto, tamSimbolo) != 0) continue;
            for(size_t k = 0; k < tamSimbolo; k++) avancar();
            t.tipo = simbolo.tipo;
            t.valor = simbolo.texto;
            return t;
        }
        char c = avancar();
        erro(std::string("caractere inesperado '") + c + "'", linhaAtual, colunaToken, 1);
    }
};