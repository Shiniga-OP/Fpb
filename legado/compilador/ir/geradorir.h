// compilador/ir/geradorir.h
#pragma once
#include <string>
#include <vector>
#include <stdexcept>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <initializer_list>
#include "../entrada/config.h"
#include "../entrada/ast.h"
#include "../entrada/diagnostico.h"
#include "../analise/preprocessador.h"
#include "ir.h"
#include "emissao_ir.h"
#include "imediatos.h"
#include "tabelasir.h"
#include "alocadorreg.h"
#include "carregadorbiblis.h"

// função que devolve espaço por valor("Nome f()"): o corpo do resultado é do chamador, e o endereço dele vai como primeiro parâmetro oculto(slot 0).
inline bool retornaEspacoPorValor(const TipoRetorno& tipoRetorno) {
    return !tipoRetorno.ehNulo && tipoRetorno.tipo == TipoVariavel::ESPACO;
}

// quantos '*' além do primeiro o ponteiro de espaço "a" tem(Nome** = 1). 0 se "a" não é ponteiro de espaço ou é só Nome*.
// Nome* indexado anda de corpo em corpo; Nome** indexado lê um endereço de 8 bytes, e o que sai é Nome* do mesmo espaço.
inline int nivelEspaco(const ArgumentoIR& a) {
    if(a.idEspaco < 0) return 0;
    int niveis = niveisPonteiroEspaco(a.tipoPonteiro);
    return niveis > 0 ? niveis : 0;
}

struct ContextoFuncao {
    const DeclaracaoFuncao& funcao;
    std::vector<DadoEstaticoIR>& dados;
    TabelaVariaveisLocais variaveisLocais;

    std::vector<int> liberarSlot;
    std::vector<int> liberarId;
    std::vector<int> tempSlot;
    std::vector<int> tempId;
    std::vector<bool> tempHeap;
    std::vector<int> posTentar;
    std::vector<int> marcasLacoTentar;
    std::vector<int> marcasLaco;

    void marcarLaco(int marcaLib) {
        while(marcasLacoTentar.size() <= marcasLaco.size()) marcasLacoTentar.push_back(0);
        marcasLacoTentar[marcasLaco.size()] = posTentar.size();
        marcasLaco.push_back(marcaLib);
    }

    // os vetores liberarSlot/liberarId e tempSlot/tempId/tempHeap andam juntos: truncar sempre os dois grupos de uma vez.
    void truncarLiberar(int marca) {
        liberarSlot.resize(marca);
        liberarId.resize(marca);
    }

    void truncarTemp(int marca) {
        tempSlot.resize(marca);
        tempId.resize(marca);
        tempHeap.resize(marca);
    }

    ContextoFuncao(const DeclaracaoFuncao& funcao, std::vector<DadoEstaticoIR>& dados) : funcao(funcao), dados(dados) {}

    // mantido por compatibilidade com quem chama; esvazia os vetores.
    void liberar() {
        liberarSlot.clear();
        liberarId.clear();
        tempSlot.clear();
        tempId.clear();
        tempHeap.clear();
        marcasLaco.clear();
        posTentar.clear();
        marcasLacoTentar.clear();
    }
};

enum class FluxoFinal { NORMAL, PARAR, CONTINUAR, RETORNAR };

class GeradorIR {
public:
    TabelaFuncoesUsuario funcoesUsuario;
    TabelaCorposFuncoesUsuario corposFuncoesUsuario;
    TabelaEspacos espacos;
    CarregadorBiblis carregador;
    int contadorSimbolos = 0;
    int bytesArraysAtual = 0;
    std::vector<std::string> ligacoes;
    std::vector<VariavelGlobalIR> globais;
    std::vector<const DeclaracaoVariavel*> globaisDeclarados;
    CampoEstatico campoGlobalAtual;
    int passosFinal = 0;
    int profundidadeFinal = 0;
    bool usaTentarAtual = false;
    bool usaExcecaoAtual = false;
    bool vinculandoFinais = false;
    int profundidadeLayout = 0;
    bool iniciarInternosZerados = false;
    ContextoFuncao* contextoAtual = nullptr;
    // caches da hierarquia(gerador_heranca.h): valem enquanto o total de espaços e o de corpos de função não mudam(ver conferirCachesHeranca)
    size_t cacheTotalEspacos = (size_t)-1;
    size_t cacheTotalFuncoes = (size_t)-1;
    std::vector<int> cacheRaiz; // raiz da hierarquia de cada espaço
    std::vector<char> cacheExportadaAbaixo; // o espaço ou alguma subclasse dele tem função "@exportar"
    std::vector<signed char> cacheTemTabela; // por raiz: -1 ainda não calculado
    std::vector<std::vector<std::string>> cacheMetodosTabela; // por raiz
    std::vector<char> cacheMetodosTabelaPronto;

    explicit GeradorIR(Preprocessador* pre = nullptr) {
        carregador.preprocessador = pre;
    }

    ~GeradorIR() = default; // tabelas e vetores são RAII

    // === gerador_nomes.h ===
    const std::string& nomeDoEspaco(int idEspaco);
    std::string nomeCriar(int idEspaco);
    std::string nomeLiberar(int idEspaco);

    // === gerador_tipos.h ===
    int larguraDoTipo(TipoVariavel tipo);
    bool tipoEhFlutuante(TipoVariavel tipo);
    int larguraElementoApontado(TipoVariavel tipoPonteiro);
    bool tipoEhSinalizado(TipoVariavel tipo);
    bool elementoEhSinalizado(TipoVariavel tipoPonteiro);
    ArgumentoIR imediatoInt(long valor);
    ArgumentoIR referenciaSlotInt(int slot);
    std::string gerarNomeSimbolo(const std::string& textoOriginal);
    bool elementoEhFlutuante(TipoVariavel tipoPonteiro);
    ArgumentoIR constanteDoTipo(long valor, TipoVariavel tipo);
    ArgumentoIR argumentoSlot(int slot, TipoVariavel tipo);
    ArgumentoIR argumentoSlotLargura(int slot, int largura, bool flutuante = false);

    // === gerador_funcoes.h ===
    ProgramaIR gerar(const Programa& programa);
    void registrarFuncoes(const Programa& programa, const std::string& origem = "programa principal");
    void gerarFuncaoAlcancavel(const char* nome, ProgramaIR& ir, std::vector<std::string>& jaGeradas);
    FuncaoIR gerarFuncao(const DeclaracaoFuncao& funcao, std::vector<DadoEstaticoIR>& dados);
    bool comandoCrahamadaTerminaProcesso(const ComandoIR& comandoIR);
    ComandoIR gerarSairImplicito();
    void registrarLigacoes(const Programa& programa);
    void emitirConstrutorBase(const DeclaracaoFuncao& funcao, std::vector<ComandoIR>& saida);

    // === gerador_expressoes.h ===
    ArgumentoIR resolverExpressao(const Expressao& expressao, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR resolverExpressaoDeEspaco(const Expressao& expressao, int idEspacoEsperado, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR resolverBytes(const Expressao& expressao, TabelaVariaveisLocais& variaveisLocais);
    ArgumentoIR resolverConversao(const Expressao& expressao, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    std::vector<ArgumentoIR> resolverArgumentosSistema(const ChamadaSistemaCrua& chamada, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR resolverChamadaSistemaComoValor(const Expressao& expressao, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR resolverRegistradorSistema(const Expressao& expressao, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR converterParaTipo(ArgumentoIR valor, bool destinoFlutuante, int larguraDestino, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void promoverFlutuantes(ArgumentoIR& esq, ArgumentoIR& dir, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR resolverOperadorEspaco(OperadorAritmetico op, ArgumentoIR esquerda, ArgumentoIR direita, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR resolverTernaria(const Expressao& expressao, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR resolverAtribuicao(const Expressao& expressao, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR congelarValor(ArgumentoIR valor, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR somarComPasso(OperadorAritmetico op, const ArgumentoIR& esquerda, ArgumentoIR direita, long tamanho, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);

    // === gerador_condicoes.h ===
    void atribuirMarcacao(int slot, long valor, std::vector<ComandoIR>& saida);
    void marcarSeVerdadeira(const Condicao& cond, int slot, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void resolverCondicao(const Condicao& cond, std::vector<ComandoIR>& saida, ContextoFuncao& ctx, ArgumentoIR& esquerda, OperadorComparacao& operador, ArgumentoIR& direita);
    ArgumentoIR lerConteudo(const ArgumentoIR& ponteiro, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void resolverOperandosComparacao(const Condicao& cond, ArgumentoIR& esquerda, ArgumentoIR& direita, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);

    // === gerador_declaracoes.h ===
    void gerarDeclaracaoVariavel(const DeclaracaoVariavel& decl, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void gerarDeclaracaoArray(const DeclaracaoVariavel& decl, int slot, ArgumentoIR referenciaSlot, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void gerarDeclaracaoArrayEspaco(const DeclaracaoVariavel& decl, int slot, ArgumentoIR referenciaSlot, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void gerarDeclaracaoEspaco(const DeclaracaoVariavel& decl, int slot, ArgumentoIR referenciaSlot, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void gerarDeclaracaoPonteiroEspaco(const DeclaracaoVariavel& decl, int slot, ArgumentoIR referenciaSlot, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void gerarDeclaracaoEscalar(const DeclaracaoVariavel& decl, int slot, ArgumentoIR referenciaSlot, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void gravarListaNosCampos(const DeclaracaoVariavel& decl, int idEspaco, const ArgumentoIR& objeto, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void recuperarDeclaracao(const Comando& comando, int marcaSaida, int marcaTemp, int slotAntes, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void conferirChamadasDeclaradas(int marcaSaida, std::vector<ComandoIR>& saida);
    void emitirConstrutor(const DeclaracaoVariavel& decl, int idEspaco, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void iniciarCamposInternos(const ArgumentoIR& objeto, int idEspaco, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    bool buscarMetodoLista(int idEspaco, std::string& nomeMetodo);
    bool aceitaListaDeElementos(int idEspaco);
    void emitirListaElementos(const char* nome, const std::vector<Expressao>& itens, int idEspaco, const ArgumentoIR& destino, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    long valorInicialGlobal(const DeclaracaoVariavel& g);
    long valorConstanteGlobal(const Expressao& expressao, TipoVariavel tipo);
    void registrarArrayGlobal(const DeclaracaoVariavel& g, const std::string& simbolo);
    void registrarArrayEspacoGlobal(const DeclaracaoVariavel& g, const std::string& simbolo, ContextoFuncao& ctx); // definida em gerador_globais_espaco.h
    void iniciarArrayEspacoGlobal(const DeclaracaoVariavel& g, const std::string& simbolo, std::vector<ComandoIR>& saida, ContextoFuncao& ctx); // definida em gerador_globais_espaco.h

    // === gerador_comandos.h ===
    ArgumentoIR gravarEmVariavel(const char* nome, ArgumentoIR valor, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR gravarEmIndexacao(const ArgumentoIR& ponteiro, const ArgumentoIR& indice, ArgumentoIR valor, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void gerarRetorne(const ComandoRetorne& comandoRetorne, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void gerarReatribuicao(const Reatribuicao& reat, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void gerarChamadaSistemaCrua(const ChamadaSistemaCrua& chamada, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void gerarInstrucaoCrua(const Comando& comando, std::vector<ComandoIR>& saida);
    void gerarComandoSe(const ComandoSe& comandoSe, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void gerarComandoEnquanto(const ComandoEnquanto& comandoEnquanto, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void gerarComandoPor(const ComandoPor& comandoPor, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void gerarBlocoComEscopo(const std::vector<Comando>& corpo, std::vector<ComandoIR>& saida, ContextoFuncao& ctx, bool ehLaco = false);
    void gerarBlocoComandos(const std::vector<Comando>& corpo, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void gerarApagar(const ComandoApagar& comando, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void gerarSaltoLaco(ComandoIR::Tipo tipo, const char* palavra, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void gerarTentar(const ComandoTentar& comando, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void gerarLancar(const ComandoLancar& comando, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void gerarEscolher(const Comando& comando, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void emitirDesempilharTentar(int indice, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    bool gravarEmGlobalEscalar(const char* nome, ArgumentoIR& valor, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);

    // === gerador_chamadas.h ===
    void gerarChamadaFuncao(const ChamadaFuncao& chamada, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void resolverChamada(const char* nome, const std::vector<Expressao>& argumentos, bool comoValor, ArgumentoIR* resultado, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    bool receptorEhCampoDeEste(const char* nome, std::string& base, ContextoFuncao& ctx);
    bool metodoImplicitoDeEste(const char* nome, ContextoFuncao& ctx);
    std::string ocultarReceptor(const char* nome, const Expressao& receptor, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    bool desdobrarChamadaMetodo(const char* nome, const std::vector<Expressao>& argumentos, std::string& nomeFuncao, std::vector<Expressao>& novos, ContextoFuncao& ctx);
    void resolverArgumentosChamada(const char* nome, const std::vector<Expressao>& argumentos, std::vector<ArgumentoIR>& destino, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    bool prepararChamadaIndireta(const char* nome, const std::vector<Expressao>& argumentos, InstrucaoChamadaFuncaoUsuario& chamada, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR resolverChamadaFuncaoComoValor(const Expressao& expressao, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR lerPosTabela(const ArgumentoIR& base, int pos, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    bool chamarPorInterface(const char* nome, const std::vector<Expressao>& argumentos, bool comoValor, ArgumentoIR* resultado, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    bool chamarPorTabela(const char* nome, const std::vector<Expressao>& argumentos, bool comoValor, ArgumentoIR* resultado, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    bool emitirChamadaTabela(const std::string& base, const std::vector<Expressao>& argumentos, int pos, const std::string& nomeFuncao, bool comoValor, ArgumentoIR* resultado, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR reservarRetornoEspaco(const TipoRetorno& tipoRetorno, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void preencherChamadaTabela(const ArgumentoIR& objeto, int pos, InstrucaoChamadaFuncaoUsuario& chamada, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);

    // === gerador_ponteiros.h ===
    ArgumentoIR resolverPonteiroIndexado(const char* nome, const char* campo, std::vector<ComandoIR>& saida, ContextoFuncao& ctx, int idEspacoEsperado = -1);
    ArgumentoIR resolverPonteiroDaExpressao(const Expressao& e, std::vector<ComandoIR>& saida, ContextoFuncao& ctx, int idEspacoEsperado = -1);
    ArgumentoIR indexarRepresentante(const ArgumentoIR& ponteiro, std::vector<ComandoIR>& saida, ContextoFuncao& ctx, int idEspacoEsperado = -1);
    void marcarComoPonteiroDe(ArgumentoIR& valor, TipoVariavel tipoPonteiro);
    void marcarElementoLido(ArgumentoIR& lido, const ArgumentoIR& ponteiro);
    ArgumentoIR ponteiroDoCampo(const ArgumentoIR& base, const char* campo, ArgumentoIR ponteiro, std::vector<ComandoIR>& saida, ContextoFuncao& ctx, int idEspacoEsperado = -1);
    ArgumentoIR enderecoDeGlobalIndexavel(const std::string& simbolo, const CampoEstatico& estatico, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR resolverIndexacao(const Expressao& expressao, std::vector<ComandoIR>& saida, ContextoFuncao& ctx, int idEspacoEsperado = -1);
    ArgumentoIR resolverEndereco(const Expressao& expressao, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR enderecoDoElementoEspaco(const ArgumentoIR& ponteiro, const ArgumentoIR& indice, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);

    // === gerador_heranca.h ===
    int baseDoEspaco(int idEspaco);
    bool ehSubespaco(int idEspaco, int idBase);
    bool buscarMetodo(int idEspaco, const char* metodo, std::string& nomeFuncao);
    bool metodoEhSobreposto(int idEspaco, const char* metodo);
    bool metodoEhUnico(int idEspaco, const char* metodo);
    bool classeExportada(int idEspaco);
    void conferirCachesHeranca();
    const std::vector<std::string>& metodosDaTabela(int idEspaco);
    bool metodoForcadoPorExportacao(int idEspaco, const char* metodo);
    ArgumentoIR enderecoDaTabela(int idEspaco, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    int raizDaHierarquia(int idEspaco);
    bool temTabela(int idEspaco);
    int tamCabecalho(int idEspaco);
    void listarMetodosDaTabela(int idEspaco, std::vector<std::string>& nomes);
    int posicaoNaTabela(int idEspaco, const char* metodo);
    void validarHeranca();

    // === gerador_campos.h ===
    void registrarEspacos(const Programa& programa, const std::string& origem = "programa principal");
    int obterIdEspaco(const char* nome);
    void posicaoDoCampo(int idEspaco, const char* campo, int* posSaida, TipoVariavel* tipoSaida);
    int tamDoEspaco(int idEspaco);
    int tamDoCampo(const CampoEspaco& campo);
    int alinhamentoDoCampo(const CampoEspaco& campo);
    int alinhamentoDoEspaco(int idEspaco);
    ArgumentoIR enderecoDoCampoEspaco(const ArgumentoIR& base, int posCampo, int idInterno, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR resolverAcessoCampo(const Expressao& expressao, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void emitirEscritaCampo(const ArgumentoIR& base, int posCampo, TipoVariavel tipoCampo, ArgumentoIR valor, std::vector<ComandoIR>& saida);
    int totalCampos(int idEspaco);
    const CampoEspaco& campoDoIndice(int idEspaco, int indice);
    bool existeCampo(int idEspaco, const char* campo);
    const CampoEspaco* campoRepresentante(int idEspaco);
    bool buscarBaseDeCampo(const char* nome, ArgumentoIR& base, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR valorRepresentante(ArgumentoIR valor, TipoVariavel tipoDestino, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR valorRepresentante(ArgumentoIR valor, const ArgumentoIR& destino, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void aplicarPadroes(const ArgumentoIR& objeto, int idEspaco, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR gravarEmCampo(const char* nome, const char* campo, ArgumentoIR valor, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR lerCampoDeBase(const ArgumentoIR& base, const char* campo, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR gravarEmCampoBase(const ArgumentoIR& base, const char* campo, ArgumentoIR valor, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    int idEspacoDoCampo(int idEspaco, const char* campo);

    // === gerador_estaticos.h ===
    const CampoEstatico* buscarEstatico(int idEspaco, const char* campo, std::string& simbolo);
    bool localizarEstatico(const char* nomeBase, const char* campo, ContextoFuncao& ctx, std::string& simbolo, const CampoEstatico** estatico);
    int idClasseDoEstatico(const char* nomeBase, const char* campo, ContextoFuncao& ctx);
    bool localizarGlobalDeClasse(const char* nomeBase, const char* campo, ContextoFuncao& ctx, ArgumentoIR* resultado);
    void registrarGlobalUsada(const std::string& simbolo, int largura, long valorInicial);
    ArgumentoIR enderecoDeGlobal(const std::string& simbolo, const CampoEstatico& estatico, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR resolverAcessoEstatico(const std::string& simbolo, const CampoEstatico& estatico, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    CampoEstatico campoDoPonteiroGlobal();
    ArgumentoIR enderecoDoIid(int idEspaco, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);

    // === gerador_vida.h ===
    ArgumentoIR argumentoEspaco(int slot, int idEspaco);
    void emitirCriar(const ArgumentoIR& destino, ArgumentoIR valor, int idEspaco, std::vector<ComandoIR>& saida);
    void emitirLiberar(const ArgumentoIR& alvo, int idEspaco, std::vector<ComandoIR>& saida);
    void liberarCamposInternos(const ArgumentoIR& alvo, int idEspaco, int idClasse, std::vector<ComandoIR>& saida);
    bool espacoTemDestrutor(int idEspaco);
    void emitirMliberar(const ArgumentoIR& alvo, std::vector<ComandoIR>& saida);
    void copiarObjeto(const ArgumentoIR& origem, const ArgumentoIR& destino, int idEspaco, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void moverOuCopiarEspaco(const ArgumentoIR& origem, const ArgumentoIR& destino, int idEspaco, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void atribuirEspaco(const ArgumentoIR& destino, ArgumentoIR valor, int idEspaco, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void moverEspaco(const ArgumentoIR& temp, const ArgumentoIR& destino, int idEspaco, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void zerarEspaco(const ArgumentoIR& destino, int idEspaco, std::vector<ComandoIR>& saida);
    ArgumentoIR criarTemporarioDeValor(int idEspaco, ArgumentoIR valor, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void registrarLiberacaoAutomatica(int slot, int idEspaco, ContextoFuncao& ctx);
    void emitirLiberacoesDeEscopo(int marca, bool truncar, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void registrarTemporario(int slot, int idEspaco, bool heap, ContextoFuncao& ctx);
    void removerTemporario(int slot, ContextoFuncao& ctx);
    void emitirLiberacaoTemporarios(int marca, bool truncar, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    bool temConstrutor(int idEspaco);
    void emitirAlocar(int slot, int idEspaco, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void emitirGravarTabela(const ArgumentoIR& objeto, int idEspaco, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ComandoIR montarChamada(const char* nome, std::initializer_list<ArgumentoIR> args);
    void emitirChamada(const char* nome, std::initializer_list<ArgumentoIR> args, std::vector<ComandoIR>& saida);
    ArgumentoIR capturarChamada(ComandoIR& comando, TipoVariavel tipoRetorno, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void reservarNoFrame(int bytes, int slot, std::vector<ComandoIR>& saida);
    void copiarEspaco(const ArgumentoIR& origem, const ArgumentoIR& destino, int idEspaco, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    ArgumentoIR criarCopiaEspaco(const ArgumentoIR& origem, int idEspaco, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);
    void zerarAntesDeCopiar(const ArgumentoIR& destino, int idEspaco, std::vector<ComandoIR>& saida);

    // === gerador_globais.h ===
    void registrarGlobaisDeclaradas(const Programa& programa);
    void vincularGlobais(ContextoFuncao& ctx, std::vector<ComandoIR>& saida);
    FuncaoIR gerarIniciarGlobais(std::vector<DadoEstaticoIR>& dados);
    bool buscarGlobalEscalar(const char* nome, CampoEstatico& campo, std::string& simbolo);
    int idEspacoDaGlobal(const char* nome);
    bool baseGlobalDeEspaco(const char* nome, ArgumentoIR& base, std::vector<ComandoIR>& saida, ContextoFuncao& ctx);

    // === gerador_final.h ===
    bool tentarAvaliarFinal(const char* nome, const std::vector<ArgumentoIR>& argumentos, ArgumentoIR* resultado);
    ArgumentoIR resolverConstante(const Expressao& expressao, ContextoFuncao& ctx);
    ArgumentoIR converterConstante(ArgumentoIR valor, bool flutuante, int largura, ContextoFuncao& ctx);
    bool avaliarCondicaoFinal(const Condicao& cond, ContextoFuncao& ctx);
    FluxoFinal executarBlocoFinal(const std::vector<Comando>& corpo, ContextoFuncao& ctx, ArgumentoIR& retorno);
    FluxoFinal executarComandoFinal(const Comando& comando, ContextoFuncao& ctx, ArgumentoIR& retorno);
    void vincularFinaisGlobais(ContextoFuncao& ctx);
    void contarPassoFinal();
    void conferirFuncaoFinal(const DeclaracaoFuncao& funcao);
    void conferirBlocoFinal(const std::vector<Comando>& corpo, const DeclaracaoFuncao& funcao);
    const char* motivoExpressaoFinal(const Expressao& e);
    const char* motivoCondicaoFinal(const Condicao& cond);
    const DeclaracaoVariavel* buscarArrayFinal(const std::string& nome);
    bool itemDeArrayFinal(const DeclaracaoVariavel& g, const Expressao& indice, const char* campo, ContextoFuncao& ctx, Expressao& resultado);
    Expressao reescreverFinais(const Expressao& e, ContextoFuncao& ctx);
    Condicao reescreverCondicaoFinal(const Condicao& cond, ContextoFuncao& ctx);
};

#include "gerador_nomes.h"
#include "gerador_tipos.h"
#include "gerador_funcoes.h"
#include "gerador_expressoes.h"
#include "gerador_condicoes.h"
#include "gerador_comandos.h"
#include "gerador_declaracoes.h"
#include "gerador_chamadas.h"
#include "gerador_ponteiros.h"
#include "gerador_heranca.h"
#include "gerador_campos.h"
#include "gerador_estaticos.h"
#include "gerador_vida.h"
#include "gerador_globais.h"
#include "gerador_final.h"
#include "gerador_globais_espaco.h"