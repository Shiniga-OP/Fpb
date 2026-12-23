// compilador/entrada/ast.h
#pragma once
#include <string>
#include <vector>
#include <deque>
#include "config.h"
#include "operadores.h"

enum class TipoVariavel { INT, CAR, CAR_PONTEIRO, LONGO, LONGO_PONTEIRO, INT_PONTEIRO, NULO_PONTEIRO, BOOL, BOOL_PONTEIRO, BYTE, BYTE_PONTEIRO, CURTO, CURTO_PONTEIRO, ESPACO, ESPACO_PONTEIRO, FLUTUANTE, FLUTUANTE_PONTEIRO, DOBRO, DOBRO_PONTEIRO };

// tudo que o compilador sabe de cada TipoVariavel, numa linha por tipo. Ponto ÚNICO de verdade: tipo novo = linha nova aqui(na mesma ordem do enum).
// Ponteiro de mais de um nível(int**, car***, nulo**...) não tem linha: nasce sob demanda em apontadorPara.
// largura: bytes que o próprio VALOR ocupa(qualquer ponteiro = 8; ESPACO = 8, só por compatibilidade).
// sinalizado: só importa pra largura 1 e 2(car e bool zero-estendem, o resto estende o sinal).
// ponteiro: o ponteiro desse tipo de valor(INT -> INT_PONTEIRO); quem não tem(ou já é ponteiro) aponta pra si mesmo. Só vale pra tipo de valor: o nível acima de um ponteiro sai de apontadorPara().
// elemento: o que um ponteiro tipado aponta(INT_PONTEIRO -> INT); quem não aponta nada tipado aponta pra si mesmo.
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
};

constexpr int TOTAL_TIPOS = sizeof(TABELA_TIPOS) / sizeof(TABELA_TIPOS[0]);

// cada linha precisa estar na posição do seu tipo no enum
constexpr bool tabelaTiposEmOrdem() {
    if(TOTAL_TIPOS != (int)TipoVariavel::DOBRO_PONTEIRO + 1) return false;
    for(int i = 0; i < TOTAL_TIPOS; i++) {
        if((int)TABELA_TIPOS[i].tipo != i) return false;
    }
    return true;
}
static_assert(tabelaTiposEmOrdem(), "TABELA_TIPOS fora da ordem do enum TipoVariavel");

// tipos ponteiro de mais de um nível(int**, car***, nulo**...) moram aqui, criados por apontadorPara.
// O id de cada um é TOTAL_TIPOS + posição, então TipoVariavel continua sendo só um número que passa por todo o compilador.
// deque porque um InfoTipo já entregue por infoTipo() não pode mudar de endereço quando nasce outro tipo.
inline std::deque<InfoTipo>& tiposCriados() {
    static std::deque<InfoTipo> criados;
    return criados;
}

inline const InfoTipo& infoTipo(TipoVariavel tipo) {
    int indice = (int)tipo;
    if(indice < TOTAL_TIPOS) return TABELA_TIPOS[indice];
    return tiposCriados()[indice - TOTAL_TIPOS];
}

// true se "tipo" é um ponteiro com elemento tipado(car*, int*, int**...): nulo* e Nome* não contam.
inline bool temElementoTipado(TipoVariavel tipo) { return infoTipo(tipo).elemento != tipo; }

// ponteiro do tipo de valor dado(INT -> INT_PONTEIRO). Quem não tem ponteiro(ou já é ponteiro) volta igual. Pra subir de um ponteiro use apontadorPara.
inline TipoVariavel ponteiroDoTipo(TipoVariavel tipo) { return infoTipo(tipo).ponteiro; }

inline bool tipoEhPonteiro(TipoVariavel tipo) { return infoTipo(tipo).ehPonteiro; }

// o tipo que aponta pra "tipo", um nível acima: INT -> INT_PONTEIRO -> int** -> int*** ...(vale pra qualquer valor e pra qualquer ponteiro, inclusive nulo*).
// O mesmo tipo sempre devolve o mesmo id.
// Nome* sobe como qualquer ponteiro(Nome**, Nome***...): o nome do espaço não viaja no TipoVariavel, viaja ao lado dele(nomeEspaco da variável, do parâmetro, do campo e do retorno). ESPACO(por valor) não tem nível acima e volta igual.
inline TipoVariavel apontadorPara(TipoVariavel tipo) {
    const InfoTipo& info = infoTipo(tipo);
    if(!info.ehPonteiro) return info.ponteiro;
    std::deque<InfoTipo>& criados = tiposCriados();
    for(size_t i = 0; i < criados.size(); i++) {
        if(criados[i].elemento == tipo) return criados[i].tipo;
    }
    TipoVariavel novo = (TipoVariavel)(TOTAL_TIPOS + (int)criados.size());
    criados.push_back(InfoTipo{novo, 8, true, false, true, novo, tipo});
    return novo;
}

// quantos '*' além do primeiro um ponteiro de espaço tem: 0 em Nome*, 1 em Nome**, 2 em Nome***... -1 se o tipo não é ponteiro de espaço(int**, Nome por valor, tipo de valor...).
inline int niveisPonteiroEspaco(TipoVariavel tipo) {
    int niveis = 0;
    while((int)tipo >= TOTAL_TIPOS) {
        tipo = tiposCriados()[(int)tipo - TOTAL_TIPOS].elemento;
        niveis++;
    }
    return tipo == TipoVariavel::ESPACO_PONTEIRO ? niveis : -1;
}

// tipo de retorno de uma função: "nulo" = sem retorno, os demais reusam TipoVariavel.
struct TipoRetorno {
    bool ehNulo = true;
    TipoVariavel tipo{};
    std::string nomeEspaco;
};

// Expressao, ChamadaSistemaCrua e Condicao se referenciam: os ponteiros(Ptr) quebram a recursão de tamanho.
// Só use Expressao por valor(copiar, destruir, criar) depois que as três estiverem completas: as funções auxiliares ficam no fim.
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
        REGISTRADOR_SISTEMA, // "#ler_reg<NOME>"(esquerda vazia) ou "#escrever_reg<NOME, valor>"(esquerda = valor). valor = nome do registrador
        LISTA // "{ a, b, c }": argumentosFuncao = itens(cada item pode ser outra LISTA). Só vale na inicialização de variável de espaço com método "@lista"
    } tipo = Tipo::IDENTIFICADOR;
    std::string valor;
    OperadorAritmetico operadorAritmetico{}; // BINARIA
    TipoVariavel tipoConversao{}; // CONVERSAO: tipo alvo
    Ptr<Expressao> esquerda; // BINARIA(esquerdo), CONVERSAO(convertida), INDEXACAO(ponteiro indexado), ACESSO_CAMPO(base), ENDERECO, TERNARIA(valor se verdadeira), BYTES("bytes(nome[indice])": o índice; vazio em "bytes(nome)")
    Ptr<Expressao> direita; // BINARIA, INDEXACAO(índice), TERNARIA(valor se falsa)
    std::string nomeFuncao; // CHAMADA_FUNCAO, NOVO
    std::vector<Expressao> argumentosFuncao; // CHAMADA_FUNCAO, NOVO, LISTA
    bool bytesEhTipoLiteral = false; // BYTES: true se veio de bytes(int/car/car*), false se veio de bytes(variavel)
    TipoVariavel bytesTipoLiteral{};
    std::string bytesNomeVariavel;
    bool enderecoDeValor = false; // ENDERECO: true em "@(expr)", false em "@nome"
    Ptr<ChamadaSistemaCrua> chamadaSistema; // CHAMADA_SISTEMA: "#chamada_sistema ..." embutida em outra expressão
    Ptr<Condicao> condicaoTernaria; // TERNARIA
};

// "tipo nome = #chamada_sistema id, arg1, ...;" ou só "#chamada_sistema id, arg1, ...;"
// identificadores[0] é o número da chamada, os demais são os argumentos em ordem.
struct ChamadaSistemaCrua {
    std::vector<Expressao> identificadores;
    bool temDestino = false; // true se a forma "nome = #chamada_sistema ..." foi usada
    std::string nomeDestino;
};

struct ChamadaFuncao {
    std::string nome;
    std::vector<Expressao> argumentos;
};

// condição de um "se"/"enquanto". COMPARACAO: esquerda OP direita. E / OU: combinação de duas condições("&&" / "||").
struct Condicao {
    enum class Tipo { COMPARACAO, E, OU } tipo{};
    Expressao esquerda; // só COMPARACAO
    OperadorComparacao operador{}; // só COMPARACAO
    Expressao direita; // só COMPARACAO
    Ptr<Condicao> condEsquerda; // só E/OU
    Ptr<Condicao> condDireita; // só E/OU
};

inline Expressao criarIdentificador(const std::string& nome) {
    Expressao e;
    e.tipo = Expressao::Tipo::IDENTIFICADOR;
    e.valor = nome;
    return e;
}

// "base.campo" como ACESSO_CAMPO(esquerda = IDENTIFICADOR base)
inline Expressao criarAcessoCampo(const std::string& base, const std::string& campo) {
    Expressao e;
    e.tipo = Expressao::Tipo::ACESSO_CAMPO;
    e.valor = campo;
    e.esquerda = criarIdentificador(base);
    return e;
}

// declaração de variável: int numero = 1; car* msg = "ola"; nulo* p = #chamada_sistema 3, ...;
struct DeclaracaoVariavel {
    TipoVariavel tipo{};
    std::string nome;
    Expressao valorInicial; // válido só se !ehChamadaSistema e !ehArray
    bool ehChamadaSistema = false; // valor inicial vem do retorno da syscall(x0)
    ChamadaSistemaCrua chamadaSistemaInicial;
    bool ehArray = false;
    int tamArray = 0;
    std::vector<int> dimensoes; // "T[N][M]": só o analisador usa(o gerador vê o array achatado, com tamArray = N*M). Vazio = array simples
    std::string nomeEspaco; // nome do #espaco quando tipo == ESPACO ou ESPACO_PONTEIRO
    std::vector<Expressao> listaInicial; // "Nome var = { e1, e2 };"
    bool ehFinal = false; // valor constante em tempo de compilação: a variável não ocupa slot
    bool temLista = false;
    int alinhamento = 0; // "@alinhado(n)" antes de "estatico": alinhamento do array global em bytes(potência de 2). 0 = o da largura do elemento
};

// nome = expr;
struct Reatribuicao {
    std::string nome;
    Expressao valor;
};

struct ComandoApagar {
    Expressao alvo;
};

struct Comando;

// "se(condicao) { entao } senao { senaoCorpo }". "senao se" é um senaoCorpo com um único Comando SE.
struct ComandoSe {
    Condicao condicao;
    std::vector<Comando> entao;
    std::vector<Comando> senaoCorpo;
    bool temSenao = false;
};

struct ComandoEnquanto {
    Condicao condicao;
    std::vector<Comando> corpo;
};

// "por(inicio; condicao; passo) { corpo }". O GeradorIR desdobra em: inicio; enquanto(condicao) { corpo; passo; }
struct ComandoPor {
    std::vector<Comando> inicio;
    Condicao condicao;
    std::vector<Comando> passo;
    std::vector<Comando> corpo;
};

struct ComandoRetorne {
    bool temValor = false;
    Expressao valor;
};

// "#instrucao<NOME>;": instrução crua da arquitetura
struct ComandoInstrucao {
    std::string texto;
};

// "tentar { corpo } pegar(Nome* var) { pegar }"
struct ComandoTentar {
    std::vector<Comando> corpo;
    std::vector<Comando> pegar;
    std::string nomeEspaco;
    std::string nomeVar;
};

// "lancar expr;": expr é um objeto(Nome*)
struct ComandoLancar {
    Expressao valor;
};

struct CasoEscolher {
    std::vector<Expressao> valores;
    std::vector<Comando> corpo;
};

// "escolher(valor) { caso a, b: ... senao: ... }": sem queda implícita entre casos
struct ComandoEscolher {
    Expressao valor;
    std::vector<CasoEscolher> casos;
    std::vector<Comando> padrao;
    bool temPadrao = false;
};

struct Comando {
    enum class Tipo {
        DECLARACAO_VARIAVEL, REATRIBUICAO,
        CHAMADA_FUNCAO, CHAMADA_SISTEMA_CRUA,
        SE, ENQUANTO, POR, APAGAR,
        RETORNE, EXPRESSAO, INSTRUCAO_CRUA, PARE, CONTINUE, TENTAR, LANCAR, ESCOLHER
    } tipo{};
    DeclaracaoVariavel declaracaoVariavel;
    Reatribuicao reatribuicao;
    ChamadaFuncao chamadaFuncao;
    ChamadaSistemaCrua chamadaSistemaCrua;
    ComandoSe comandoSe;
    ComandoEnquanto comandoEnquanto;
    ComandoPor comandoPor;
    ComandoRetorne comandoRetorne;
    ComandoApagar comandoApagar;
    Expressao expressao;
    ComandoInstrucao instrucaoCrua;
    ComandoTentar comandoTentar;
    ComandoLancar comandoLancar;
    ComandoEscolher comandoEscolher;
    // posição no fonte, pro gerador apontar o erro. "coluna" em bytes, base 1. arquivo -1 = sem posição(comando montado pelo compilador)
    int arquivo = -1;
    int linha = 0;
    int coluna = 0;
    int tam = 0;
};

// parâmetro formal: int nome, car* nome ou "longo... nome"
struct Parametro {
    TipoVariavel tipo{};
    std::string nome;
    bool ehVariadico = false; // o tipo guardado já é longo*, e a chamada empacota os argumentos extras num array de longo
    std::string nomeEspaco; // nome do #espaco quando tipo == ESPACO_PONTEIRO
    bool temPadrao = false; // "int x = 5": o chamador completa o argumento que faltar com valorPadrao
    Expressao valorPadrao; // válido só se temPadrao. É avaliado no escopo de quem chama
};

struct DeclaracaoFuncao {
    std::string nome;
    std::vector<Parametro> parametros;
    std::vector<Comando> corpo;
    TipoRetorno tipoRetorno;
    bool ehVariadica = false; // o último parâmetro é "longo... nome"
    bool ehExterna = false;
    bool ehExportada = false;
    bool ehNua = false; // "@nua": sem prólogo, epílogo nem ret. Só registradores, sem parâmetros nem retorno
    bool ehExcecao = false; // "@excecao": salva x0..x30/ELR/SPSR na entrada e restaura com eret. Sem parâmetros nem retorno
    bool ehFinal = false; // "final": se todos os argumentos são constantes, o corpo roda na compilação
    // posição do nome da função no fonte, pros erros da função inteira. arquivo -1 = sem posição
    int arquivo = -1;
    int linha = 0;
    int coluna = 0;
    int tam = 0;
};

// campo de um #espaco: "int x;" ou "car* ptr;". A posição em bytes é calculada pelo GeradorIR.
struct CampoEspaco {
    TipoVariavel tipo{};
    std::string nome;
    std::string nomeEspaco; // nome do #espaco quando tipo == ESPACO_PONTEIRO
    bool ehRepresentante = false; // "representante": é o campo que "xs[i]" indexa
    bool temPadrao = false; // "int x = 5;": o GeradorIR grava valorPadrao no objeto novo, antes do construtor
    Expressao valorPadrao; // válido só se temPadrao
};

// campo "estatico" de uma #classe: variável global "Classe.campo". Não entra no layout do objeto.
struct CampoEstatico {
    TipoVariavel tipo{};
    std::string nome;
    long valorInicial = 0; // se tipo é flu/dobro(só com final), guarda o padrão de bits
    bool ehFinal = false; // "estatico final": vira constante inline
};

// método não estático de uma #classe. A função em si vai pra Programa.funcoes como "Classe_nome".
struct MetodoDeclarado {
    std::string nome;
    bool ehSobrepor = false; // "@sobrepor"
    bool ehConsulta = false; // "@consulta" numa #interface: "obj.metodo(Tipo)" passa o iid de Tipo e devolve o ponteiro(0 se falhou)
    bool ehLista = false; // "@lista": recebe cada item de "Nome x = { a, b };"
    bool ehUnico = false; // "@unico": nenhuma subclasse pode sobrepor
    // posição do nome do método no fonte(no destrutor, "~Nome"), pros erros de validarHeranca. arquivo -1 = sem posição
    int arquivo = -1;
    int linha = 0;
    int coluna = 0;
    int tam = 0;
};

// "#espaco Nome { int x; car* ptr; }": tipo composto. Uma #classe vira um destes.
// "#classe Nome herda Base": "base" guarda o nome de Base e os campos de Base vêm primeiro no layout.
struct DeclaracaoEspaco {
    std::string nome;
    std::vector<CampoEspaco> campos; // só os próprios
    std::string base; // vazio se não herda
    std::vector<CampoEstatico> estaticos;
    std::vector<MetodoDeclarado> metodos; // só os não estáticos
    bool temIid = false; // "#interface" com "iid n1, n2;"
    long iid0 = 0;
    long iid1 = 0;
    bool ehInterface = false; // só métodos sem corpo, chamados pela tabela de funções do objeto(obj[0])
    bool ehExportada = false; // "@exportar #classe": método sem "@unico" sempre vai pela tabela
};

struct Inclusao {
    std::string caminho;
    int linha = 0; // posição do texto do caminho no #incluir
    int coluna = 0;
    int tam = 0;
    int arquivo = -1;
};

struct Programa {
    std::vector<Inclusao> inclusoes;
    std::vector<DeclaracaoEspaco> espacos;
    std::vector<DeclaracaoFuncao> funcoes;
    std::vector<Inclusao> ligacoes;
    std::vector<DeclaracaoVariavel> variaveisGlobais;
    std::string alvo;
};