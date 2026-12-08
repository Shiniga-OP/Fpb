// compilador/otimi/propaga_const.h
#pragma once
#include <stdint.h>
#include <vector>
#include "otimizacao.h"

// propagação de constantes: depois de "slot = 5" (REATRIBUICAO com imediato inteiro), os usos seguintes de "slot" viram o imediato 5,
// até o slot ser redefinido. Assim "d = a + 1" vira "d = 5 + 1", e o DobraConstantes termina o serviço na passada seguinte.
//
// Conservadora de propósito:
// - só inteiros de 4 ou 8 bytes, e só quando a largura de quem lê é igual à de quem gravou;
// - slot cujo endereço é tomado(ENDERECO_SLOT) nunca é propagado: pode ser alterado por ponteiro;
// - ENQUANTO: tudo que o laço define(condição + corpo + passo, aninhados incluídos) é esquecido ANTES de entrar, pois a segunda volta enxerga o valor novo;
// - SE: depois do comando, tudo que qualquer ramo define é esquecido;
// - só troca operandos de lugares onde imediato já aparece na IR: REATRIBUICAO, OPERACAO_ARITMETICA, lado direito de SE/ENQUANTO,
//   argumentos de chamada de usuário e RETORNE. Ponteiro/índice de acesso indexado, endereço de chamada indireta e chamada de sistema ficam de fora.
struct PropagaConstantes : Otimizacao {
    const char* nome() const override { return "propaga-constantes"; }

    bool executar(FuncaoIR& funcao) override {
        total = funcao.totalSlots;
        alterou = false;
        if(total <= 0) return false;
        proibido.assign(total, false);
        marcarEnderecos(funcao.instrucoes);

        Estado estado;
        estado.conhecido.assign(total, false);
        estado.valor.assign(total, 0);
        estado.largura.assign(total, 0);
        processarBloco(funcao.instrucoes, estado);
        return alterou;
    }

private:
    struct Estado {
        std::vector<bool> conhecido;
        std::vector<long> valor;
        std::vector<int> largura;
    };

    int total = 0;
    bool alterou = false;
    std::vector<bool> proibido; // slots com endereço tomado

    void marcarEnderecos(const std::vector<ComandoIR>& bloco) {
        for(size_t i = 0; i < bloco.size(); i++) {
            const ComandoIR& c = bloco[i];
            if(c.tipo == ComandoIR::Tipo::ENDERECO_SLOT) {
                int s = c.instrucaoEnderecoSlot.slotOrigem;
                if(s >= 0 && s < total) proibido[s] = true;
            } else if(c.tipo == ComandoIR::Tipo::SE) {
                marcarEnderecos(c.instrucaoSe.entao);
                if(c.instrucaoSe.temSenao) marcarEnderecos(c.instrucaoSe.senaoCorpo);
            } else if(c.tipo == ComandoIR::Tipo::ENQUANTO) {
                marcarEnderecos(c.instrucaoEnquanto.comandosCondicao);
                marcarEnderecos(c.instrucaoEnquanto.corpo);
                marcarEnderecos(c.instrucaoEnquanto.passo);
            }
        }
    }

    // marca em "defs" todo slot gravado dentro do bloco(blocos aninhados incluídos)
    void coletarDefinicoes(const std::vector<ComandoIR>& bloco, std::vector<bool>& defs) {
        for(size_t i = 0; i < bloco.size(); i++) {
            const ComandoIR& c = bloco[i];
            int s = slotDefinidoPor(c);
            if(s >= 0 && s < total) defs[s] = true;
            if(c.tipo == ComandoIR::Tipo::SE) {
                coletarDefinicoes(c.instrucaoSe.entao, defs);
                if(c.instrucaoSe.temSenao) coletarDefinicoes(c.instrucaoSe.senaoCorpo, defs);
            } else if(c.tipo == ComandoIR::Tipo::ENQUANTO) {
                coletarDefinicoes(c.instrucaoEnquanto.comandosCondicao, defs);
                coletarDefinicoes(c.instrucaoEnquanto.corpo, defs);
                coletarDefinicoes(c.instrucaoEnquanto.passo, defs);
            }
        }
    }

    void esquecer(Estado& estado, const std::vector<bool>& defs) {
        for(int s = 0; s < total; s++) {
            if(defs[s]) estado.conhecido[s] = false;
        }
    }

    // troca o REGISTRADOR por IMEDIATO se o slot tem valor conhecido e a leitura é compatível
    void substituir(ArgumentoIR& a, const Estado& estado) {
        if(a.tipo != ArgumentoIR::Tipo::REGISTRADOR) return;
        if(a.ehFlutuante || a.ehPonteiro || a.ehTemporario || a.idEspaco != -1) return;
        int s = a.registrador;
        if(s < 0 || s >= total || !estado.conhecido[s]) return;
        if(estado.largura[s] != a.larguraBytes) return;
        a.tipo = ArgumentoIR::Tipo::IMEDIATO;
        a.imediato = estado.valor[s];
        a.registrador = -1;
        alterou = true;
    }

    // o lado esquerdo de um SE só vira imediato quando o direito já é: assim o DobraSe resolve o desvio inteiro e nunca sobra um SE com o esquerdo imediato
    void substituirEsquerdaDoSe(InstrucaoSe& se, const Estado& estado) {
        const ArgumentoIR& d = se.direita;
        if(d.tipo != ArgumentoIR::Tipo::IMEDIATO) return;
        if(d.ehFlutuante || d.ehPonteiro || d.ehTemporario) return;
        if(se.esquerda.larguraBytes != d.larguraBytes) return;
        substituir(se.esquerda, estado);
    }

    void substituirOperandos(ComandoIR& c, const Estado& estado) {
        if(c.tipo == ComandoIR::Tipo::REATRIBUICAO) {
            substituir(c.instrucaoReatribuicao.valor, estado);
        } else if(c.tipo == ComandoIR::Tipo::OPERACAO_ARITMETICA) {
            substituir(c.instrucaoOperacaoAritmetica.esquerda, estado);
            substituir(c.instrucaoOperacaoAritmetica.direita, estado);
        } else if(c.tipo == ComandoIR::Tipo::CHAMADA_FUNCAO_USUARIO) {
            std::vector<ArgumentoIR>& args = c.chamadaFuncaoUsuario.argumentos;
            for(size_t j = 0; j < args.size(); j++) substituir(args[j], estado);
        } else if(c.tipo == ComandoIR::Tipo::RETORNE) {
            if(c.instrucaoRetorne.temValor) substituir(c.instrucaoRetorne.valor, estado);
        }
    }

    // atualiza o estado com o slot que o comando grava
    void registrarDefinicao(const ComandoIR& c, Estado& estado) {
        int s = slotDefinidoPor(c);
        if(s < 0 || s >= total) return;
        estado.conhecido[s] = false;
        if(c.tipo != ComandoIR::Tipo::REATRIBUICAO || proibido[s]) return;
        const InstrucaoReatribuicao& r = c.instrucaoReatribuicao;
        const ArgumentoIR& v = r.valor;
        if(v.tipo != ArgumentoIR::Tipo::IMEDIATO) return;
        if(v.ehFlutuante || v.ehPonteiro || v.ehTemporario || v.idEspaco != -1) return;
        if(r.larguraDestino != 4 && r.larguraDestino != 8) return;
        if(v.larguraBytes != r.larguraDestino) return;
        estado.conhecido[s] = true;
        estado.valor[s] = r.larguraDestino == 4 ? (long)(int32_t)v.imediato : v.imediato;
        estado.largura[s] = r.larguraDestino;
    }

    void processarBloco(std::vector<ComandoIR>& bloco, Estado& estado) {
        for(size_t i = 0; i < bloco.size(); i++) {
            ComandoIR& c = bloco[i];
            if(c.tipo == ComandoIR::Tipo::ENQUANTO) {
                InstrucaoEnquanto& e = c.instrucaoEnquanto;
                // o que o laço grava não vale na entrada de nenhuma volta: esquece antes
                std::vector<bool> defs(total, false);
                coletarDefinicoes(e.comandosCondicao, defs);
                coletarDefinicoes(e.corpo, defs);
                coletarDefinicoes(e.passo, defs);
                esquecer(estado, defs);
                Estado dentro = estado;
                processarBloco(e.comandosCondicao, dentro);
                substituir(e.direita, dentro);
                processarBloco(e.corpo, dentro);
                // o passo roda depois do corpo ou direto do "continue": só vale o que já era certo na entrada da volta
                Estado noPasso = estado;
                processarBloco(e.passo, noPasso);
                // depois do laço vale "estado": entrada menos o que o laço define
            } else if(c.tipo == ComandoIR::Tipo::SE) {
                InstrucaoSe& se = c.instrucaoSe;
                substituir(se.direita, estado);
                substituirEsquerdaDoSe(se, estado);
                Estado ramoEntao = estado;
                processarBloco(se.entao, ramoEntao);
                if(se.temSenao) {
                    Estado ramoSenao = estado;
                    processarBloco(se.senaoCorpo, ramoSenao);
                }
                std::vector<bool> defs(total, false);
                coletarDefinicoes(se.entao, defs);
                if(se.temSenao) coletarDefinicoes(se.senaoCorpo, defs);
                esquecer(estado, defs);
            } else {
                if(c.tipo == ComandoIR::Tipo::TENTAR_PEGAR || c.tipo == ComandoIR::Tipo::TENTAR_FIM) estado.conhecido.assign(total, false);
                substituirOperandos(c, estado);
                registrarDefinicao(c, estado);
            }
        }
    }
};