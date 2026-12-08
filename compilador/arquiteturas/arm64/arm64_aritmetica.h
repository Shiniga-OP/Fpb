// compilador/arquiteturas/arm64/arm64_aritmetica.h
#pragma once
#include "arm64.h"

// carrega os dois lados flutuantes(já do mesmo tipo) em x9/x10 e passa pra v16/v17(d ou s, pela largura de "esq"): rascunho de operação e de comparação.
inline void ARM64::emitirCarregarFlutuantes(std::ostringstream& saida, const ArgumentoIR& esq, const ArgumentoIR& dir) {
    bool dobro = esq.larguraBytes == 8;
    const char* prefixo = dobro ? "d" : "s";
    emitirCarregarValorEm(saida, "x9", esq);
    emitirCarregarValorEm(saida, "x10", dir);
    saida << "fmov " << prefixo << "16, " << (dobro ? "x9" : "w9") << "\n";
    saida << "fmov " << prefixo << "17, " << (dobro ? "x10" : "w10") << "\n";
}

// mnemônico das operações da forma "op rd, rn, rm"; nullptr pras que têm tratamento próprio(MODULO, DESL_DIR).
inline const char* mnemonicoAritmetico(OperadorAritmetico operador, bool flutuante) {
    switch(operador) {
        case OperadorAritmetico::SOMA: return flutuante ? "fadd" : "add";
        case OperadorAritmetico::SUBTRACAO: return flutuante ? "fsub" : "sub";
        case OperadorAritmetico::MULTIPLICACAO: return flutuante ? "fmul" : "mul";
        case OperadorAritmetico::DIVISAO: return flutuante ? "fdiv" : "sdiv";
        case OperadorAritmetico::E_BIT: return "and";
        case OperadorAritmetico::OU_BIT: return "orr";
        case OperadorAritmetico::XOU: return "eor";
        case OperadorAritmetico::DESL_ESQ: return "lsl";
        default: return nullptr;
    }
}

// emite "slot = esquerda OP direita": carrega os operandos em x9/x10(rascunho documentado em arm64.h), calcula em x9 e grava no slot de 16 bytes do destino.
// DIVISAO e MODULO checam o divisor antes de "sdiv"(o ARM64 não gera exceção: sdiv por zero devolve 0 em silêncio) e abortam com sair(1) se for zero.
inline void ARM64::emitirOperacaoAritmetica(std::ostringstream& saida, const InstrucaoOperacaoAritmetica& instrucao) {
    OperadorAritmetico operador = instrucao.operador;
    if(instrucao.esquerda.ehFlutuante) {
        // os dois lados já foram promovidos pro mesmo tipo no gerador. v16/v17 são caller-saved e fora do que esta arquitetura usa.
        bool dobro = instrucao.esquerda.larguraBytes == 8;
        const char* prefixo = dobro ? "d" : "s";
        emitirCarregarFlutuantes(saida, instrucao.esquerda, instrucao.direita);
        const char* mnemonico = mnemonicoAritmetico(operador, true);
        if(!mnemonico) mnemonico = "fadd";
        saida << mnemonico << " " << prefixo << "16, " << prefixo << "16, " << prefixo << "17\n";
        saida << "fmov " << (dobro ? "x9" : "w9") << ", " << prefixo << "16\n";
        emitirGravarSlot(saida, "x9", instrucao.slotDestino, dobro ? 8 : 4);
        return;
    }
    // promoção: usa a MAIOR largura entre os operandos(deslocamento usa só a da esquerda); 1 e 2 bytes viram int. Opera em w(<=4) ou x(8).
    bool ehDeslocamento = operador == OperadorAritmetico::DESL_ESQ || operador == OperadorAritmetico::DESL_DIR;
    int largura = ehDeslocamento ? instrucao.esquerda.larguraBytes : ((instrucao.esquerda.larguraBytes > instrucao.direita.larguraBytes) ? instrucao.esquerda.larguraBytes : instrucao.direita.larguraBytes);
    if(largura < 4) largura = 4;
    bool usaW = (largura <= 4);
    const char* r9 = usaW ? "w9" : "x9";
    const char* r10 = usaW ? "w10" : "x10";
    emitirCarregarValorEmComLargura(saida, "x9", instrucao.esquerda, largura);
    emitirCarregarValorEmComLargura(saida, "x10", instrucao.direita, largura);
    if(operador == OperadorAritmetico::MODULO) {
        // resto = dividendo - (dividendo/divisor)*divisor. x11 guarda o dividendo(rascunho caller-saved, fora do pool) enquanto x9 vira o quociente.
        // MSUB Xd,Xn,Xm,Xa calcula Xd = Xa - Xn*Xm.
        emitirChecagemDivisorZero(saida);
        saida << "mov x11, x9\n";
        saida << "sdiv " << r9 << ", " << r9 << ", " << r10 << "\n";
        saida << "msub " << r9 << ", " << r9 << ", " << r10 << ", " << (usaW ? "w11" : "x11") << "\n";
    } else {
        if(operador == OperadorAritmetico::DIVISAO) emitirChecagemDivisorZero(saida);
        // deslocamento à direita: esquerda com sinal(int, byte, curto) é aritmético(asr); sem sinal(car, bool) é lógico(lsr)
        const char* mnemonico = operador == OperadorAritmetico::DESL_DIR ? (instrucao.esquerda.sinalizado ? "asr" : "lsr") : mnemonicoAritmetico(operador, false);
        saida << mnemonico << " " << r9 << ", " << r9 << ", " << r10 << "\n";
    }
    emitirGravarSlot(saida, "x9", instrucao.slotDestino, largura);
}

// emite a checagem "se x10(divisor) == 0, aborta o processo": usada por
// DIVISAO e MODULO antes de qualquer "sdiv". Usa um rotulo unico por
// chamada(mesmo padrao de emitirSe/emitirEnquanto) pra nao
// colidir quando o programa tem mais de uma divisao/modulo. O código de
// saída 1 segue a convenção Unix de "erro genérico"(0 == sucesso).
inline void ARM64::emitirChecagemDivisorZero(std::ostringstream& saida) {
    int idRotulo = contadorRotulos++;
    std::string rotuloContinua = "_divisor_ok_" + std::to_string(idRotulo);
    saida << "cbnz x10, " << rotuloContinua << "\n";
    saida << "mov x0, 1\n"; // codigo de saida: erro(divisao por zero)
    saida << "mov x8, " << numSistema(ChamadaSistemaId::SAIR_GRUPO) << "\n";
    saida << "svc 0\n";
    saida << rotuloContinua << ":\n";
}

// emite "slot = (tipo destino)origem" entre inteiro e flutuante: scvtf(int -> flu/dobro), fcvtzs(flu/dobro -> int, trunca pra zero) e fcvt(flu <-> dobro).
inline void ARM64::emitirConversaoNumerica(std::ostringstream& saida, const InstrucaoConversaoNumerica& instrucao) {
    const ArgumentoIR& origem = instrucao.origem;
    int largura = instrucao.larguraDestino;
    if(instrucao.destinoFlutuante) {
        const char* destino = largura == 4 ? "s16" : "d16";
        if(origem.ehFlutuante) {
            bool origemFlu = origem.larguraBytes == 4;
            emitirCarregarValorEm(saida, "x9", origem);
            saida << (origemFlu ? "fmov s17, w9\n" : "fmov d17, x9\n");
            saida << "fcvt " << destino << ", " << (origemFlu ? "s17" : "d17") << "\n";
        } else {
            emitirCarregarValorEmComLargura(saida, "x9", origem, 8);
            saida << "scvtf " << destino << ", x9\n";
        }
        saida << (largura == 4 ? "fmov w9, s16\n" : "fmov x9, d16\n");
    } else {
        bool origemFlu = origem.larguraBytes == 4;
        emitirCarregarValorEm(saida, "x9", origem);
        saida << (origemFlu ? "fmov s16, w9\n" : "fmov d16, x9\n");
        saida << "fcvtzs " << (largura == 8 ? "x9" : "w9") << ", " << (origemFlu ? "s16" : "d16") << "\n";
    }
    emitirGravarSlot(saida, "x9", instrucao.slotDestino, largura);
}