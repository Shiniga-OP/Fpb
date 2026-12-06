// otimi/dobra_se.h
#pragma once
#include <stdint.h>
#include "otimizacao.h"

// dobra de desvios: "se(3 > 2) A senao B" com os dois lados imediatos vira só o bloco escolhido(A), no lugar do SE.
// Se a condição é falsa e não há "senao", o SE some. O bloco descartado é liberado.
// Só inteiros de 4 ou 8 bytes, com a mesma largura nos dois lados(igual ao DobraConstantes).
// O PropagaConstantes é quem deixa os dois lados imediatos: o lado esquerdo só é trocado quando o direito já é imediato.
struct DobraSe : Otimizacao {
    const char* nome() const override { return "dobra-se"; }

    bool executar(FuncaoIR& funcao) override {
        return dobrarBloco(funcao.instrucoes);
    }

private:
    static bool ehImediatoInteiro(const ArgumentoIR& a) {
        return a.tipo == ArgumentoIR::Tipo::IMEDIATO && !a.ehFlutuante && !a.ehPonteiro && !a.ehTemporario;
    }

    // 1 = verdadeira, 0 = falsa, -1 = não dobra
    static int avaliar(const InstrucaoSe& se) {
        if(!ehImediatoInteiro(se.esquerda) || !ehImediatoInteiro(se.direita)) return -1;
        int largura = se.esquerda.larguraBytes;
        if(largura != se.direita.larguraBytes || (largura != 4 && largura != 8)) return -1;
        long a = se.esquerda.imediato;
        long b = se.direita.imediato;
        if(largura == 4) {
            a = (long)(int32_t)a;
            b = (long)(int32_t)b;
        }
        OperadorComparacaoIR op = se.operador;
        bool r;
        if(op == OperadorComparacaoIR::IGUAL) r = a == b;
        else if(op == OperadorComparacaoIR::DIFERENTE) r = a != b;
        else if(op == OperadorComparacaoIR::MAIOR) r = a > b;
        else if(op == OperadorComparacaoIR::MENOR) r = a < b;
        else if(op == OperadorComparacaoIR::MAIOR_IGUAL) r = a >= b;
        else r = a <= b;
        return r ? 1 : 0;
    }

    static bool temDobravel(const Vetor<ComandoIR>& bloco) {
        for(int i = 0; i < bloco.tam; i++) {
            const ComandoIR& c = bloco[i];
            if(c.tipo == ComandoIR::Tipo::SE && avaliar(c.instrucaoSe) != -1) return true;
        }
        return false;
    }

    // desce nos blocos aninhados de um comando que fica
    static bool dobrarFilhos(ComandoIR& c) {
        bool alterou = false;
        if(c.tipo == ComandoIR::Tipo::SE) {
            if(dobrarBloco(*c.instrucaoSe.entao)) alterou = true;
            if(c.instrucaoSe.temSenao && dobrarBloco(*c.instrucaoSe.senaoCorpo)) alterou = true;
        } else if(c.tipo == ComandoIR::Tipo::ENQUANTO) {
            if(dobrarBloco(*c.instrucaoEnquanto.comandosCondicao)) alterou = true;
            if(dobrarBloco(*c.instrucaoEnquanto.corpo)) alterou = true;
        }
        return alterou;
    }

    static bool dobrarBloco(Vetor<ComandoIR>& bloco) {
        if(!temDobravel(bloco)) {
            bool alterou = false;
            for(int i = 0; i < bloco.tam; i++) {
                if(dobrarFilhos(bloco[i])) alterou = true;
            }
            return alterou;
        }
        // reconstrói o bloco: o SE dobrado é trocado pelos comandos do ramo escolhido
        Vetor<ComandoIR> novo;
        novo.iniciar();
        for(int i = 0; i < bloco.tam; i++) {
            ComandoIR& c = bloco[i];
            int resultado = c.tipo == ComandoIR::Tipo::SE ? avaliar(c.instrucaoSe) : -1;
            if(resultado == -1) {
                dobrarFilhos(c);
                novo.empurrar(c);
                continue;
            }
            InstrucaoSe& se = c.instrucaoSe;
            Vetor<ComandoIR>* escolhido = nullptr;
            if(resultado == 1) {
                escolhido = se.entao;
                se.entao = nullptr;
            } else if(se.temSenao) {
                escolhido = se.senaoCorpo;
                se.senaoCorpo = nullptr;
            }
            if(escolhido) {
                dobrarBloco(*escolhido);
                for(int j = 0; j < escolhido->tam; j++) novo.empurrar((*escolhido)[j]);
                // os comandos agora pertencem ao bloco novo: só a casca do ramo é liberada
                escolhido->liberar();
                delete escolhido;
            }
            liberarBloco(se.entao);
            liberarBloco(se.senaoCorpo);
            se.esquerda.liberar();
            se.direita.liberar();
        }
        bloco.liberar();
        bloco = novo;
        return true;
    }
};