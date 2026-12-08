// compilador/arquiteturas/arm64/arm64_excecoes.h
#pragma once
#include "arm64.h"

// contexto de um "tentar"(TAM_CONTEXTO_TENTAR bytes na área de arrays): 0 anterior, 8 sp, 16 x29, 24 endereço do "pegar", 32..103 x19..x27.
// _excecao_topo aponta pro contexto do "tentar" ativo mais interno(0 = nenhum). _excecao_atual guarda o objeto lançado.
inline void emitirSalvosDoContexto(std::ostringstream& saida, const char* base, bool salvar) {
    const char* par = salvar ? "stp" : "ldp";
    const char* um = salvar ? "str" : "ldr";
    saida << par << " x19, x20, [" << base << ", #32]\n";
    saida << par << " x21, x22, [" << base << ", #48]\n";
    saida << par << " x23, x24, [" << base << ", #64]\n";
    saida << par << " x25, x26, [" << base << ", #80]\n";
    saida << um << " x27, [" << base << ", #96]\n";
}

// topo = contexto.anterior
inline void ARM64::emitirDesempilharTentar(std::ostringstream& saida, int posContexto) {
    emitirAddSubImediato(saida, "add", "x9", "sp", baseArrays + posContexto);
    saida << "ldr x11, [x9]\n";
    emitirEnderecoSimbolo(saida, "x10", "_excecao_topo");
    saida << "str x11, [x10]\n";
}

inline void ARM64::emitirExcecao(std::ostringstream& saida, const ComandoIR& comando) {
    if(comando.tipo == ComandoIR::Tipo::LANCAR) {
        int idRotulo = contadorRotulos++;
        std::string rotuloOk = "_lancar_ok_" + std::to_string(idRotulo);
        emitirCarregarValorEmComLargura(saida, "x9", comando.instrucaoLancar.valor, 8);
        emitirEnderecoSimbolo(saida, "x10", "_excecao_atual");
        saida << "str x9, [x10]\n";
        emitirEnderecoSimbolo(saida, "x10", "_excecao_topo");
        saida << "ldr x11, [x10]\n";
        saida << "cbnz x11, " << rotuloOk << "\n";
        saida << "mov x0, 1\n"; // sem "tentar" ativo: encerra o processo com erro
        saida << "mov x8, " << numSistema(ChamadaSistemaId::SAIR_GRUPO) << "\n";
        saida << "svc 0\n";
        saida << rotuloOk << ":\n";
        saida << "ldr x12, [x11]\n";
        saida << "str x12, [x10]\n";
        saida << "ldr x12, [x11, #8]\n";
        saida << "mov sp, x12\n";
        saida << "ldr x29, [x11, #16]\n";
        emitirSalvosDoContexto(saida, "x11", false);
        saida << "ldr x12, [x11, #24]\n";
        saida << "br x12\n\n";
        return;
    }
    const InstrucaoTentar& t = comando.instrucaoTentar;
    std::string id = std::to_string(t.id);
    if(comando.tipo == ComandoIR::Tipo::TENTAR_ENTRAR) {
        emitirAddSubImediato(saida, "add", "x9", "sp", baseArrays + t.posContexto);
        emitirEnderecoSimbolo(saida, "x10", "_excecao_topo");
        saida << "ldr x11, [x10]\n";
        saida << "str x11, [x9]\n";
        saida << "str x9, [x10]\n";
        saida << "mov x11, sp\n";
        saida << "stp x11, x29, [x9, #8]\n";
        saida << "adr x11, _tentar_pegar_" << id << "\n";
        saida << "str x11, [x9, #24]\n";
        emitirSalvosDoContexto(saida, "x9", true);
        saida << "\n";
    } else if(comando.tipo == ComandoIR::Tipo::TENTAR_SAIR) {
        emitirDesempilharTentar(saida, t.posContexto);
        saida << "b _tentar_fim_" << id << "\n\n";
    } else if(comando.tipo == ComandoIR::Tipo::TENTAR_PEGAR) {
        saida << "_tentar_pegar_" << id << ":\n";
        emitirEnderecoSimbolo(saida, "x10", "_excecao_atual");
        saida << "ldr x9, [x10]\n";
        emitirGravarSlot(saida, "x9", t.slotDestino, 8);
        saida << "\n";
    } else if(comando.tipo == ComandoIR::Tipo::TENTAR_FIM) {
        saida << "_tentar_fim_" << id << ":\n\n";
    } else {
        emitirDesempilharTentar(saida, t.posContexto);
        saida << "\n";
    }
}