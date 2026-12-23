// compilador/otimi/dobra_const.h
#pragma once
#include "otimizacao.h"

// dobra de constantes: "slot = 2 + 3" (OPERACAO_ARITMETICA com os dois lados imediatos) vira "slot = 5" (REATRIBUICAO).
// Só inteiros de 4 ou 8 bytes, com a mesma largura nos dois lados. Flutuantes e larguras 1/2 ficam de fora. A conta é a mesma do GeradorIR(dobrarConstantes).
struct DobraConstantes : Otimizacao {
    const char* nome() const override { return "dobra-constantes"; }

    bool executar(FuncaoIR& funcao) override {
        bool alterou = false;
        paraCadaComando(funcao.instrucoes, [&](ComandoIR& c) {
            if(c.tipo != ComandoIR::Tipo::OPERACAO_ARITMETICA) return;
            if(dobrar(c)) alterou = true;
        });
        return alterou;
    }

private:
    static bool dobrar(ComandoIR& c) {
        InstrucaoOperacaoAritmetica& op = c.instrucaoOperacaoAritmetica;
        if(!ehParImediatoInteiro(op.esquerda, op.direita)) return false;
        ArgumentoIR valor;
        if(!dobrarConstantes(op.operador, op.esquerda, op.direita, valor)) return false;
        int slot = op.slotDestino;
        c.tipo = ComandoIR::Tipo::REATRIBUICAO;
        c.instrucaoReatribuicao.slotDestino = slot;
        c.instrucaoReatribuicao.valor = valor;
        c.instrucaoReatribuicao.larguraDestino = valor.larguraBytes;
        return true;
    }
};