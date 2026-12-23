// compilador/arquiteturas/arm64/arm64_chamadas.h
#pragma once
#include "arm64.h"

// emite #chamada_sistema id, arg1, arg2, ...; cru: o primeiro identificador
// e o ID ABSTRATO da chamada de sistema (mesmo espaco de ChamadaSistemaId,
// ex: ESCREVER=1, SAIR=2), traduzido aqui pro numero real da chamada de
// sistema desta arquitetura via numSistema(). Os demais argumentos vao
// posicionalmente pra x0, x1, x2... na ordem em que foram escritos.
// suporta ate 6 argumentos posicionais(x0-x5), limite da convenção ARM64.
inline void ARM64::emitirChamadaSistemaCrua(std::ostringstream& saida, const InstrucaoChamadaSistemaCrua& instrucao) {
    static const char* registradores[] = { "x0", "x1", "x2", "x3", "x4", "x5" };
    int totalArgumentosPosicionais = static_cast<int>(instrucao.argumentos.size()) - 1;
    if(totalArgumentosPosicionais > 6) {
        throw std::runtime_error("Arquitetura ARM64: #chamada_sistema aceita no máximo 6 argumentos posicionais");
    }
    for(size_t i = 1; i < instrucao.argumentos.size(); i++) {
        const ArgumentoIR& arg = instrucao.argumentos[i];
        const char* registrador = registradores[i - 1];
        if(arg.tipo == ArgumentoIR::Tipo::SIMBOLO_TEXTO) {
            emitirEnderecoSimbolo(saida, registrador, arg.simbolo.c_str(), arg.ehFuncao);
        } else if(arg.tipo == ArgumentoIR::Tipo::REGISTRADOR) {
            // ldrb/ldr(w) num registrador w zera os bits altos do x correspondente, entao o x0-x5 completo chega correto pra chamada de sistema mesmo pra um valor "car"(1 byte) ou "int"(4 bytes).
            emitirCarregarSlot(saida, registrador, arg.registrador, arg.larguraBytes, arg.sinalizado);
        } else {
            bool usaW = (arg.larguraBytes <= 4);
            emitirMovImediato(saida, registrador, arg.imediato, usaW);
        }
    }
    const ArgumentoIR& idAbstrato = instrucao.argumentos[0];
    if(idAbstrato.tipo != ArgumentoIR::Tipo::IMEDIATO) {
        throw std::runtime_error("Arquitetura ARM64: o ID da #chamada_sistema precisa ser um valor imediato (int)");
    }
    ChamadaSistemaId id = static_cast<ChamadaSistemaId>(idAbstrato.imediato);
    saida << "mov x8, " << numSistema(id) << "\n";
    saida << "svc 0\n";
    if(instrucao.capturaResultado) {
        emitirGravarSlot(saida, "x0", instrucao.slotDestino, 8); // resultado de syscall(ex: ponteiro do mmap) e sempre 8 bytes
    }
    saida << "\n";
}

// emite uma chamada real a uma função de usuário: nome(arg1, arg2, ...);
// argumentos vao posicionalmente pra x0, x1, x2...(convencao AAPCS64),
// seguido de "bl nome". Suporta até 6 argumentos(x0-x5). Se a chamada
// for usada como valor de expressão(capturaResultado == true, ex:
// "int x = f();"), grava x0(valor de retorno, convenção AAPCS64) no
// slot destino logo apos o bl, antes que qualquer outra chamada possa sujar x0.
inline void ARM64::emitirChamadaFuncaoUsuario(std::ostringstream& saida, const InstrucaoChamadaFuncaoUsuario& instrucao) {
    int totalInteiros = 0;
    int totalFlutuantes = 0;
    int totalPilha = 0;
    for(size_t i = 0; i < instrucao.argumentos.size(); i++) {
        emitirArgumentoChamada(saida, instrucao.argumentos[i], totalInteiros, totalFlutuantes, totalPilha);
    }
    if(instrucao.indireta) {
        // chamada por endereço: x16(IP0, rascunho de chamada da AAPCS64, fora dos que esta arquitetura usa) recebe o endereço DEPOIS dos
        // argumentos, pois carregar os argumentos usa só x0-x5 e a pilha.
        emitirCarregarSlot(saida, "x16", instrucao.enderecoAlvo.registrador, 8);
        saida << "blr x16\n";
    } else {
        saida << "bl " << instrucao.nome << "\n";
    }
    if(instrucao.capturaResultado) {
        if(instrucao.resultadoFlutuante) {
            saida << (instrucao.resultadoLargura == 4 ? "fmov w9, s0\n" : "fmov x9, d0\n");
            emitirGravarSlot(saida, "x9", instrucao.slotDestino, instrucao.resultadoLargura);
        } else {
            emitirGravarSlot(saida, "x0", instrucao.slotDestino, instrucao.resultadoLargura);
        }
    }
    saida << "\n";
}

// nome do registrador de sistema no assembly ARM64(usado em mrs/msr). SP não passa por aqui: não é mrs/msr.
inline const char* nomeRegistradorSistemaArm64(RegistradorSistemaId id) {
    switch(id) {
        case RegistradorSistemaId::TLS: return "tpidr_el0";
        case RegistradorSistemaId::SP_EL0: return "sp_el0";
        case RegistradorSistemaId::DAIF: return "daif";
        case RegistradorSistemaId::EL_ATUAL: return "CurrentEL";
        case RegistradorSistemaId::MPIDR_EL1: return "mpidr_el1";
        case RegistradorSistemaId::VBAR_EL1: return "vbar_el1";
        case RegistradorSistemaId::SCTLR_EL1: return "sctlr_el1";
        case RegistradorSistemaId::TCR_EL1: return "tcr_el1";
        case RegistradorSistemaId::TTBR0_EL1: return "ttbr0_el1";
        case RegistradorSistemaId::TTBR1_EL1: return "ttbr1_el1";
        case RegistradorSistemaId::MAIR_EL1: return "mair_el1";
        case RegistradorSistemaId::ESR_EL1: return "esr_el1";
        case RegistradorSistemaId::FAR_EL1: return "far_el1";
        case RegistradorSistemaId::ELR_EL1: return "elr_el1";
        case RegistradorSistemaId::SPSR_EL1: return "spsr_el1";
        case RegistradorSistemaId::CNTFRQ_EL0: return "cntfrq_el0";
        case RegistradorSistemaId::CNTVCT_EL0: return "cntvct_el0";
        case RegistradorSistemaId::CNTP_CTL_EL0: return "cntp_ctl_el0";
        case RegistradorSistemaId::CNTP_TVAL_EL0: return "cntp_tval_el0";
        case RegistradorSistemaId::CNTP_CVAL_EL0: return "cntp_cval_el0";
        case RegistradorSistemaId::SP_EL1: return "sp_el1";
        case RegistradorSistemaId::HCR_EL2: return "hcr_el2";
        case RegistradorSistemaId::SPSR_EL2: return "spsr_el2";
        case RegistradorSistemaId::ELR_EL2: return "elr_el2";
        case RegistradorSistemaId::CNTV_CTL_EL0: return "cntv_ctl_el0";
        case RegistradorSistemaId::CNTV_TVAL_EL0: return "cntv_tval_el0";
        case RegistradorSistemaId::CNTV_CVAL_EL0: return "cntv_cval_el0";
        case RegistradorSistemaId::CNTHCTL_EL2: return "cnthctl_el2";
        case RegistradorSistemaId::CNTVOFF_EL2: return "cntvoff_el2";
        default: throw std::runtime_error("Arquitetura ARM64: registrador de sistema sem mapeamento");
    }
}

// emite "#ler_reg<NOME>"(mrs) ou "#escrever_reg<NOME, valor>"(msr). x9 e o rascunho. SP usa mov(sp não é registrador de sistema pro mrs/msr).
inline void ARM64::emitirRegistradorSistema(std::ostringstream& saida, const InstrucaoRegistradorSistema& instrucao) {
    // QUADRO_EXCECAO: endereço do contexto salvo por emitirSalvarContextoExcecao(x0..x30, ELR_EL1, SPSR_EL1). Fica logo acima do frame da função: sp + tamanho do frame
    if(instrucao.registrador == RegistradorSistemaId::QUADRO_EXCECAO) {
        if(instrucao.escrever) {
            throw std::runtime_error("Arquitetura ARM64: QUADRO_EXCECAO é só de leitura");
        }
        if(!funcaoAtual || !funcaoAtual->ehExcecao) {
            throw std::runtime_error("Arquitetura ARM64: QUADRO_EXCECAO só vale dentro de uma função @excecao");
        }
        // mesma conta de gerarAssembly: baseArrays + bytes dos arrays, arredondado pra 16
        long tamFrame = (baseArrays + funcaoAtual->bytesArrays + 15) & ~15L;
        emitirMovImediato(saida, "x10", tamFrame, false);
        saida << "add x9, sp, x10\n";
        emitirGravarSlot(saida, "x9", instrucao.slotDestino, 8);
        saida << "\n";
        return;
    }
    bool ehSp = instrucao.registrador == RegistradorSistemaId::SP;
    if(instrucao.escrever) {
        emitirCarregarValorEmComLargura(saida, "x9", instrucao.valor, 8);
        if(ehSp) saida << "mov sp, x9\n\n";
        else saida << "msr " << nomeRegistradorSistemaArm64(instrucao.registrador) << ", x9\n\n";
        return;
    }
    if(ehSp) saida << "mov x9, sp\n";
    else saida << "mrs x9, " << nomeRegistradorSistemaArm64(instrucao.registrador) << "\n";
    emitirGravarSlot(saida, "x9", instrucao.slotDestino, 8);
    saida << "\n";
}