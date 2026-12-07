// util/analisador.h
#pragma once
#include <stdexcept>
#include <string>
#include <string.h>
#include <stdlib.h>
#include "config.h"
#include "diagnostico.h"
#include "ast.h"

class Analisador {
public:
    explicit Analisador(const Vetor<Token>& tokens) : tokens(tokens) {}

    Vetor<Token> tokens; // não possuí: dono e quem chamou o Analisador
    size_t pos = 0;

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
    bool ehTokenTipoValor(TipoToken tipo);
    TipoVariavel analisarTipoValor(const char* mensagemErro);
    void sincronizar(size_t inicio, bool topo);
    void analisarComandoSeguro(Vetor<Comando>& corpo);

    // === analise_funcoes.h ===
    DeclaracaoFuncao analisarFuncao();
    void analisarParametrosECorpo(DeclaracaoFuncao& funcao);
    TipoRetorno analisarTipoRetorno();
    Parametro analisarParametro();

    // === analise_espacos.h ===
    DeclaracaoEspaco analisarEspaco();
    void analisarClasse(Programa& programa, bool exportada = false);
    void analisarCamposExtras(DeclaracaoEspaco& espaco, const CampoEspaco& campo);
    bool ehInicioDeclaracaoEspaco();
    bool ehDeclaracaoEstatica();

    // === analise_comandos.h ===
    Comando analisarComando();
    Comando analisarComandoSemPosicao();
    Comando analisarComandoCadeia();
    bool ehIndexacaoSeguidaDePonto();
    void analisarBloco(Vetor<Comando>& corpo);

    // === analise_atribuicoes.h ===
    Expressao montarOperacaoComposta(TipoToken op, const Expressao& lido);
    Expressao montarIncremento(const Expressao& destino, OperadorAritmetico op);
    Expressao analisarPosfixo(Expressao base);
    AtribuicaoIndexada analisarAtribuicaoIndexada();
    AtribuicaoCampo analisarAtribuicaoCampo();
    Reatribuicao analisarReatribuicao();
    bool ehTokenReatribuicao(TipoToken tipo);

    // === analise_declaracoes.h ===
    DeclaracaoVariavel analisarDeclaracaoVariavel(bool global = false);
    void analisarListaInicial(DeclaracaoVariavel& decl);
    void analisarEnum();

    // === analise_controle.h ===
    ComandoRetorne analisarRetorne();
    ComandoSe analisarSe();
    ComandoEnquanto analisarEnquanto();
    void analisarPartePor(Vetor<Comando>& destino, bool ehInicio);
    ComandoPor analisarPor();
    ComandoApagar analisarApagar();
    ComandoTentar analisarTentar();
    ComandoLancar analisarLancar();

    // === analise_chamadas.h ===
    ChamadaSistemaCrua analisarNucleoChamadaSistema();
    ChamadaSistemaCrua analisarChamadaSistemaCrua();
    ChamadaSistemaCrua analisarChamadaSistemaComDestino();
    ComandoInstrucao analisarInstrucao();
    ChamadaFuncao analisarChamadaFuncao();
    bool ehChamadaMetodo();
    std::string lerNomeMetodo();
    ChamadaFuncao analisarChamadaMetodo();
    void analisarArgumentos(Vetor<Expressao>& destino);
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
    Expressao analisarIndexacao();
    Expressao montarAcessoCampo(const char* nome, const char* campo);
};

// definições dos métodos(cada arquivo inclui este de volta; #pragma once evita ciclo)
#include "analise/analise_auxiliares.h"
#include "analise/analise_base.h"
#include "analise/analise_funcoes.h"
#include "analise/analise_espacos.h"
#include "analise/analise_comandos.h"
#include "analise/analise_atribuicoes.h"
#include "analise/analise_declaracoes.h"
#include "analise/analise_controle.h"
#include "analise/analise_chamadas.h"
#include "analise/analise_condicoes.h"
#include "analise/analise_expressoes.h"
#include "analise/analise_primarias.h"