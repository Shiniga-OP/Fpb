// compilador/ir/emissao_ir.h
#pragma once
#include <string>
#include <vector>
#include "ir.h"

// empurra "slot = valor"(REATRIBUICAO) na saída.
inline void empurrarReatribuicao(std::vector<ComandoIR>& saida, int slot, const ArgumentoIR& valor, int largura) {
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::REATRIBUICAO;
    comandoIR.instrucaoReatribuicao.slotDestino = slot;
    comandoIR.instrucaoReatribuicao.valor = valor;
    comandoIR.instrucaoReatribuicao.larguraDestino = largura;
    saida.push_back(comandoIR);
}

// empurra "slot = ponteiro[indice]"(LEITURA_INDEXADA) na saída.
inline void empurrarLeituraIndexada(std::vector<ComandoIR>& saida, int slot, const ArgumentoIR& ponteiro, const ArgumentoIR& indice) {
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::LEITURA_INDEXADA;
    comandoIR.instrucaoLeituraIndexada.slotDestino = slot;
    comandoIR.instrucaoLeituraIndexada.ponteiro = ponteiro;
    comandoIR.instrucaoLeituraIndexada.indice = indice;
    saida.push_back(comandoIR);
}

// empurra "ponteiro[indice] = valor"(ESCRITA_INDEXADA) na saída.
inline void empurrarEscritaIndexada(std::vector<ComandoIR>& saida, const ArgumentoIR& ponteiro, const ArgumentoIR& indice, const ArgumentoIR& valor) {
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::ESCRITA_INDEXADA;
    comandoIR.instrucaoEscritaIndexada.ponteiro = ponteiro;
    comandoIR.instrucaoEscritaIndexada.indice = indice;
    comandoIR.instrucaoEscritaIndexada.valor = valor;
    saida.push_back(comandoIR);
}

// empurra "slot = esquerda OP direita"(OPERACAO_ARITMETICA) na saída.
inline void empurrarOperacao(std::vector<ComandoIR>& saida, int slot, const ArgumentoIR& esquerda, OperadorAritmetico operador, const ArgumentoIR& direita) {
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::OPERACAO_ARITMETICA;
    comandoIR.instrucaoOperacaoAritmetica.slotDestino = slot;
    comandoIR.instrucaoOperacaoAritmetica.esquerda = esquerda;
    comandoIR.instrucaoOperacaoAritmetica.operador = operador;
    comandoIR.instrucaoOperacaoAritmetica.direita = direita;
    saida.push_back(std::move(comandoIR));
}

// empurra "#chamada_sistema argumentos"(CHAMADA_SISTEMA_CRUA) na saída. slotDestino >= 0 grava o resultado nesse slot.
inline void empurrarChamadaSistema(std::vector<ComandoIR>& saida, const std::vector<ArgumentoIR>& argumentos, int slotDestino) {
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::CHAMADA_SISTEMA_CRUA;
    comandoIR.chamadaSistemaCrua.argumentos = argumentos;
    if(slotDestino >= 0) {
        comandoIR.chamadaSistemaCrua.capturaResultado = true;
        comandoIR.chamadaSistemaCrua.slotDestino = slotDestino;
    }
    saida.push_back(std::move(comandoIR));
}

// o mesmo valor visto como endereço de 8 bytes(o slot guarda o endereço do corpo, não o corpo).
inline ArgumentoIR comoEndereco(ArgumentoIR argumento) {
    argumento.larguraBytes = 8;
    argumento.espacoPorValor = false;
    argumento.ehPonteiro = true;
    return argumento;
}

// true se a lista de globais já tem "simbolo".
template<typename ListaGlobais>
inline bool temGlobal(const ListaGlobais& globais, const std::string& simbolo) {
    for(size_t i = 0; i < globais.size(); i++) {
        if(simbolo == globais[i].simbolo) return true;
    }
    return false;
}