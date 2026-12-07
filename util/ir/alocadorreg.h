// util/ir/alocadorreg.h
#pragma once
#include "../config.h"
#include "ir.h"

// ===== liberação por último uso =====
// cada slot ganha um registrador físico na primeira definição e o devolve após a última posição em que aparece(blocos aninhados incluídos).
// Sem registrador livre, o slot continua na pilha(ldr/str).

// primeira e última posição em que cada slot aparece(vetores paralelos indexados por slot, -1 = nunca)
// e o contador "pos" da instrução atual, compartilhado por toda a varredura da função.
struct UsosSlots {
    Vetor<int> primeiraPos;
    Vetor<int> ultimaPos;
    int pos;
};

// registra primeira/última posição de cada slot. A numeração(usos.pos) é contínua pela função toda, inclusive em blocos aninhados.
inline void registrarUsoArgumento(const ArgumentoIR& arg, UsosSlots& usos) {
    if(arg.tipo != ArgumentoIR::Tipo::REGISTRADOR) return;
    int slot = arg.registrador;
    if(usos.primeiraPos[slot] == -1) usos.primeiraPos[slot] = usos.pos;
    usos.ultimaPos[slot] = usos.pos; // sempre atualiza: queremos o MAIOR(ultimo uso)
}

inline void registrarDefinicaoSlot(int slot, UsosSlots& usos) {
    if(usos.primeiraPos[slot] == -1) usos.primeiraPos[slot] = usos.pos;
    if(usos.ultimaPos[slot] < usos.pos) usos.ultimaPos[slot] = usos.pos;
}

inline void varrerBlocoParaUsos(const Vetor<ComandoIR>& bloco, UsosSlots& usos) {
    for(int i = 0; i < bloco.tam; i++) {
        const ComandoIR& c = bloco[i];
        if(c.tipo == ComandoIR::Tipo::ENQUANTO) {
            // condição e corpo reexecutam a cada iteração: todo slot usado no laço vive até o fim dele
            int posAntesDoLaco = usos.pos;
            varrerBlocoParaUsos(*c.instrucaoEnquanto.comandosCondicao, usos);
            paraCadaOperando(c, registrarUsoArgumento, usos);
            varrerBlocoParaUsos(*c.instrucaoEnquanto.corpo, usos);
            varrerBlocoParaUsos(*c.instrucaoEnquanto.passo, usos);
            for(int s = 0; s < usos.ultimaPos.tam; s++) {
                if(usos.ultimaPos[s] >= posAntesDoLaco && usos.ultimaPos[s] <= usos.pos) {
                    usos.ultimaPos[s] = usos.pos;
                }
            }
        } else {
            paraCadaOperando(c, registrarUsoArgumento, usos);
            int slot = slotDefinidoPor(c);
            if(slot >= 0) registrarDefinicaoSlot(slot, usos);
            paraCadaFilho(c, varrerBlocoParaUsos, usos);
        }
        usos.pos++; // cada ComandoIR do bloco ocupa uma posição própria na numeração
    }
}

// marca em "forcaPilha" todo slot cujo endereço é tomado(ENDERECO_SLOT, de "@nome"): registrador físico não tem endereço, então
// esse slot nunca ganha registrador e fica o tempo todo na pilha. Varre também os blocos aninhados.
inline void marcarSlotsComEndereco(const Vetor<ComandoIR>& bloco, Vetor<bool>& forcaPilha) {
    for(int i = 0; i < bloco.tam; i++) {
        const ComandoIR& c = bloco[i];
        if(c.tipo == ComandoIR::Tipo::ENDERECO_SLOT) forcaPilha[c.instrucaoEnderecoSlot.slotOrigem] = true;
        paraCadaFilho(c, marcarSlotsComEndereco, forcaPilha);
    }
}

// aloca x19..x27 por último uso: slots em ordem de primeira aparição, registradores devolvidos após a última posição do dono. Sem registrador livre, o slot fica na pilha.
// "inicio" nunca recebe registrador físico: não tem prólogo/epílogo, então nada seria salvo/restaurado e um bl de usuário destruiria o valor.
// Exceção: "inicio" @nua(bare-metal) roda antes de ter pilha, então os slots precisam caber em registradores(quem chama não existe, nada a preservar).
inline void alocarRegistradores(FuncaoIR& funcaoIR) {
    int totalSlots = funcaoIR.totalSlots;
    funcaoIR.registradorDoSlot.iniciar();
    for(int i = 0; i < totalSlots; i++) funcaoIR.registradorDoSlot.empurrar(DONO_SLOT_NENHUM);
    if(totalSlots == 0 || (funcaoIR.ehInicio && !funcaoIR.ehNua) || funcaoIR.usaTentar) return;

    UsosSlots usos;
    usos.primeiraPos.iniciar();
    usos.ultimaPos.iniciar();
    for(int i = 0; i < totalSlots; i++) {
        usos.primeiraPos.empurrar(-1);
        usos.ultimaPos.empurrar(-1);
    }
    Vetor<int>& primeiraPos = usos.primeiraPos;
    Vetor<int>& ultimaPos = usos.ultimaPos;
    // parâmetros já nascem definidos na posição 0(prólogo)
    for(int i = 0; i < funcaoIR.totalParametros; i++) {
        primeiraPos[i] = 0;
        if(ultimaPos[i] < 0) ultimaPos[i] = 0;
    }
    usos.pos = 1; // posição 0 reservada pro prólogo/parâmetros acima
    varrerBlocoParaUsos(funcaoIR.instrucoes, usos);

    // ocupadoPor[r] = slot que usa o registrador r(x19..x27), ou DONO_SLOT_NENHUM
    int ocupadoPor[TOTAL_REGISTRADORES_FISICOS];
    for(int r = 0; r < TOTAL_REGISTRADORES_FISICOS; r++) ocupadoPor[r] = DONO_SLOT_NENHUM;

    // slots com definição, ordenados por primeira aparição
    Vetor<int> ordem;
    ordem.iniciar();
    Vetor<bool> forcaPilha;
    forcaPilha.iniciar();
    for(int s = 0; s < totalSlots; s++) forcaPilha.empurrar(false);
    marcarSlotsComEndereco(funcaoIR.instrucoes, forcaPilha);
    for(int s = 0; s < totalSlots; s++) {
        if(primeiraPos[s] >= 0 && !forcaPilha[s]) ordem.empurrar(s);
    }
    forcaPilha.liberar();
    for(int i = 1; i < ordem.tam; i++) {
        int chave = ordem[i];
        int j = i - 1;
        while(j >= 0 && primeiraPos[ordem[j]] > primeiraPos[chave]) {
            ordem[j + 1] = ordem[j];
            j--;
        }
        ordem[j + 1] = chave;
    }

    for(int i = 0; i < ordem.tam; i++) {
        int slot = ordem[i];
        int inicioSlot = primeiraPos[slot];

        // devolve registradores cujo dono já passou do último uso. Tem que ser "<" estrito: se o último uso de um slot e a definição de outro caem na mesma
        // instrução("meio = v10 + v11"), o registrador de v10 ainda é lido ali.
        for(int r = 0; r < TOTAL_REGISTRADORES_FISICOS; r++) {
            int dono = ocupadoPor[r];
            if(dono != DONO_SLOT_NENHUM && ultimaPos[dono] < inicioSlot && dono != slot) {
                ocupadoPor[r] = DONO_SLOT_NENHUM;
            }
        }
        // procura um registrador livre pro slot atual.
        int registradorEscolhido = DONO_SLOT_NENHUM;
        for(int r = 0; r < TOTAL_REGISTRADORES_FISICOS; r++) {
            if(ocupadoPor[r] == DONO_SLOT_NENHUM) { registradorEscolhido = r; break; }
        }
        if(registradorEscolhido != DONO_SLOT_NENHUM) {
            ocupadoPor[registradorEscolhido] = slot;
            funcaoIR.registradorDoSlot[slot] = registradorEscolhido;
        }
        // se não achou, o slot fica DONO_SLOT_NENHUM(estoura pra pilha).
    }
    primeiraPos.liberar();
    ultimaPos.liberar();
    ordem.liberar();
}