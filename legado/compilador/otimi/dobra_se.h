// compilador/otimi/dobra_se.h
#pragma once
#include <vector>
#include <utility>
#include "otimizacao.h"

// dobra de desvios: "se(3 > 2) A senao B" com os dois lados imediatos vira só o bloco escolhido(A), no lugar do SE.
// Se a condição é falsa e não há "senao", o SE some.
// Só inteiros de 4 ou 8 bytes, com a mesma largura nos dois lados(igual ao DobraConstantes). A comparação é a mesma do GeradorIR(compararImediatos).
// O PropagaConstantes é quem deixa os dois lados imediatos: o lado esquerdo só é trocado quando o direito já é imediato.
struct DobraSe : Otimizacao {
    const char* nome() const override { return "dobra-se"; }

    bool executar(FuncaoIR& funcao) override {
        return dobrarBloco(funcao.instrucoes);
    }

private:
    // 1 = verdadeira, 0 = falsa, -1 = não dobra
    static int avaliar(const InstrucaoSe& se) {
        if(!ehParImediatoInteiro(se.esquerda, se.direita)) return -1;
        bool verdade;
        if(!compararImediatos(se.operador, se.esquerda, se.direita, verdade)) return -1;
        return verdade ? 1 : 0;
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
        paraCadaFilho(c, [&](std::vector<ComandoIR>& filho) {
            if(dobrarBloco(filho)) alterou = true;
        });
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