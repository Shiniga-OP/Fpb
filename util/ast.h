// util/ast.h
#pragma once
#include <stdlib.h>
#include "config.h"

// operador aritmético ou de bit usado numa expressão binária(a + b, a - b, a / b, a % b, a & b, a | b, a ^ b, a << b, a >> b).
enum class OperadorAritmetico { SOMA, SUBTRACAO, MULTIPLICACAO, DIVISAO, MODULO, E_BIT, OU_BIT, XOU, DESL_ESQ, DESL_DIR };

// tipo declarado de uma variável: int(32 bits, 4 bytes), car(caractere/byte de 8 bits), longo(64 bits, 8 bytes) ou os respectivos ponteiros(car*, int*, longo*, sempre 8 bytes de endereco, mas indexando elementos de largura diferente). Declarado aqui em cima pois CONVERSAO referencia o tipo alvo.
enum class TipoVariavel { INT, CAR, CAR_PONTEIRO, LONGO, LONGO_PONTEIRO, INT_PONTEIRO, NULO_PONTEIRO, BOOL, BOOL_PONTEIRO, BYTE, BYTE_PONTEIRO, CURTO, CURTO_PONTEIRO, ESPACO, ESPACO_PONTEIRO, FLUTUANTE, FLUTUANTE_PONTEIRO, DOBRO, DOBRO_PONTEIRO, CAR_PONTEIRO2 };

// tudo que o compilador sabe de cada TipoVariavel, numa linha por tipo. Ponto ÚNICO de verdade: tipo novo = linha nova aqui(na mesma ordem do enum).
// largura: bytes que o próprio VALOR ocupa(qualquer ponteiro = 8; ESPACO = 8, só por compatibilidade: espaço por valor não passa por aqui).
// sinalizado: sinal do valor, só importa pra largura 1 e 2(car e bool zero-estendem, o resto estende o sinal).
// ponteiro: o ponteiro desse tipo de valor(INT -> INT_PONTEIRO); quem não tem(ou já é ponteiro) aponta pra si mesmo.
// elemento: o que um ponteiro tipado aponta(INT_PONTEIRO -> INT); quem não aponta nada tipado(valores, nulo*, Nome*) aponta pra si mesmo.
struct InfoTipo {
    TipoVariavel tipo;
    int largura;
    bool sinalizado;
    bool flutuante;
    bool ehPonteiro;
    TipoVariavel ponteiro;
    TipoVariavel elemento;
};

constexpr InfoTipo TABELA_TIPOS[] = {
    {TipoVariavel::INT, 4, true, false, false, TipoVariavel::INT_PONTEIRO, TipoVariavel::INT},
    {TipoVariavel::CAR, 1, false, false, false, TipoVariavel::CAR_PONTEIRO, TipoVariavel::CAR},
    {TipoVariavel::CAR_PONTEIRO, 8, true, false, true, TipoVariavel::CAR_PONTEIRO, TipoVariavel::CAR},
    {TipoVariavel::LONGO, 8, true, false, false, TipoVariavel::LONGO_PONTEIRO, TipoVariavel::LONGO},
    {TipoVariavel::LONGO_PONTEIRO, 8, true, false, true, TipoVariavel::LONGO_PONTEIRO, TipoVariavel::LONGO},
    {TipoVariavel::INT_PONTEIRO, 8, true, false, true, TipoVariavel::INT_PONTEIRO, TipoVariavel::INT},
    {TipoVariavel::NULO_PONTEIRO, 8, true, false, true, TipoVariavel::NULO_PONTEIRO, TipoVariavel::NULO_PONTEIRO},
    {TipoVariavel::BOOL, 1, false, false, false, TipoVariavel::BOOL_PONTEIRO, TipoVariavel::BOOL},
    {TipoVariavel::BOOL_PONTEIRO, 8, true, false, true, TipoVariavel::BOOL_PONTEIRO, TipoVariavel::BOOL},
    {TipoVariavel::BYTE, 1, true, false, false, TipoVariavel::BYTE_PONTEIRO, TipoVariavel::BYTE},
    {TipoVariavel::BYTE_PONTEIRO, 8, true, false, true, TipoVariavel::BYTE_PONTEIRO, TipoVariavel::BYTE},
    {TipoVariavel::CURTO, 2, true, false, false, TipoVariavel::CURTO_PONTEIRO, TipoVariavel::CURTO},
    {TipoVariavel::CURTO_PONTEIRO, 8, true, false, true, TipoVariavel::CURTO_PONTEIRO, TipoVariavel::CURTO},
    {TipoVariavel::ESPACO, 8, true, false, false, TipoVariavel::ESPACO, TipoVariavel::ESPACO},
    {TipoVariavel::ESPACO_PONTEIRO, 8, true, false, true, TipoVariavel::ESPACO_PONTEIRO, TipoVariavel::ESPACO_PONTEIRO},
    {TipoVariavel::FLUTUANTE, 4, true, true, false, TipoVariavel::FLUTUANTE_PONTEIRO, TipoVariavel::FLUTUANTE},
    {TipoVariavel::FLUTUANTE_PONTEIRO, 8, true, false, true, TipoVariavel::FLUTUANTE_PONTEIRO, TipoVariavel::FLUTUANTE},
    {TipoVariavel::DOBRO, 8, true, true, false, TipoVariavel::DOBRO_PONTEIRO, TipoVariavel::DOBRO},
    {TipoVariavel::DOBRO_PONTEIRO, 8, true, false, true, TipoVariavel::DOBRO_PONTEIRO, TipoVariavel::DOBRO},
    {TipoVariavel::CAR_PONTEIRO2, 8, true, false, true, TipoVariavel::CAR_PONTEIRO2, TipoVariavel::CAR_PONTEIRO},
};

// confere em tempo de compilação que cada linha está na posição do seu tipo no enum(esquecer ou trocar uma linha não compila).
constexpr bool tabelaTiposEmOrdem() {
    if(sizeof(TABELA_TIPOS) / sizeof(TABELA_TIPOS[0]) != (int)TipoVariavel::CAR_PONTEIRO2 + 1) return false;
    for(int i = 0; i < (int)(sizeof(TABELA_TIPOS) / sizeof(TABELA_TIPOS[0])); i++) {
        if((int)TABELA_TIPOS[i].tipo != i) return false;
    }
    return true;
}
static_assert(tabelaTiposEmOrdem(), "TABELA_TIPOS fora da ordem do enum TipoVariavel");

inline const InfoTipo& infoTipo(TipoVariavel tipo) {
    return TABELA_TIPOS[(int)tipo];
}

// true se "tipo" é um ponteiro com elemento tipado(car*, int*, ...): nulo* e Nome* não contam.
inline bool temElementoTipado(TipoVariavel tipo) {
    return infoTipo(tipo).elemento != tipo;
}

// devolve o ponteiro do tipo de valor dado(ex: INT -> INT_PONTEIRO). Tipo que não tem ponteiro correspondente(ou já é ponteiro) volta igual.
inline TipoVariavel ponteiroDoTipo(TipoVariavel tipo) {
    return infoTipo(tipo).ponteiro;
}

// true se "tipo" é um ponteiro(car*, int*, ..., nulo*, Nome*). Arrays declarados já chegam aqui com o tipo ponteiro.
inline bool tipoEhPonteiro(TipoVariavel tipo) {
    return infoTipo(tipo).ehPonteiro;
}

// tipo de retorno de uma função: "nulo" continua significando "sem retorno"(mesma palavra chave usada hoje pra declarar função), os demais reusam TipoVariavel pra não duplicar o mesmo espaco de tipos.
struct TipoRetorno {
    bool ehNulo;
    TipoVariavel tipo; // valido so se ehNulo == false
    char* nomeEspaco;
};

// propagação: Expressao e ela mesma(recursiva) numa BINARIA ou CONVERSAO.
// esquerda/direita sao guardados por ponteiro(alocados no heap) pra quebrar
// a recursão de tamanho, mesma solução usada em ComandoSe/InstrucaoSe. Em
// CONVERSAO(conversão, ex: (car)45), só "esquerda" e usado: guarda a subexpressao
// sendo convertida, e "tipoConversao" guarda o tipo alvo da conversão.
// propagação: Expressao precisa de ChamadaSistemaCrua*(usada quando um
// "#chamada_sistema" aparece embutido dentro de outra expressao, ex:
// "retorne #chamada_sistema ...;"), mas ChamadaSistemaCrua guarda um
// Vetor<Expressao> dela mesma. Forward declaration aqui quebra o ciclo:
// Expressao só precisa do PONTEIRO(alocado com new), a definição completa
// de ChamadaSistemaCrua continua vindo depois, ja que só ai ela pode usar Expressao por valor dentro do Vetor.
struct ChamadaSistemaCrua;
struct Condicao;

struct Expressao {
    enum class Tipo {
        TEXTO_LITERAL, IDENTIFICADOR,
        NUMERO_LITERAL, DECIMAL_LITERAL,
        BINARIA, CONVERSAO,
        CHAMADA_FUNCAO, BYTES,
        INDEXACAO, CHAMADA_SISTEMA,
        ACESSO_CAMPO, ENDERECO,
        TERNARIA, ATRIBUICAO,
        NOVO, // "novo Nome(args)": nomeFuncao = nome da classe, argumentosFuncao = argumentos do construtor
        REGISTRADOR_SISTEMA, // "#ler_reg<NOME>" (esquerda == nullptr) ou "#escrever_reg<NOME, valor>" (esquerda = valor). valor = nome do registrador
        LISTA // "{ a, b, c }": argumentosFuncao = itens(cada item pode ser outra LISTA). Só vale na inicialização de variável de espaço com método "@lista"
    } tipo = Tipo::IDENTIFICADOR;
    char* valor = nullptr; // dono: quem criou a expressao(strdup). usado quando tipo != BINARIA e tipo != CONVERSAO e tipo != CHAMADA_FUNCAO e tipo != BYTES e tipo != INDEXACAO e tipo != CHAMADA_SISTEMA
    OperadorAritmetico operadorAritmetico{}; // usado quando tipo == BINARIA
    TipoVariavel tipoConversao{}; // usado quando tipo == CONVERSAO: tipo alvo da conversão, ex: (car) ou (int)
    Expressao* esquerda = nullptr; // dono: quem criou a expressao(alocado com new). valido se tipo == BINARIA(operando esquerdo), CONVERSAO(subexpressao convertida) ou INDEXACAO(ponteiro sendo indexado, ex: "txt" em txt[i])
    Expressao* direita = nullptr; // dono: idem. válido se tipo == BINARIA ou INDEXACAO(indice, ex: "i" em txt[i])
    char* nomeFuncao = nullptr; // dono: quem criou a expressao(strdup). usado quando tipo == CHAMADA_FUNCAO
    Vetor<Expressao>* argumentosFuncao = nullptr; // dono: quem criou a expressao(alocado com new). usado quando tipo == CHAMADA_FUNCAO
    bool bytesEhTipoLiteral = false; // usado quando tipo == BYTES: true se veio de bytes(int/car/car*), false se veio de bytes(variavel)
    TipoVariavel bytesTipoLiteral{}; // usado quando tipo == BYTES e bytesEhTipoLiteral == true
    char* bytesNomeVariavel = nullptr; // dono: quem criou a expressao(strdup). usado quando tipo == BYTES e bytesEhTipoLiteral == false
    bool enderecoDeValor = false; // usado quando tipo == ENDERECO: true em "@(expr)"(o valor de expr é tratado como endereço), false em "@nome"(endereço da variável "nome"). "esquerda" guarda expr ou o IDENTIFICADOR
    ChamadaSistemaCrua* chamadaSistema = nullptr; // dono: quem criou a expressao(alocado com new). usado quando tipo == CHAMADA_SISTEMA: "#chamada_sistema id, arg1, ...;" usada como EXPRESSAO(ex: "retorne #chamada_sistema ...;", "escrever(#chamada_sistema ...)", dentro de "se(#chamada_sistema ... == 0)"). O valor da expressao e' o retorno da syscall(x0), igual "nome = #chamada_sistema ..." na declaracao/reatribuicao, so que aqui embutido dentro de outra expressao maior em vez de sozinho num comando.
    Condicao* condicaoTernaria = nullptr; // dono: quem criou a expressao(alocado com new). usado quando tipo == TERNARIA: "esquerda" é o valor se verdadeira e "direita" o valor se falsa
    
    void liberar() {
        free(valor);
        valor = nullptr;
        if(tipo == Tipo::BINARIA) {
            esquerda->liberar();
            delete esquerda;
            esquerda = nullptr;
            direita->liberar();
            delete direita;
            direita = nullptr;
        } else if(tipo == Tipo::CONVERSAO || tipo == Tipo::ACESSO_CAMPO || tipo == Tipo::ENDERECO) { // ACESSO_CAMPO: esquerda = base(IDENTIFICADOR), valor = nome do campo(strdup)
            esquerda->liberar();
            delete esquerda;
            esquerda = nullptr;
        } else if(tipo == Tipo::INDEXACAO) {
            esquerda->liberar();
            delete esquerda;
            esquerda = nullptr;
            direita->liberar();
            delete direita;
            direita = nullptr;
        } else if(tipo == Tipo::CHAMADA_FUNCAO || tipo == Tipo::NOVO || tipo == Tipo::LISTA) {
            free(nomeFuncao);
            nomeFuncao = nullptr;
            for(int i = 0; i < argumentosFuncao->tam; i++) (*argumentosFuncao)[i].liberar();
            argumentosFuncao->liberar();
            delete argumentosFuncao;
            argumentosFuncao = nullptr;
        } else if(tipo == Tipo::BYTES) {
            free(bytesNomeVariavel);
            bytesNomeVariavel = nullptr;
        } else if(tipo == Tipo::CHAMADA_SISTEMA) {
            liberarChamadaSistemaDeExpressao();
        } else if(tipo == Tipo::REGISTRADOR_SISTEMA) {
            if(esquerda) {
                esquerda->liberar();
                delete esquerda;
                esquerda = nullptr;
            }
        } else if(tipo == Tipo::TERNARIA) {
            liberarCondicaoTernaria();
            esquerda->liberar();
            delete esquerda;
            esquerda = nullptr;
            direita->liberar();
            delete direita;
            direita = nullptr;
        }
    }
    void liberarChamadaSistemaDeExpressao(); // implementada apos ChamadaSistemaCrua estar definida por completo(ver mais abaixo no arquivo)
    void liberarCondicaoTernaria(); // implementada apos Condicao estar definida por completo
};

// "nome" como expressão IDENTIFICADOR(copia o texto: quem recebe libera com liberar() ou free(valor)).
inline Expressao criarIdentificador(const char* nome) {
    Expressao e;
    e.tipo = Expressao::Tipo::IDENTIFICADOR;
    e.valor = strdup(nome);
    return e;
}

// "base.campo" como expressão ACESSO_CAMPO(esquerda = IDENTIFICADOR base). liberar() solta tudo.
inline Expressao criarAcessoCampo(const char* base, const char* campo) {
    Expressao e;
    e.tipo = Expressao::Tipo::ACESSO_CAMPO;
    e.valor = strdup(campo);
    e.esquerda = new Expressao(criarIdentificador(base));
    return e;
}

// uma chamada de funcao dentro de um corpo: escrever("Ola\n");
struct ChamadaFuncao {
    char* nome; // dono: quem criou a chamada(strdup)
    Vetor<Expressao> argumentos;

    void iniciar() {
        nome = nullptr;
        argumentos.iniciar();
    }
    void liberar() {
        free(nome);
        nome = nullptr;
        for(int i = 0; i < argumentos.tam; i++) argumentos[i].liberar();
        argumentos.liberar();
    }
};

// chamada de sistema crua dentro do corpo: #chamada_sistema número, saida, msg, tamanho_msg;
// ou, com captura de retorno: nome = #chamada_sistema número, arg1, arg2, ...;
// o primeiro identificador apos o "id" e o numero da chamada de sistema, os demais sao os argumentos em ordem, na mesma ordem da syscall real.
struct ChamadaSistemaCrua {
    Vetor<Expressao> identificadores; // dono: quem criou a chamada
    bool temDestino; // true se a forma "nome = #chamada_sistema ..." foi usada
    char* nomeDestino; // dono: quem criou a chamada(strdup). valido so se temDestino == true

    void iniciar() {
        identificadores.iniciar();
        temDestino = false;
        nomeDestino = nullptr;
    }
    void liberar() {
        for(int i = 0; i < identificadores.tam; i++) identificadores[i].liberar();
        identificadores.liberar();
        free(nomeDestino);
        nomeDestino = nullptr;
    }
};

// definida so agora, pois precisa de ChamadaSistemaCrua completa(ver
// forward declaration e comentario junto de Expressao::chamadaSistema no
// topo do arquivo: quebra a dependencia circular Expressao<->ChamadaSistemaCrua).
inline void Expressao::liberarChamadaSistemaDeExpressao() {
    chamadaSistema->liberar();
    delete chamadaSistema;
    chamadaSistema = nullptr;
}

// declaracao de variável com valor inicial: int numero = 1; ou car* msg = "ola"; ou car letra = (car)65;
// ou, com valor vindo de chamada de sistema: nulo* p = #chamada_sistema 3, ...;(ver ehChamadaSistema)
struct DeclaracaoVariavel {
    TipoVariavel tipo;
    char* nome; // dono: quem criou a declaracao(strdup)
    Expressao valorInicial; // valido so se ehChamadaSistema == false
    bool ehChamadaSistema; // true se "tipo nome = #chamada_sistema ...;" foi usada(valor inicial vem do retorno da syscall, x0, em vez de uma expressão normal)
    ChamadaSistemaCrua chamadaSistemaInicial; // valido so se ehChamadaSistema == true

    bool ehArray;
    int tamArray;
    char* nomeEspaco; // dono: quem criou a declaracao(strdup). nome do #espaco quando tipo == ESPACO ou ESPACO_PONTEIRO, senao nullptr
    Vetor<Expressao> listaInicial; // usado so quando tipo == ESPACO e temLista == true: "Nome var = { e1, e2 };"
    bool ehFinal; // true se declarada com "final": o valor é constante em tempo de compilação e a variável não ocupa slot
    bool temLista;
    int alinhamento = 0; // "@alinhado(n)" antes de "estatico": alinhamento do array global em bytes(potência de 2). 0 = o da largura do elemento
    
    void iniciar() {
        nome = nullptr;
        alinhamento = 0;
        ehChamadaSistema = false;
        ehFinal = false;
        ehArray = false;
        tamArray = 0;
        nomeEspaco = nullptr;
        listaInicial.iniciar();
        temLista = false;
    }
    
    void liberar() {
        free(nome);
        nome = nullptr;
        free(nomeEspaco);
        nomeEspaco = nullptr;
        if(tipo == TipoVariavel::ESPACO || temLista) {
            for(int i = 0; i < listaInicial.tam; i++) listaInicial[i].liberar();
            listaInicial.liberar();
        } else if(ehChamadaSistema) chamadaSistemaInicial.liberar();
        else if(!ehArray) valorInicial.liberar();
    }
};

// operador de comparacao usado na condição de um "se".
enum class OperadorComparacao { IGUAL, DIFERENTE, MAIOR, MENOR, MAIOR_IGUAL, MENOR_IGUAL };

// condicao de um "se"/"enquanto". COMPARACAO: esquerda OP direita, ex: num == num2.
// E / OU: combinacao de duas condicoes("&&" / "||"), guardadas por ponteiro(alocadas no heap) pra quebrar a recursao de tamanho.
struct Condicao {
    enum class Tipo { COMPARACAO, E, OU } tipo;
    Expressao esquerda; // so COMPARACAO
    OperadorComparacao operador; // so COMPARACAO
    Expressao direita; // so COMPARACAO
    Condicao* condEsquerda = nullptr; // dono: quem criou a condicao(alocado com new). so E/OU
    Condicao* condDireita = nullptr; // dono: idem. so E/OU

    void liberar() {
        if(tipo == Tipo::COMPARACAO) {
            esquerda.liberar();
            direita.liberar();
        } else {
            condEsquerda->liberar();
            delete condEsquerda;
            condEsquerda = nullptr;
            condDireita->liberar();
            delete condDireita;
            condDireita = nullptr;
        }
    }
};

inline void Expressao::liberarCondicaoTernaria() {
    condicaoTernaria->liberar();
    delete condicaoTernaria;
    condicaoTernaria = nullptr;
}

// reatribuicao de uma variável já declarada: nome = expr;
struct Reatribuicao {
    char* nome; // dono: quem criou a reatribuição(strdup)
    Expressao valor;

    void iniciar() {
        nome = nullptr;
    }
    void liberar() {
        free(nome);
        nome = nullptr;
        valor.liberar();
    }
};

// escrita indexada num ponteiro ja declarado: nome[indice] = expr;
// ex: txt[i] = 65; grava 1 byte(car) no endereco nome+indice.
struct AtribuicaoIndexada {
    char* nome; // dono: quem criou a atribuicao(strdup). nome do ponteiro(car*) sendo indexado
    char* campo; // dono: idem. nullptr em "nome[i] = v"; nome do campo ponteiro em "nome.campo[i] = v"
    Expressao indice;
    Expressao valor;

    void iniciar() {
        nome = nullptr;
        campo = nullptr;
    }
    void liberar() {
        free(nome);
        nome = nullptr;
        free(campo);
        campo = nullptr;
        indice.liberar();
        valor.liberar();
    }
};

// escrita num campo de um espaco(struct) ja declarado: nome.campo = expr;
// "x.c += e" e "x.c++" viram "x.c = x.c + e" no analisador, igual Reatribuicao.
struct AtribuicaoCampo {
    char* nome; // dono: quem criou a atribuicao(strdup). nome da variavel do espaco
    char* campo; // dono: idem. nome do campo
    Expressao valor;

    void iniciar() {
        nome = nullptr;
        campo = nullptr;
    }
    void liberar() {
        free(nome);
        nome = nullptr;
        free(campo);
        campo = nullptr;
        valor.liberar();
    }
};

struct ComandoApagar {
    Expressao alvo;
    
    void liberar() {
        alvo.liberar();
    }
};

// propagação: Comando e ComandoSe se referenciam mutuamente. Os corpos de
// ComandoSe sao guardados por ponteiro(alocados no heap) pra quebrar a
// recursao de tamanho: Vetor<Comando> dentro de Comando não compila,
// pois Comando ainda estaria incompleto no momento da definicao.
struct Comando;

// comando "se(condicao) { entao } senao { senaoCorpo }". "senao" e
// opcional(temSenao == false). "senao se" e representado com senaoCorpo
// tendo um unico Comando do tipo SE(aninhado).
struct ComandoSe {
    Condicao condicao;
    Vetor<Comando>* entao; // dono: quem criou o ComandoSe(alocado com new)
    Vetor<Comando>* senaoCorpo; // dono: idem. só valido se temSenao == true
    bool temSenao = false;

    void iniciar() {
        entao = new Vetor<Comando>();
        entao->iniciar();
        senaoCorpo = nullptr;
        temSenao = false;
    }
    void liberar();
};

// comando "enquanto(condicao) { corpo }": repete o corpo enquanto a
// condição for verdadeira. Mesma forma de ComandoSe(só sem "senao").
struct ComandoEnquanto {
    Condicao condicao;
    Vetor<Comando>* corpo; // dono: quem criou o ComandoEnquanto(alocado com new)

    void iniciar() {
        corpo = new Vetor<Comando>();
        corpo->iniciar();
    }
    void liberar();
};

// comando "por(inicio; condicao; passo) { corpo }". "inicio" e "passo" têm 0 ou 1 Comando
// (declaração/reatribuição e reatribuição, respectivamente). O GeradorIR desdobra em:
// inicio; enquanto(condicao) { corpo; passo; }
struct ComandoPor {
    Vetor<Comando>* inicio; // dono: quem criou o ComandoPor(alocado com new)
    Condicao condicao;
    Vetor<Comando>* passo; // dono: idem
    Vetor<Comando>* corpo; // dono: idem

    void iniciar() {
        inicio = new Vetor<Comando>();
        inicio->iniciar();
        passo = new Vetor<Comando>();
        passo->iniciar();
        corpo = new Vetor<Comando>();
        corpo->iniciar();
    }
    void liberar();
};

// comando "retorne expr;"(funcao tipada) ou "retorne;"(funcao nulo, sem valor).
struct ComandoRetorne {
    bool temValor;
    Expressao valor; // valido so se temValor == true

    void liberar() {
        if(temValor) valor.liberar();
    }
};

// "#instrucao<NOME>;": instrução crua da arquitetura. O gerador converte o texto em InstrucaoId.
struct ComandoInstrucao {
    char* texto = nullptr; // dono: quem criou o comando(strdup)

    void liberar() {
        free(texto);
        texto = nullptr;
    }
};

// "tentar { corpo } pegar(Nome* var) { pegar }"
struct ComandoTentar {
    Vetor<Comando>* corpo;
    Vetor<Comando>* pegar;
    char* nomeEspaco;
    char* nomeVar;

    void iniciar() {
        corpo = new Vetor<Comando>();
        corpo->iniciar();
        pegar = new Vetor<Comando>();
        pegar->iniciar();
        nomeEspaco = nullptr;
        nomeVar = nullptr;
    }
    void liberar();
};

// "lancar expr;": expr é um objeto(Nome*)
struct ComandoLancar {
    Expressao valor;

    void liberar() {
        valor.liberar();
    }
};

// um comando dentro do corpo de uma função: declaracao de variável,
// chamada de função normal, chamada de sistema crua, "se", "enquanto", "retorne" ou atribuição indexada(txt[i] = valor).
struct Comando {
    enum class Tipo {
        DECLARACAO_VARIAVEL, REATRIBUICAO,
        CHAMADA_FUNCAO, CHAMADA_SISTEMA_CRUA,
        SE, ENQUANTO, POR, APAGAR,
        RETORNE, ATRIBUICAO_INDEXADA, ATRIBUICAO_CAMPO,
        EXPRESSAO, INSTRUCAO_CRUA, PARE, CONTINUE, TENTAR, LANCAR
    } tipo;
    DeclaracaoVariavel declaracaoVariavel;
    Reatribuicao reatribuicao;
    ChamadaFuncao chamadaFuncao;
    ChamadaSistemaCrua chamadaSistemaCrua;
    ComandoSe comandoSe;
    ComandoEnquanto comandoEnquanto;
    ComandoPor comandoPor;
    ComandoRetorne comandoRetorne;
    ComandoApagar comandoApagar;
    AtribuicaoIndexada atribuicaoIndexada;
    AtribuicaoCampo atribuicaoCampo;
    Expressao expressao;
    ComandoInstrucao instrucaoCrua;
    ComandoTentar comandoTentar;
    ComandoLancar comandoLancar;
    // posição do comando no fonte, pro gerador apontar o erro dele. "coluna" em bytes, base 1. arquivo -1 = sem posição(comando montado pelo próprio compilador)
    int arquivo = -1;
    int linha = 0;
    int coluna = 0;
    int tam = 0;

    void liberar() {
        if(tipo == Tipo::DECLARACAO_VARIAVEL) declaracaoVariavel.liberar();
        else if(tipo == Tipo::REATRIBUICAO) reatribuicao.liberar();
        else if(tipo == Tipo::CHAMADA_FUNCAO) chamadaFuncao.liberar();
        else if(tipo == Tipo::CHAMADA_SISTEMA_CRUA) chamadaSistemaCrua.liberar();
        else if(tipo == Tipo::SE) comandoSe.liberar();
        else if(tipo == Tipo::ENQUANTO) comandoEnquanto.liberar();
        else if(tipo == Tipo::POR) comandoPor.liberar();
        else if(tipo == Tipo::RETORNE) comandoRetorne.liberar();
        else if(tipo == Tipo::ATRIBUICAO_INDEXADA) atribuicaoIndexada.liberar();
        else if(tipo == Tipo::ATRIBUICAO_CAMPO) atribuicaoCampo.liberar();
        else if(tipo == Tipo::APAGAR) comandoApagar.liberar();
        else if(tipo == Tipo::EXPRESSAO) expressao.liberar();
        else if(tipo == Tipo::INSTRUCAO_CRUA) instrucaoCrua.liberar();
        else if(tipo == Tipo::TENTAR) comandoTentar.liberar();
        else if(tipo == Tipo::LANCAR) comandoLancar.liberar();
    }
};

// definida só agora, pois precisa de Comando completo(pra chamar liberar()
// de cada elemento dos vetores "entao"/"senaoCorpo").
inline void ComandoSe::liberar() {
    for(int i = 0; i < entao->tam; i++) (*entao)[i].liberar();
    entao->liberar();
    delete entao;
    entao = nullptr;
    if(senaoCorpo) {
        for(int i = 0; i < senaoCorpo->tam; i++) (*senaoCorpo)[i].liberar();
        senaoCorpo->liberar();
        delete senaoCorpo;
        senaoCorpo = nullptr;
    }
    condicao.liberar();
}

// definida só agora, pelo mesmo motivo de ComandoSe::liberar() acima.
inline void ComandoEnquanto::liberar() {
    for(int i = 0; i < corpo->tam; i++) (*corpo)[i].liberar();
    corpo->liberar();
    delete corpo;
    corpo = nullptr;
    condicao.liberar();
}

inline void liberarBlocoComandos(Vetor<Comando>*& bloco) {
    for(int i = 0; i < bloco->tam; i++) (*bloco)[i].liberar();
    bloco->liberar();
    delete bloco;
    bloco = nullptr;
}

inline void ComandoPor::liberar() {
    liberarBlocoComandos(inicio);
    liberarBlocoComandos(passo);
    liberarBlocoComandos(corpo);
    condicao.liberar();
}

inline void ComandoTentar::liberar() {
    liberarBlocoComandos(corpo);
    liberarBlocoComandos(pegar);
    free(nomeEspaco);
    nomeEspaco = nullptr;
    free(nomeVar);
    nomeVar = nullptr;
}

// parâmetro formal de uma função: int nome ou car* nome
struct Parametro {
    TipoVariavel tipo;
    char* nome; // dono: quem criou o parâmetro(strdup)
    bool ehVariadico = false; // true se declarado como "longo... nome": o tipo guardado já é longo*, e a chamada empacota os argumentos extras num array de longo
    char* nomeEspaco = nullptr; // dono: quem criou o parametro(strdup). nome do #espaco quando tipo == ESPACO_PONTEIRO

    void liberar() {
        free(nome);
        nome = nullptr;
        free(nomeEspaco);
        nomeEspaco = nullptr;
    }
};

// declaração de função com corpo normal(ex: inicio)
struct DeclaracaoFuncao {
    char* nome; // dono: quem criou a declaracao(strdup)
    Vetor<Parametro> parametros;
    Vetor<Comando> corpo;
    TipoRetorno tipoRetorno; // "nulo" ou int/car/car*
    bool ehVariadica = false; // true se o último parâmetro é "longo... nome"
    bool ehExterna = false;
    bool ehExportada = false;
    bool ehNua = false; // "@nua": sem prólogo, epílogo nem ret. Só registradores(sem slot na pilha), sem parâmetros nem retorno
    bool ehExcecao = false; // "@excecao": salva x0..x30/ELR/SPSR na entrada e restaura com eret na saída. Sem parâmetros nem retorno
    bool ehFinal = false; // "final": se todos os argumentos da chamada são constantes, o corpo roda na compilação e a chamada vira constante
    // posição do nome da função no fonte, pros erros da função inteira(ex: faltou "retorne"). arquivo -1 = sem posição
    int arquivo = -1;
    int linha = 0;
    int coluna = 0;
    int tam = 0;
    
    void iniciar() {
        nome = nullptr;
        parametros.iniciar();
        corpo.iniciar();
        tipoRetorno.ehNulo = true;
        ehVariadica = false;
        ehExterna = false;
        ehNua = false;
        ehExcecao = false;
        ehFinal = false;
        arquivo = -1;
        linha = 0;
        coluna = 0;
        tam = 0;
    }
    void liberar() {
        free(nome);
        nome = nullptr;
        for(int i = 0; i < parametros.tam; i++) parametros[i].liberar();
        parametros.liberar();
        for(int i = 0; i < corpo.tam; i++) corpo[i].liberar();
        corpo.liberar();
    }
};

// campo de um #espaco: "int x;" ou "car* ptr;". A posicao em bytes nao fica aqui: o GeradorIR calcula o layout(precisa de larguraDoTipo).
struct CampoEspaco {
    TipoVariavel tipo;
    char* nome; // dono: quem criou o campo(strdup)
    char* nomeEspaco = nullptr; // nome do #espaco quando tipo == ESPACO_PONTEIRO, senão nullptr
    bool ehRepresentante = false; // true se declarado com "representante": é o campo que "xs[i]" indexa

    void liberar() {
        free(nome);
        nome = nullptr;
    }
};

// campo "estatico" de uma #classe: uma variável global com nome "Classe.campo". Não entra no layout do objeto. O valor inicial é sempre uma constante inteira(0 se omitido).
struct CampoEstatico {
    TipoVariavel tipo;
    char* nome; // dono: quem criou o campo(strdup)
    long valorInicial; // se tipo é flu/dobro(só com final), guarda o padrão de bits
    bool ehFinal = false; // true se "estatico final": vira constante inline, sem variável global nem leitura

    void liberar() {
        free(nome);
        nome = nullptr;
    }
};

// método não estático declarado numa #classe. Guarda só o nome e se veio marcado com "@sobrepor"(a função em si vai pra Programa.funcoes como "Classe_nome").
struct MetodoDeclarado {
    char* nome; // dono: quem criou o método(strdup)
    bool ehSobrepor;
    bool ehConsulta = false; // "@consulta" numa #interface: "obj.metodo(Tipo)" passa o iid de Tipo, guarda o resultado num buffer e devolve o ponteiro(0 se falhou)
    bool ehLista = false; // true se veio marcado com "@lista": é o método que recebe cada item de "Nome x = { a, b };"
    bool ehUnico = false; // "@unico": nenhuma subclasse pode sobrepor este método
    // posição do nome do método no fonte(no destrutor, "~Nome"), pros erros de validarHeranca. arquivo -1 = sem posição
    int arquivo = -1;
    int linha = 0;
    int coluna = 0;
    int tam = 0;

    void liberar() {
        free(nome);
        nome = nullptr;
    }
};

// "#espaco Nome { int x; car* ptr; }": tipo composto(struct). Uma #classe vira um destes.
// "#classe Nome herda Base": "base" guarda o nome de Base e os campos de Base vêm primeiro no layout.
struct DeclaracaoEspaco {
    char* nome; // dono: quem criou a declaracao(strdup)
    Vetor<CampoEspaco> campos; // só os campos próprios: os da base ficam na base
    char* base; // dono: quem criou a declaracao(strdup). nullptr se não herda
    Vetor<CampoEstatico> estaticos;
    Vetor<MetodoDeclarado> metodos; // só os não estáticos
    bool temIid = false; // "#interface" com "iid n1, n2;": identificador de 16 bytes da interface, lido por "Interface.iid"
    long iid0 = 0;
    long iid1 = 0;
    bool ehInterface = false; // "#interface": só métodos sem corpo, chamados pela tabela de funções do objeto(obj[0]); a posição na tabela é a ordem de declaração
    bool ehExportada = false; // "@exportar #classe": os métodos são exportados da .so e quem usa a classe não sabe quem a sobrepõe, então o método sem "@unico" sempre vai pela tabela

    void iniciar() {
        nome = nullptr;
        ehInterface = false;
        ehExportada = false;
        temIid = false;
        iid0 = 0;
        iid1 = 0;
        campos.iniciar();
        base = nullptr;
        estaticos.iniciar();
        metodos.iniciar();
    }
    void liberar() {
        free(nome);
        nome = nullptr;
        for(int i = 0; i < campos.tam; i++) campos[i].liberar();
        campos.liberar();
        free(base);
        base = nullptr;
        for(int i = 0; i < estaticos.tam; i++) estaticos[i].liberar();
        estaticos.liberar();
        for(int i = 0; i < metodos.tam; i++) metodos[i].liberar();
        metodos.liberar();
    }
};

struct Inclusao {
    char* caminho; // dono: quem criou a inclusao(strdup)
    int linha = 0; // posição do texto do caminho no #incluir, pra apontar erros de abertura
    int coluna = 0;
    int tam = 0;
    int arquivo = -1;

    void liberar() {
        free(caminho);
        caminho = nullptr;
    }
};

struct Programa {
    Vetor<Inclusao> inclusoes;
    Vetor<DeclaracaoEspaco> espacos;
    Vetor<DeclaracaoFuncao> funcoes;
    Vetor<Inclusao> ligacoes;
    Vetor<DeclaracaoVariavel> variaveisGlobais;
    char* alvo;

    void iniciar() {
        inclusoes.iniciar();
        espacos.iniciar();
        funcoes.iniciar();
        ligacoes.iniciar();
        variaveisGlobais.iniciar();
        alvo = nullptr;
    }
    void liberar() {
        for(int i = 0; i < inclusoes.tam; i++) inclusoes[i].liberar();
        inclusoes.liberar();
        for(int i = 0; i < espacos.tam; i++) espacos[i].liberar();
        espacos.liberar();
        for(int i = 0; i < funcoes.tam; i++) funcoes[i].liberar();
        funcoes.liberar();
        for(int i = 0; i < ligacoes.tam; i++) ligacoes[i].liberar();
        ligacoes.liberar();
        for(int i = 0; i < variaveisGlobais.tam; i++) variaveisGlobais[i].liberar();
        variaveisGlobais.liberar();
        free(alvo);
    }
};