// otimi/dobra_const.h
#pragma once
#include <stdint.h>
#include "otimizacao.h"

// dobra de constantes: "slot = 2 + 3" (OPERACAO_ARITMETICA com os dois lados imediatos) vira "slot = 5" (REATRIBUICAO).
// Só inteiros de 4 ou 8 bytes. Fora de propósito(semântica depende da arquitetura, então não arrisca): flutuantes, larguras 1/2,
// divisão/módulo(sinal e divisão por zero) e DESL_DIR(aritmético ou lógico).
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
    static bool ehImediatoInteiro(const ArgumentoIR& a) {
        return a.tipo == ArgumentoIR::Tipo::IMEDIATO && !a.ehFlutuante && !a.ehPonteiro && !a.ehTemporario;
    }

    // calcula a OP b em "largura" bytes(4 ou 8), com wrap. Devolve false se não dobra esse operador.
    static bool calcular(OperadorAritmeticoIR op, long a, long b, int largura, long& resultado) {
        uint64_t ua = (uint64_t)a;
        uint64_t ub = (uint64_t)b;
        uint64_t r;
        if(op == OperadorAritmeticoIR::SOMA) r = ua + ub;
        else if(op == OperadorAritmeticoIR::SUBTRACAO) r = ua - ub;
        else if(op == OperadorAritmeticoIR::MULTIPLICACAO) r = ua * ub;
        else if(op == OperadorAritmeticoIR::E_BIT) r = ua & ub;
        else if(op == OperadorAritmeticoIR::OU_BIT) r = ua | ub;
        else if(op == OperadorAritmeticoIR::XOU) r = ua ^ ub;
        else if(op == OperadorAritmeticoIR::DESL_ESQ) {
            if(b < 0 || b >= largura * 8) return false;
            r = ua << b;
        } else return false;
        if(largura == 4) resultado = (long)(int32_t)(uint32_t)r;
        else resultado = (long)r;
        return true;
    }

    static bool dobrar(ComandoIR& c) {
        InstrucaoOperacaoAritmetica& op = c.instrucaoOperacaoAritmetica;
        if(!ehImediatoInteiro(op.esquerda) || !ehImediatoInteiro(op.direita)) return false;
        int largura = op.esquerda.larguraBytes;
        if(largura != op.direita.larguraBytes || (largura != 4 && largura != 8)) return false;
        long resultado;
        if(!calcular(op.operador, op.esquerda.imediato, op.direita.imediato, largura, resultado)) return false;

        ArgumentoIR valor = op.esquerda;
        valor.simbolo = nullptr; // a cópia não herda o símbolo(se houver): quem libera é o liberar() abaixo
        valor.imediato = resultado;
        int slot = op.slotDestino;
        op.liberar();

        c.tipo = ComandoIR::Tipo::REATRIBUICAO;
        c.instrucaoReatribuicao.slotDestino = slot;
        c.instrucaoReatribuicao.valor = valor;
        c.instrucaoReatribuicao.larguraDestino = largura;
        return true;
    }
};