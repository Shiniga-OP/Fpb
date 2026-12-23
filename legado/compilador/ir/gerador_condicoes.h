// compilador/ir/gerador_condicoes.h
#pragma once
#include "geradorir.h"

// ponteiro pra valor(int*, car*, longo*...): o único que a comparação lê pelo conteúdo. Nome*, imediatos e texto literal ficam de fora.
inline bool ehPonteiroDeValor(const ArgumentoIR& arg) {
    return arg.tipo == ArgumentoIR::Tipo::REGISTRADOR && arg.ehPonteiro && arg.idEspaco < 0 && !arg.espacoPorValor && arg.larguraElemento > 0;
}

// lê o elemento apontado sem reavaliar a expressão: mesmo caminho do "p[0]" em resolverIndexacao.
inline ArgumentoIR GeradorIR::lerConteudo(const ArgumentoIR& ponteiro, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    int slot = ctx.variaveisLocais.proximoSlot++;
    empurrarLeituraIndexada(saida, slot, ponteiro, imediatoInt(0));
    ArgumentoIR leitura = argumentoSlotLargura(slot, ponteiro.larguraElemento, ponteiro.elementoFlutuante);
    leitura.sinalizado = ponteiro.elementoSinalizado;
    return leitura;
}

// os dois lados de uma comparação. Dois ponteiros de valor comparam o conteúdo; "@" em qualquer lado força o endereço.
inline void GeradorIR::resolverOperandosComparacao(const Condicao& cond, ArgumentoIR& esquerda, ArgumentoIR& direita, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    esquerda = resolverExpressao(cond.esquerda, saida, ctx);
    direita = resolverExpressao(cond.direita, saida, ctx);
    bool porEndereco = cond.esquerda.tipo == Expressao::Tipo::ENDERECO || cond.direita.tipo == Expressao::Tipo::ENDERECO;
    if(!porEndereco && ehPonteiroDeValor(esquerda) && ehPonteiroDeValor(direita)) {
        esquerda = lerConteudo(esquerda, saida, ctx);
        direita = lerConteudo(direita, saida, ctx);
    }
    promoverFlutuantes(esquerda, direita, saida, ctx);
}

inline void GeradorIR::atribuirMarcacao(int slot, long valor, std::vector<ComandoIR>& saida) {
    empurrarReatribuicao(saida, slot, imediatoInt(valor), 4);
}

// invariante: a marcação "slot" vale 0 na entrada. Na saída vale 1 se "cond" é verdadeira, 0 senão.
// operandos com efeito colateral(chamadas) vão pro bloco onde só executam quando necessário(curto-circuito).
inline void GeradorIR::marcarSeVerdadeira(const Condicao& cond, int slot, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::SE;

    if(cond.tipo == Condicao::Tipo::COMPARACAO) {
        resolverOperandosComparacao(cond, comandoIR.instrucaoSe.esquerda, comandoIR.instrucaoSe.direita, saida, ctx);
        comandoIR.instrucaoSe.operador = cond.operador;
        atribuirMarcacao(slot, 1, comandoIR.instrucaoSe.entao);
        saida.push_back(std::move(comandoIR));
        return;
    }
    marcarSeVerdadeira(*cond.condEsquerda, slot, saida, ctx);
    comandoIR.instrucaoSe.esquerda = referenciaSlotInt(slot);
    comandoIR.instrucaoSe.direita = imediatoInt(0);
    if(cond.tipo == Condicao::Tipo::E) {
        // esquerda foi verdadeira: zera e deixa só a direita decidir
        comandoIR.instrucaoSe.operador = OperadorComparacao::DIFERENTE;
        atribuirMarcacao(slot, 0, comandoIR.instrucaoSe.entao);
    } else {
        // esquerda foi falsa: a direita decide
        comandoIR.instrucaoSe.operador = OperadorComparacao::IGUAL;
    }
    marcarSeVerdadeira(*cond.condDireita, slot, comandoIR.instrucaoSe.entao, ctx);
    saida.push_back(std::move(comandoIR));
}

// comparação simples continua igual a antes(sem custo extra). && / || viram uma marcação temporária comparada com 0.
inline void GeradorIR::resolverCondicao(const Condicao& cond, std::vector<ComandoIR>& saida, ContextoFuncao& ctx,
ArgumentoIR& esquerda, OperadorComparacao& operador, ArgumentoIR& direita) {
    if(cond.tipo == Condicao::Tipo::COMPARACAO) {
        resolverOperandosComparacao(cond, esquerda, direita, saida, ctx);
        operador = cond.operador;
        return;
    }
    int slot = ctx.variaveisLocais.proximoSlot++;
    atribuirMarcacao(slot, 0, saida);
    marcarSeVerdadeira(cond, slot, saida, ctx);
    esquerda = referenciaSlotInt(slot);
    operador = OperadorComparacao::DIFERENTE;
    direita = imediatoInt(0);
}