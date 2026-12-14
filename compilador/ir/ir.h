// compilador/ir/ir.h
#pragma once
#include <string.h>
#include <string>
#include <vector>
#include "../entrada/config.h"
#include "../entrada/operadores.h"
#include "../entrada/ast.h"

// IDs abstratos de chamada de sistema. Cada arquitetura traduz esses IDs para o número real da plataforma.
enum class ChamadaSistemaId {
    ESCREVER = 1,
    SAIR = 2,
    ALOCAR = 3, LIBERAR = 4,
    ALEATORIO = 5,
    ABRIR = 6, FECHAR = 7, LER = 8, POSICIONAR = 9,
    CLONE = 10, FUTEX = 11,
    SAIR_GRUPO = 12,
    RELOGIO = 13, DORMIR = 14,
    PID = 15, TID = 16, CEDER = 17,
    EXECUTAR = 18, ESPERAR = 19,
    CANO = 20, DUPLICAR = 21,
    REMOVER = 22, LER_LINK = 23, PASTA_ATUAL = 24, CRIAR_PASTA = 25, CONTROLAR = 26
};

// argumento de uma instrução IR: texto literal(símbolo), valor imediato ou slot(registrador).
struct ArgumentoIR {
    enum class Tipo { SIMBOLO_TEXTO, IMEDIATO, REGISTRADOR } tipo{};
    std::string simbolo; // SIMBOLO_TEXTO
    long imediato = 0; // IMEDIATO
    int registrador = -1; // REGISTRADOR: índice do slot(0..5 são os parâmetros)
    int larguraBytes = 8; // largura do VALOR em si: 1 car, 4 int, 8 longo/ponteiro. Decide registrador(w/x) e instrução de memória
    bool sinalizado = true; // só importa pra larguraBytes 1 e 2: ldrsb/ldrsh(true) ou ldrb/ldrh(false). car e bool são sem sinal
    bool elementoSinalizado = false; // só quando é PONTEIRO: sinal do elemento apontado
    int larguraElemento = 1; // só quando é PONTEIRO sendo indexado: bytes de CADA elemento. endereço = ponteiro + indice*larguraElemento
    int idEspaco = -1; // índice na TabelaEspacos se é um espaço(struct) ou ponteiro pra um; -1 se não
    bool espacoPorValor = false; // variável declarada "Nome var = {...}"(o corpo mora no frame): proíbe "a = b"
    bool ehPonteiro = false; // o slot guarda um endereço: "@nome" devolve o conteúdo do slot em vez do endereço do slot
    TipoVariavel tipoPonteiro{}; // só quando é PONTEIRO e o tipo declarado é conhecido(int*, int**, car***...): é por ele que "pp[i]" sabe que o que leu é outro ponteiro. INT = sem informação
    bool ehFlutuante = false; // flu(4 bytes) ou dobro(8 bytes): o valor guarda o padrão de bits
    bool elementoFlutuante = false; // só quando é PONTEIRO: o elemento apontado é flu/dobro
    bool ehTemporario = false; // resultado de um operador de espaço(Nome* de heap sem dono): quem recebe move o conteúdo e devolve a casca
    bool ehFuncao = false; // SIMBOLO_TEXTO é o símbolo de uma função("@funcao"): o endereço vem pela GOT
};

// chamada de sistema crua: argumentos[0] = ID abstrato(ChamadaSistemaId), os demais vão em x0, x1, x2...
struct InstrucaoChamadaSistemaCrua {
    std::vector<ArgumentoIR> argumentos;
    bool capturaResultado = false; // "nome = #chamada_sistema ...": grava x0 num slot
    int slotDestino = -1;
};

// chamada a função de usuário(bl nome): argumentos posicionais vão em x0, x1, x2...
struct InstrucaoChamadaFuncaoUsuario {
    std::string nome;
    std::vector<ArgumentoIR> argumentos;
    bool capturaResultado = false;
    int slotDestino = -1;
    int resultadoLargura = 8;
    bool resultadoFlutuante = false; // valor em s0/d0 em vez de x0
    bool indireta = false; // chamada por endereço: "nome" fica vazio e a arquitetura emite "blr" no endereço de enderecoAlvo
    ArgumentoIR enderecoAlvo; // só se indireta: REGISTRADOR, slot da variável que guarda o endereço
};

// "retorne expr;" ou "retorne;": materializa o valor em x0 e desvia pro epílogo
struct InstrucaoRetorne {
    bool temValor = false;
    ArgumentoIR valor;
};

// esquerda OP direita -> slotDestino
struct InstrucaoOperacaoAritmetica {
    int slotDestino = -1;
    ArgumentoIR esquerda;
    OperadorAritmetico operador{};
    ArgumentoIR direita;
};

struct ComandoIR;

struct InstrucaoEnderecoFrame {
    int slotDestino = -1;
    int posArray = 0; // pos dentro da área de arrays do frame
};

// slotDestino = endereço(na pilha) do slot slotOrigem. O alocador deixa slotOrigem sempre na pilha.
struct InstrucaoEnderecoSlot {
    int slotDestino = -1;
    int slotOrigem = -1;
};

// slotDestino = (tipo destino)origem: scvtf, fcvtzs ou fcvt
struct InstrucaoConversaoNumerica {
    int slotDestino = -1;
    ArgumentoIR origem;
    int larguraDestino = 8;
    bool destinoFlutuante = false;
};

struct InstrucaoSe {
    ArgumentoIR esquerda;
    OperadorComparacao operador{};
    ArgumentoIR direita;
    std::vector<ComandoIR> entao;
    std::vector<ComandoIR> senaoCorpo;
    bool temSenao = false;
};

// enquanto esquerda OP direita, repete corpo
struct InstrucaoEnquanto {
    std::vector<ComandoIR> comandosCondicao; // materializam esquerda/direita, reemitidos no TOPO do laço a cada iteração
    ArgumentoIR esquerda;
    OperadorComparacao operador{};
    ArgumentoIR direita;
    std::vector<ComandoIR> corpo;
    std::vector<ComandoIR> passo; // passo do "por", emitido depois do rótulo do "continue"(vazio no "enquanto")
};

// escreve "valor" no slot de uma variável já declarada
struct InstrucaoReatribuicao {
    int slotDestino = -1;
    ArgumentoIR valor; // largura e sinal de ORIGEM
    int larguraDestino = 8; // largura da gravação no slot
};

// slotDestino = ponteiro[indice]. O índice conta em ELEMENTOS
struct InstrucaoLeituraIndexada {
    int slotDestino = -1;
    ArgumentoIR ponteiro;
    ArgumentoIR indice;
};

// ponteiro[indice] = valor
struct InstrucaoEscritaIndexada {
    ArgumentoIR ponteiro;
    ArgumentoIR indice;
    ArgumentoIR valor;
};

// Cada nome aparece uma vez: gera o enum e a busca por nome("#ler_reg<NOME>"). Cada arquitetura traduz pro registrador real.
#define REGISTRADORES_SISTEMA(X) \
    X(TLS) X(SP) X(SP_EL0) X(DAIF) X(EL_ATUAL) X(MPIDR_EL1) \
    X(VBAR_EL1) X(SCTLR_EL1) X(TCR_EL1) X(TTBR0_EL1) X(TTBR1_EL1) X(MAIR_EL1) \
    X(ESR_EL1) X(FAR_EL1) X(ELR_EL1) X(SPSR_EL1) \
    X(CNTFRQ_EL0) X(CNTVCT_EL0) X(CNTP_CTL_EL0) X(CNTP_TVAL_EL0) X(CNTP_CVAL_EL0) \
    X(SP_EL1) X(HCR_EL2) X(SPSR_EL2) X(ELR_EL2) \
    X(CNTV_CTL_EL0) X(CNTV_TVAL_EL0) X(CNTV_CVAL_EL0) X(CNTHCTL_EL2) X(CNTVOFF_EL2) \
    X(QUADRO_EXCECAO)

// instruções cruas da arquitetura("#instrucao<NOME>"). A arquitetura dá erro se não tiver equivalente.
#define INSTRUCOES_CRUAS(X) \
    X(SAIR_EXCECAO) X(ESPERAR_INT) X(ESPERAR_EVENTO) X(SINALIZAR_EVENTO) X(NADA) \
    X(BARREIRA_INST) X(BARREIRA_DADOS) X(BARREIRA_MEM) \
    X(LIMPAR_TLB) X(LIMPAR_ICACHE) \
    X(SIS_CHAMADA) X(HIP_CHAMADA) X(SEG_CHAMADA)

#define NOME_NO_ENUM(n) n,
#define BUSCAR_NOME(n) if(strcmp(nome, #n) == 0) { *saida = Enum::n; return true; }

enum class RegistradorSistemaId { REGISTRADORES_SISTEMA(NOME_NO_ENUM) };
enum class InstrucaoId { INSTRUCOES_CRUAS(NOME_NO_ENUM) };

// nome no fonte -> id. Devolve false se o nome não existe.
inline bool obterRegistradorSistemaId(const char* nome, RegistradorSistemaId* saida) {
    using Enum = RegistradorSistemaId;
    REGISTRADORES_SISTEMA(BUSCAR_NOME)
    return false;
}

inline bool obterInstrucaoId(const char* nome, InstrucaoId* saida) {
    using Enum = InstrucaoId;
    INSTRUCOES_CRUAS(BUSCAR_NOME)
    return false;
}

#undef NOME_NO_ENUM
#undef BUSCAR_NOME

// lê o registrador de sistema pro slotDestino, ou escreve "valor" nele(escrever == true)
struct InstrucaoRegistradorSistema {
    RegistradorSistemaId registrador{};
    bool escrever = false;
    int slotDestino = -1; // só na leitura
    ArgumentoIR valor; // só na escrita
};

struct InstrucaoCrua {
    InstrucaoId id{};
};

// bytes do contexto de um "tentar" no frame: anterior, sp, x29, endereço do "pegar", x19..x27
#define TAM_CONTEXTO_TENTAR 112

// marcadores planos do "tentar": ENTRAR, corpo, SAIR, PEGAR(rótulo + grava a exceção em slotDestino), corpo do pegar, FIM.
// DESEMPILHAR tira o contexto da pilha sem saltar("retorne" e "pare" dentro do corpo).
struct InstrucaoTentar {
    int id = 0;
    int posContexto = 0;
    int slotDestino = -1;
};

struct InstrucaoLancar {
    ArgumentoIR valor;
};

struct ComandoIR {
    enum class Tipo {
        CHAMADA_SISTEMA_CRUA, CHAMADA_FUNCAO_USUARIO,
        SE, ENQUANTO, REATRIBUICAO, OPERACAO_ARITMETICA,
        RETORNE, LEITURA_INDEXADA, ESCRITA_INDEXADA,
        ENDERECO_FRAME, ENDERECO_SLOT, CONVERSAO_NUMERICA,
        REGISTRADOR_SISTEMA, INSTRUCAO_CRUA, PARE, CONTINUE,
        TENTAR_ENTRAR, TENTAR_SAIR, TENTAR_PEGAR, TENTAR_FIM, TENTAR_DESEMPILHAR, LANCAR
    } tipo{};
    InstrucaoChamadaSistemaCrua chamadaSistemaCrua;
    InstrucaoChamadaFuncaoUsuario chamadaFuncaoUsuario;
    InstrucaoSe instrucaoSe;
    InstrucaoEnquanto instrucaoEnquanto;
    InstrucaoReatribuicao instrucaoReatribuicao;
    InstrucaoOperacaoAritmetica instrucaoOperacaoAritmetica;
    InstrucaoRetorne instrucaoRetorne;
    InstrucaoLeituraIndexada instrucaoLeituraIndexada;
    InstrucaoEscritaIndexada instrucaoEscritaIndexada;
    InstrucaoEnderecoFrame instrucaoEnderecoFrame;
    InstrucaoEnderecoSlot instrucaoEnderecoSlot;
    InstrucaoConversaoNumerica instrucaoConversaoNumerica;
    InstrucaoRegistradorSistema instrucaoRegistradorSistema;
    InstrucaoCrua instrucaoCrua;
    InstrucaoTentar instrucaoTentar;
    InstrucaoLancar instrucaoLancar;
};

// ===== percorrer a IR =====
// chama fn(bloco) pra cada bloco aninhado, na ordem de emissão(SE: então, senão; ENQUANTO: comandosCondicao, corpo, passo).
// serve a ComandoIR const e não const: fn recebe os blocos com a mesma constância de "c".
template<typename C, typename F>
inline void paraCadaFilho(C& c, F&& fn) {
    if(c.tipo == ComandoIR::Tipo::SE) {
        fn(c.instrucaoSe.entao);
        if(c.instrucaoSe.temSenao) fn(c.instrucaoSe.senaoCorpo);
    } else if(c.tipo == ComandoIR::Tipo::ENQUANTO) {
        fn(c.instrucaoEnquanto.comandosCondicao);
        fn(c.instrucaoEnquanto.corpo);
        fn(c.instrucaoEnquanto.passo);
    }
}

// chama fn(arg) pra cada ArgumentoIR LIDO pelo próprio comando(não desce nos blocos aninhados). O slot gravado não entra: ver slotDefinidoPor.
template<typename F>
inline void paraCadaOperando(const ComandoIR& c, F&& fn) {
    using T = ComandoIR::Tipo;
    switch(c.tipo) {
        case T::REATRIBUICAO:
            fn(c.instrucaoReatribuicao.valor);
            break;
        case T::OPERACAO_ARITMETICA:
            fn(c.instrucaoOperacaoAritmetica.esquerda);
            fn(c.instrucaoOperacaoAritmetica.direita);
            break;
        case T::CHAMADA_SISTEMA_CRUA:
            for(const ArgumentoIR& a : c.chamadaSistemaCrua.argumentos) fn(a);
            break;
        case T::CHAMADA_FUNCAO_USUARIO:
            for(const ArgumentoIR& a : c.chamadaFuncaoUsuario.argumentos) fn(a);
            if(c.chamadaFuncaoUsuario.indireta) fn(c.chamadaFuncaoUsuario.enderecoAlvo);
            break;
        case T::RETORNE:
            if(c.instrucaoRetorne.temValor) fn(c.instrucaoRetorne.valor);
            break;
        case T::LEITURA_INDEXADA:
            fn(c.instrucaoLeituraIndexada.ponteiro);
            fn(c.instrucaoLeituraIndexada.indice);
            break;
        case T::ESCRITA_INDEXADA:
            fn(c.instrucaoEscritaIndexada.ponteiro);
            fn(c.instrucaoEscritaIndexada.indice);
            fn(c.instrucaoEscritaIndexada.valor);
            break;
        case T::SE:
            fn(c.instrucaoSe.esquerda);
            fn(c.instrucaoSe.direita);
            break;
        case T::ENQUANTO:
            fn(c.instrucaoEnquanto.esquerda);
            fn(c.instrucaoEnquanto.direita);
            break;
        case T::CONVERSAO_NUMERICA:
            fn(c.instrucaoConversaoNumerica.origem);
            break;
        case T::REGISTRADOR_SISTEMA:
            if(c.instrucaoRegistradorSistema.escrever) fn(c.instrucaoRegistradorSistema.valor);
            break;
        case T::LANCAR:
            fn(c.instrucaoLancar.valor);
            break;
        default:
            break;
    }
}

// slot que o comando grava, ou -1 se não grava nenhum(ou se só grava quando capturaResultado é false)
inline int slotDefinidoPor(const ComandoIR& c) {
    using T = ComandoIR::Tipo;
    switch(c.tipo) {
        case T::REATRIBUICAO: return c.instrucaoReatribuicao.slotDestino;
        case T::OPERACAO_ARITMETICA: return c.instrucaoOperacaoAritmetica.slotDestino;
        case T::CHAMADA_SISTEMA_CRUA: return c.chamadaSistemaCrua.capturaResultado ? c.chamadaSistemaCrua.slotDestino : -1;
        case T::CHAMADA_FUNCAO_USUARIO: return c.chamadaFuncaoUsuario.capturaResultado ? c.chamadaFuncaoUsuario.slotDestino : -1;
        case T::LEITURA_INDEXADA: return c.instrucaoLeituraIndexada.slotDestino;
        case T::ENDERECO_FRAME: return c.instrucaoEnderecoFrame.slotDestino;
        case T::ENDERECO_SLOT: return c.instrucaoEnderecoSlot.slotDestino;
        case T::CONVERSAO_NUMERICA: return c.instrucaoConversaoNumerica.slotDestino;
        case T::REGISTRADOR_SISTEMA: return c.instrucaoRegistradorSistema.escrever ? -1 : c.instrucaoRegistradorSistema.slotDestino;
        case T::TENTAR_PEGAR: return c.instrucaoTentar.slotDestino;
        default: return -1;
    }
}

// registradores físicos do alocador de "último uso": x19..x27(callee-saved, sobrevivem a "bl").
// Ficam de fora: x0-x5(args), x8(syscall), x9/x10(rascunho), x28(rascunho extra do MODULO), x29/x30(frame).
// O arm64 salva/restaura os usados no prólogo/epílogo.
#define TOTAL_REGISTRADORES_FISICOS 9
#define DONO_SLOT_NENHUM (-1)

struct FuncaoIR {
    std::string nome;
    std::vector<ComandoIR> instrucoes;
    int totalParametros = 0; // quantos x0..x5 a função recebe
    int totalSlots = 0; // parâmetros + variáveis do corpo; dimensiona o frame
    bool ehInicio = false; // nunca emite "ret"
    bool temRetornoTipado = false; // declarada com tipo de retorno(exige "retorne" em vez do "sair implícito")
    std::vector<int> parametrosLargura; // largura do tipo de cada parâmetro(1, 4, 8), usada pelo prólogo
    std::vector<bool> parametrosFlutuante; // paralelo: o parâmetro é flu/dobro(chega em s0..s7/d0..d7)
    bool retornoFlutuante = false; // valor em s0/d0
    int retornoLargura = 8; // 4 pra flu, 8 pra dobro
    // slot -> índice do registrador físico(0..TOTAL_REGISTRADORES_FISICOS-1 = x19..x27), preenchido por alocarRegistradores().
    // DONO_SLOT_NENHUM = o slot fica na pilha. Tamanho = totalSlots.
    std::vector<int> registradorDoSlot;
    bool usaTentar = false; // nenhum slot ganha registrador físico(o salto do 'lancar' desfaria o valor)
    bool usaExcecao = false; // usa 'tentar' ou 'lancar': o programa precisa das globais _excecao_topo e _excecao_atual
    int bytesArrays = 0;
    bool ehExportada = false;
    bool ehNua = false; // sem prólogo, epílogo nem ret
    bool ehExcecao = false; // salva x0..x30/ELR_EL1/SPSR_EL1 antes do prólogo e termina em eret
    bool ehIniciador = false; // _iniciar_globais de uma biblioteca: vai pra .init_array
};

// texto literal que vai pra .rodata
struct DadoEstaticoIR {
    std::string simbolo;
    std::string valor; // conteúdo cru; o tamanho é valor.size()
};

// variável global(campo "estatico" de uma #classe) ou array global
struct VariavelGlobalIR {
    std::string simbolo;
    int largura = 8; // de cada elemento, se ehArray
    long valorInicial = 0;
    bool ehArray = false; // ocupa quantidade * largura bytes. Sem valores vai pra .bss; com valores vai pra .data
    int quantidade = 1; // total de elementos, só se ehArray
    std::vector<long> valores; // os primeiros elementos; o resto do array é zero
    int alinhamento = 0; // "@alinhado(n)": alinhamento do array em bytes. 0 = o da largura do elemento
    // tabela de métodos de uma classe polimórfica: ".quad <função>" por entrada. Quem manda é simbolosValores
    // (num array comum, só as entradas "@funcao" têm nome; as outras ficam vazias e valem "valores"). Entrada vazia vira ".quad 0"
    bool ehTabela = false;
    std::vector<std::string> simbolosValores;
};

struct ProgramaIR {
    std::vector<DadoEstaticoIR> dados;
    std::vector<VariavelGlobalIR> globais;
    std::vector<FuncaoIR> funcoes;
    bool ehBibli = false;
};