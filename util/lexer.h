// util/lexer.h
#pragma once
#include <stdexcept>
#include <string>
#include <stdlib.h>
#include <string.h>
#include <stdio.h>
#include <ctype.h>
#include "config.h"
#include "diagnostico.h"

// buffer de acumulação de texto cru(usado so durante "lexear" de um token).
// não tem dono compartilhado: cada chamada de lerXxx cria o seu, acumula,
// e no fim gera um car* proprio via strdup para o Token.
struct BufAcumulador {
    char* dados;
    int tam;
    int cap;

    void iniciar() {
        dados = nullptr;
        tam = 0;
        cap = 0;
    }
    void liberar() {
        free(dados);
        iniciar();
    }
    void empurrar(char c) {
        if(tam + 1 >= cap) { // +1 pra sempre sobrar espaco pro '\0' final
            cap = cap ? cap * 2 : 16;
            dados = (char*)realloc(dados, cap);
        }
        dados[tam++] = c;
        dados[tam] = '\0';
    }
    bool igual(const char* s) const {
        return strcmp(dados, s) == 0;
    }
    char* paraTokenTexto() const {
        // se nunca empurrou nada, retorna texto vazio valida(não nullptr)
        return strdup(dados ? dados : "");
    }
};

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
};

// procura "buf" em "tabela"(de "tam" entradas). Devolve true e preenche *saida se achar.
inline bool buscarPalavraReservada(const BufAcumulador& buf, const PalavraReservada* tabela, int tam, TipoToken* saida) {
    for(int i = 0; i < tam; i++) {
        if(buf.igual(tabela[i].texto)) {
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

    Vetor<Token> tokenizar() {
        Vetor<Token> tokens;
        tokens.iniciar();
        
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
            tokens.empurrar(t);
        }
        Token fim;
        fim.tipo = TipoToken::FIM_ARQUIVO;
        fim.valor = strdup("");
        fim.arquivo = arquivo;
        fim.tam = 1;
        if(tokens.tam > 0) {
            // aponta pro fim do último token real, onde o que faltava deveria estar
            fim.linha = tokens[tokens.tam - 1].linha;
            fim.coluna = tokens[tokens.tam - 1].coluna + tokens[tokens.tam - 1].tam;
        } else {
            fim.linha = linha;
            fim.coluna = 1;
        }
        tokens.empurrar(fim);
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
        BufAcumulador buf;
        buf.iniciar();
        buf.empurrar(avancar()); // '#'
        while(!fimDoArquivo() && (isalnum((unsigned char)atual()) || atual() == '_')) {
            buf.empurrar(avancar());
        }
        Token t;
        t.linha = linhaAtual;
        if(buscarPalavraReservada(buf, DIRETIVAS, (int)(sizeof(DIRETIVAS) / sizeof(DIRETIVAS[0])), &t.tipo)) {
            t.valor = buf.paraTokenTexto();
            buf.liberar();
            if(t.tipo == TipoToken::INSTRUCAO) {
                free(t.valor);
                t.valor = lerCorpoInstrucao(linhaAtual);
            }
            return t;
        }
        std::string nome = buf.dados ? buf.dados : "";
        buf.liberar();
        erro("diretiva desconhecida '" + nome + "'", linhaAtual, colunaToken, (int)nome.size());
    }

    // "#instrucao<NOME>": o nome vira o valor do próprio token da diretiva(sem passar pelos SIMBOLOS)
    char* lerCorpoInstrucao(int linhaAtual) {
        while(!fimDoArquivo() && (atual() == ' ' || atual() == '\t')) avancar();
        if(fimDoArquivo() || atual() != '<') erro("esperado '<' depois de #instrucao", linhaAtual, colunaToken, 10);
        avancar();
        BufAcumulador buf;
        buf.iniciar();
        while(!fimDoArquivo() && atual() != '>' && atual() != '\n') buf.empurrar(avancar());
        if(fimDoArquivo() || atual() != '>') {
            buf.liberar();
            erro("#instrucao não fechada: faltou '>'", linhaAtual, colunaToken, 10);
        }
        avancar();
        char* texto = buf.paraTokenTexto();
        buf.liberar();
        return texto;
    }

    Token lerIdentificadorOuPalavraChave(int linhaAtual) {
        BufAcumulador buf;
        buf.iniciar();
        while(!fimDoArquivo() && ehCorpoIdentificador(atual())) {
            buf.empurrar(avancar());
        }
        Token t;
        t.linha = linhaAtual;
        // literais booleanos viram numero na hora: verdade = 1, falso = 0
        if(buf.igual("verdade") || buf.igual("falso")) {
            t.tipo = TipoToken::NUMERO;
            t.valor = strdup(buf.igual("verdade") ? "1" : "0");
            buf.liberar();
            return t;
        }
        if(!buscarPalavraReservada(buf, PALAVRAS_CHAVE, (int)(sizeof(PALAVRAS_CHAVE) / sizeof(PALAVRAS_CHAVE[0])), &t.tipo)) t.tipo = TipoToken::IDENTIFICADOR;
        t.valor = buf.paraTokenTexto();
        buf.liberar();
        return t;
    }

    Token lerNumero(int linhaAtual) {
        if(atual() == '0' && pos + 1 < tamFonte && (fonte[pos + 1] == 'x' || fonte[pos + 1] == 'X')) {
            // hexadecimal(ex: 0x1F00): vira o número decimal equivalente, pra o resto do compilador só enxergar NUMERO decimal
            avancar();
            avancar();
            BufAcumulador digitos;
            digitos.iniciar();
            while(!fimDoArquivo() && isxdigit((unsigned char)atual())) {
                digitos.empurrar(avancar());
            }
            if(digitos.tam == 0) {
                digitos.liberar();
                erro("número hexadecimal sem dígitos", linhaAtual, colunaToken, 2);
            }
            bool sufixoLongo = false;
            if(!fimDoArquivo() && atual() == 'L') {
                avancar();
                sufixoLongo = true;
            }
            char bufNumero[32];
            snprintf(bufNumero, sizeof(bufNumero), "%ld%s", (long)strtoull(digitos.dados, nullptr, 16), sufixoLongo ? "L" : "");
            digitos.liberar();
            Token tHex;
            tHex.tipo = TipoToken::NUMERO;
            tHex.valor = strdup(bufNumero);
            tHex.linha = linhaAtual;
            return tHex;
        }
        BufAcumulador buf;
        buf.iniciar();
        while(!fimDoArquivo() && isdigit((unsigned char)atual())) {
            buf.empurrar(avancar());
        }
        bool decimal = false;
        if(!fimDoArquivo() && atual() == '.' && pos + 1 < tamFonte && isdigit((unsigned char)fonte[pos + 1])) {
            decimal = true;
            buf.empurrar(avancar());
            while(!fimDoArquivo() && isdigit((unsigned char)atual())) buf.empurrar(avancar());
        }
        if(!fimDoArquivo() && atual() == 'f') {
            decimal = true;
            buf.empurrar(avancar());
        }
        if(!fimDoArquivo() && atual() == 'L') {
            if(decimal) {
                int tamTrecho = buf.tam + 1;
                buf.liberar();
                erro("o sufixo 'L' só vale para números inteiros", linhaAtual, colunaToken, tamTrecho);
            }
            buf.empurrar(avancar());
        }
        Token t;
        t.tipo = decimal ? TipoToken::DECIMAL : TipoToken::NUMERO;
        t.valor = buf.paraTokenTexto();
        t.linha = linhaAtual;
        buf.liberar();
        return t;
    }

    Token lerTexto(int linhaAtual) {
        avancar(); // abre aspas
        BufAcumulador buf;
        buf.iniciar();
        while(!fimDoArquivo() && atual() != '"') {
            char c = avancar();
            if(c == '\\' && !fimDoArquivo()) {
                char escapado = avancar();
                switch(escapado) {
                    case 'n': buf.empurrar('\n'); break;
                    case 't': buf.empurrar('\t'); break;
                    case '"': buf.empurrar('"'); break;
                    case '\\': buf.empurrar('\\'); break;
                    default: buf.empurrar(escapado); break;
                }
            } else {
                buf.empurrar(c);
            }
        }
        if(fimDoArquivo()) {
            buf.liberar();
            erro("texto não fechado: faltou '\"' para fechar", linhaAtual, colunaToken, 1);
        }
        avancar(); // fecha aspas
        Token t;
        t.tipo = TipoToken::TEXTO;
        t.valor = buf.paraTokenTexto();
        t.linha = linhaAtual;
        buf.liberar();
        return t;
    }

    // le um literal de caractere: 'x' ou '\n', '\t', '\\', '\''. Vira um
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
            char escapado = avancar();
            switch(escapado) {
                case 'n': valor = '\n'; break;
                case 't': valor = '\t'; break;
                case '0': valor = '\0'; break;
                case '\'': valor = '\''; break;
                case '"': valor = '"'; break;
                case '\\': valor = '\\'; break;
                default: valor = (unsigned char)escapado; break;
            }
        } else {
            valor = (unsigned char)c;
        }
        if(fimDoArquivo() || atual() != '\'') {
            erro("esperado apenas um caractere entre aspas simples", linhaAtual, colunaToken, 1);
        }
        avancar(); // fecha aspas simples

        Token t;
        t.tipo = TipoToken::NUMERO;
        char bufNumero[16];
        snprintf(bufNumero, sizeof(bufNumero), "%d", (int)valor);
        t.valor = strdup(bufNumero);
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
            t.valor = strdup(simbolo.texto);
            return t;
        }
        char c = avancar();
        erro(std::string("caractere inesperado '") + c + "'", linhaAtual, colunaToken, 1);
    }
};