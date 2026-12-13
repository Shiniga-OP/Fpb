// compilador/analise/analisador.h
#pragma once
#include <stdexcept>
#include <string>
#include <vector>
#include <string.h>
#include <stdlib.h>
#include "../entrada/config.h"
#include "../entrada/diagnostico.h"
#include "../entrada/ast.h"

// uma lista de inicialização de array multidimensional lida em árvore: "valores" no último nível, "filhos"(sublistas) nos de cima.
struct NoListaArray {
    std::vector<Expressao> valores;
    std::vector<NoListaArray> filhos;
};

// declaração de variável já vista: "tamArray" é -1 quando não é array. "pos" é o índice do token onde ela começa.
struct DeclaracaoRegistrada {
    std::string nome;
    int tamArray;
    size_t pos;
    std::vector<int> dimensoes; // vazio = array simples ou não-array; 2 ou mais = multidimensional
};

class Analisador {
public:
    explicit Analisador(const std::vector<Token>& tokens) : tokens(tokens) {}

    std::vector<Token> tokens; // cópia própria dos tokens
    size_t pos = 0;
    std::vector<DeclaracaoRegistrada> declaracoesVistas;

    // ===== declarações: cada método é definido(inline) no leitor indicado =====

    // === analise_base.h ===
    Programa analisar();
    const Token& atual();
    TipoToken tipoEm(int desl);
    bool verificar(TipoToken tipo);
    const Token& consumir(TipoToken tipo, const char* mensagemErro);
    void pularPontoVirgula();
    bool ehAnotacao(const char* nome);
    bool consumirAnotacao(const char* nome);
    [[noreturn]] void erro(const char* mensagem);
    Inclusao analisarInclusao(TipoToken diretiva = TipoToken::INCLUIR);
    TipoVariavel analisarTipoValor(const char* mensagemErro);
    void sincronizar(size_t inicio, bool topo);
    void analisarComandoSeguro(std::vector<Comando>& corpo);

    // === analise_funcoes.h ===
    DeclaracaoFuncao analisarFuncao();
    void analisarParametrosECorpo(DeclaracaoFuncao& funcao);
    TipoRetorno analisarTipoRetorno();
    Parametro analisarParametro();

    // === analise_espacos.h ===
    DeclaracaoEspaco analisarEspaco();
    void analisarClasse(Programa& programa, bool exportada = false);
    void analisarCamposExtras(DeclaracaoEspaco& espaco, const CampoEspaco& campo);
    void analisarPadraoCampo(CampoEspaco& campo);
    bool ehInicioDeclaracaoEspaco();
    bool ehDeclaracaoEstatica();

    // === analise_comandos.h ===
    Comando analisarComando();
    Comando analisarComandoSemPosicao();
    Comando analisarComandoCadeia();
    void analisarBloco(std::vector<Comando>& corpo);

    // === analise_atribuicoes.h ===
    Expressao montarOperacaoComposta(TipoToken op, const Expressao& lido);
    Expressao montarIncremento(const Expressao& destino, OperadorAritmetico op);
    Expressao analisarPosfixo(Expressao base);
    Reatribuicao analisarReatribuicao();
    bool ehTokenReatribuicao(TipoToken tipo);

    // === analise_declaracoes.h ===
    DeclaracaoVariavel analisarDeclaracaoVariavel(bool global = false);
    DeclaracaoVariavel analisarDeclaracaoVariavelBase(bool global);
    int tamanhoDeArrayVisivel(const std::string& nome, size_t posUso);
    const DeclaracaoRegistrada* declaracaoVisivel(const std::string& nome, size_t posUso);
    NoListaArray lerNivelLista(size_t nivel, size_t total);
    void achatarLista(const NoListaArray& no, size_t nivel, const std::vector<int>& dimensoes, DeclaracaoVariavel& decl, bool elementoEspaco);
    void analisarListaDimensoes(DeclaracaoVariavel& decl, std::vector<int>& dimensoes, bool elementoEspaco);
    void analisarListaInicial(DeclaracaoVariavel& decl);
    void analisarEnum(bool substituirNomes = true);

    // === analise_controle.h ===
    ComandoRetorne analisarRetorne();
    ComandoSe analisarSe();
    ComandoEnquanto analisarEnquanto();
    void analisarPartePor(std::vector<Comando>& destino, bool ehInicio);
    ComandoPor analisarPor();
    ComandoApagar analisarApagar();
    ComandoTentar analisarTentar();
    ComandoLancar analisarLancar();

    // === analise_escolher.h ===
    ComandoEscolher analisarEscolher();
    void analisarCorpoEscolher(std::vector<Comando>& corpo);

    // === analise_chamadas.h ===
    ChamadaSistemaCrua analisarNucleoChamadaSistema();
    ChamadaSistemaCrua analisarChamadaSistemaCrua();
    ChamadaSistemaCrua analisarChamadaSistemaComDestino();
    ComandoInstrucao analisarInstrucao();
    ChamadaFuncao analisarChamadaFuncao();
    bool ehChamadaMetodo();
    std::string lerNomeMetodo();
    ChamadaFuncao analisarChamadaMetodo();
    void analisarArgumentos(std::vector<Expressao>& destino);
    Expressao analisarChamadaFuncaoComoExpressao();
    Expressao analisarChamadaMetodoComoExpressao();

    // === analise_condicoes.h ===
    OperadorComparacao analisarOperadorComparacao(const char* nomeConstrucao);
    bool ehTokenComparacao(TipoToken tipo);
    bool ehCondicaoAgrupada();
    Condicao montarCondicaoLogica(Condicao::Tipo tipo, const Condicao& esq, const Condicao& dir);
    Condicao analisarCondicao(const char* nomeConstrucao);
    Condicao analisarCondicaoE(const char* nomeConstrucao);
    Condicao analisarCondicaoBase(const char* nomeConstrucao);

    // === analise_expressoes.h ===
    bool operadorDoNivel(int nivel, OperadorAritmetico& op);
    Expressao analisarBinaria(int nivel);
    Expressao analisarExpressaoAditiva();
    Expressao analisarExpressaoSemTernario();
    Expressao analisarConversao();
    Expressao analisarExpressaoParentesizada();
    Expressao analisarBytes();
    Expressao analisarExpressaoPrimaria();

    // === analise_primarias.h ===
    Expressao analisarPrimariaSemPosfixo();
    Expressao analisarRegistradorSistema();
    Expressao analisarLista();
    Expressao analisarNovo();
    Expressao analisarEndereco();
    Expressao analisarIncrementoPrefixo();
    Expressao analisarComplemento();
    Expressao analisarNumeroNegativo();
    Expressao analisarMenosUnario();
    Expressao analisarNegacao();
    Expressao continuarCadeia(Expressao base);
    Expressao analisarIndices(Expressao base);
    Expressao analisarIndicesMulti(Expressao base, const std::vector<int>& dimensoes);
    Expressao analisarIndexacao();
    Expressao montarAcessoCampo(const char* nome, const char* campo);
};

// definições dos métodos(cada arquivo inclui este de volta; #pragma once evita ciclo)
#include "analise_auxiliares.h"
#include "analise_base.h"
#include "analise_funcoes.h"
#include "analise_espacos.h"
#include "analise_comandos.h"
#include "analise_atribuicoes.h"
#include "analise_declaracoes.h"
#include "analise_controle.h"
#include "analise_escolher.h"
#include "analise_chamadas.h"
#include "analise_condicoes.h"
#include "analise_expressoes.h"
#include "analise_primarias.h"