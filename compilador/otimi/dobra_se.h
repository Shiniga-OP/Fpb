// compilador/otimi/dobra_se.h
#pragma once
#include <stdint.h>
#include <vector>
#include <utility>
#include "otimizacao.h"

// dobra de desvios: "se(3 > 2) A senao B" com os dois lados imediatos vira só o bloco escolhido(A), no lugar do SE.
// Se a condição é falsa e não há "senao", o SE some.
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
        OperadorComparacao op = se.operador;
        bool r;
        if(op == OperadorComparacao::IGUAL) r = a == b;
        else if(op == OperadorComparacao::DIFERENTE) r = a != b;
        else if(op == OperadorComparacao::MAIOR) r = a > b;
        else if(op == OperadorComparacao::MENOR) r = a < b;
        else if(op == OperadorComparacao::MAIOR_IGUAL) r = a >= b;
        else r = a <= b;
        return r ? 1 : 0;
    }

    static bool temDobravel(const std::vector<ComandoIR>& bloco) {
        for(size_t i = 0; i < bloco.size(); i++) {
            const ComandoIR& c = bloco[i];
            if(c.tipo == ComandoIR::Tipo::SE && avaliar(c.instrucaoSe) != -1) return true;
        }
        return false;
    }

    // desce nos blocos aninhados de um comando que fica
    static bool dobrarFilhos(ComandoIR& c) {
        bool alterou = false;
        if(c.tipo == ComandoIR::Tipo::SE) {
            if(dobrarBloco(c.instrucaoSe.entao)) alterou = true;
            if(c.instrucaoSe.temSenao && dobrarBloco(c.instrucaoSe.senaoCorpo)) alterou = true;
        } else if(c.tipo == ComandoIR::Tipo::ENQUANTO) {
            if(dobrarBloco(c.instrucaoEnquanto.comandosCondicao)) alterou = true;
            if(dobrarBloco(c.instrucaoEnquanto.corpo)) alterou = true;
        }
        return alterou;
    }

    static bool dobrarBloco(std::vector<ComandoIR>& bloco) {
        if(!temDobravel(bloco)) {
            bool alterou = false;
            for(size_t i = 0; i < bloco.size(); i++) {
                if(dobrarFilhos(bloco[i])) alterou = true;
            }
            return alterou;
        }
        // reconstrói o bloco: o SE dobrado é trocado pelos comandos do ramo escolhido
        std::vector<ComandoIR> novo;
        for(size_t i = 0; i < bloco.size(); i++) {
            ComandoIR& c = bloco[i];
            int resultado = c.tipo == ComandoIR::Tipo::SE ? avaliar(c.instrucaoSe) : -1;
            if(resultado == -1) {
                dobrarFilhos(c);
                novo.push_back(std::move(c));
                continue;
            }
            InstrucaoSe& se = c.instrucaoSe;
            std::vector<ComandoIR>* escolhido = nullptr;
            if(resultado == 1) {
                escolhido = &se.entao;
            } else if(se.temSenao) {
                escolhido = &se.senaoCorpo;
            }
            if(escolhido) {
                dobrarBloco(*escolhido);
                for(size_t j = 0; j < escolhido->size(); j++) {
                    novo.push_back(std::move((*escolhido)[j]));
                }
            }
            se.entao.clear();
            se.senaoCorpo.clear();
        }
        bloco = std::move(novo);
        return true;
    }
};