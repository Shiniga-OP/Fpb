// compilador/ir/imediatos.h
#pragma once
#include <limits.h>
#include <string.h>
#include "ir.h"

// contas com IMEDIATO feitas em tempo de compilação: usadas pelo GeradorIR e pelas otimizações.

// inteiro(não flutuante, não ponteiro, não temporário) já conhecido
inline bool ehImediatoInteiro(const ArgumentoIR& a) {
    return a.tipo == ArgumentoIR::Tipo::IMEDIATO && !a.ehFlutuante && !a.ehPonteiro && !a.ehTemporario;
}

// os dois lados são imediatos inteiros de 4 ou 8 bytes, com a mesma largura: o único caso que as otimizações dobram
inline bool ehParImediatoInteiro(const ArgumentoIR& a, const ArgumentoIR& b) {
    if(!ehImediatoInteiro(a) || !ehImediatoInteiro(b)) return false;
    return a.larguraBytes == b.larguraBytes && (a.larguraBytes == 4 || a.larguraBytes == 8);
}

// trunca "valor" na largura e no sinal do tipo, como a gravação no slot faria. Flutuante já vem como padrão de bits: fica como está.
inline long truncarImediato(long valor, int largura, bool sinalizado, bool flutuante) {
    if(flutuante) return valor;
    if(largura == 1) return sinalizado ? (long)(signed char)valor : (valor & 0xFF);
    if(largura == 2) return sinalizado ? (long)(short)valor : (valor & 0xFFFF);
    if(largura == 4) return sinalizado ? (long)(int)valor : (valor & 0xFFFFFFFFL);
    return valor;
}

// calcula "esq OP dir" em tempo de compilação quando os dois lados são IMEDIATO...
inline bool dobrarConstantes(OperadorAritmetico op, const ArgumentoIR& esq, const ArgumentoIR& dir, ArgumentoIR& resultado) {
    if(esq.tipo != ArgumentoIR::Tipo::IMEDIATO || dir.tipo != ArgumentoIR::Tipo::IMEDIATO) return false;
    if(esq.ehPonteiro || dir.ehPonteiro) return false;
    if(esq.ehFlutuante != dir.ehFlutuante) return false;
    ArgumentoIR r;
    r.tipo = ArgumentoIR::Tipo::IMEDIATO;
    if(esq.ehFlutuante) {
        if(esq.larguraBytes != dir.larguraBytes) return false;
        double a, b;
        if(esq.larguraBytes == 4) {
            unsigned int bitsA = (unsigned int)esq.imediato;
            unsigned int bitsB = (unsigned int)dir.imediato;
            float fa, fb;
            memcpy(&fa, &bitsA, 4);
            memcpy(&fb, &bitsB, 4);
            a = fa;
            b = fb;
        } else {
            memcpy(&a, &esq.imediato, 8);
            memcpy(&b, &dir.imediato, 8);
        }
        double c;
        if(op == OperadorAritmetico::SOMA) c = a + b;
        else if(op == OperadorAritmetico::SUBTRACAO) c = a - b;
        else if(op == OperadorAritmetico::MULTIPLICACAO) c = a * b;
        else if(op == OperadorAritmetico::DIVISAO) c = a / b;
        else return false;
        if(esq.larguraBytes == 4) {
            float f = (float)c;
            unsigned int bits;
            memcpy(&bits, &f, 4);
            r.imediato = (long)bits;
        } else {
            memcpy(&r.imediato, &c, 8);
        }
        r.larguraBytes = esq.larguraBytes;
        r.ehFlutuante = true;
        resultado = r;
        return true;
    }
    long a = esq.imediato;
    long b = dir.imediato;
    bool deslocamento = op == OperadorAritmetico::DESL_ESQ || op == OperadorAritmetico::DESL_DIR;
    int largura = deslocamento ? esq.larguraBytes : (esq.larguraBytes > dir.larguraBytes ? esq.larguraBytes : dir.larguraBytes);
    if(largura < 4) largura = 4;
    if(largura == 4) {
        a = (long)(int)a;
        if(!deslocamento) b = (long)(int)b;
    }
    long c;
    switch(op) {
        case OperadorAritmetico::SOMA: c = (long)((unsigned long)a + (unsigned long)b); break;
        case OperadorAritmetico::SUBTRACAO: c = (long)((unsigned long)a - (unsigned long)b); break;
        case OperadorAritmetico::MULTIPLICACAO: c = (long)((unsigned long)a * (unsigned long)b); break;
        case OperadorAritmetico::DIVISAO:
            if(b == 0 || (b == -1 && a == LONG_MIN)) return false;
            c = a / b;
            break;
        case OperadorAritmetico::MODULO:
            if(b == 0 || (b == -1 && a == LONG_MIN)) return false;
            c = a % b;
            break;
        case OperadorAritmetico::E_BIT: c = a & b; break;
        case OperadorAritmetico::OU_BIT: c = a | b; break;
        case OperadorAritmetico::XOU: c = a ^ b; break;
        case OperadorAritmetico::DESL_ESQ:
            if(b < 0 || b >= largura * 8) return false;
            c = (long)((unsigned long)a << b);
            break;
        case OperadorAritmetico::DESL_DIR:
            if(b < 0 || b >= largura * 8) return false;
            if(esq.sinalizado) c = a >> b;
            else c = (largura == 4) ? (long)((unsigned int)a >> b) : (long)((unsigned long)a >> b);
            break;
        default: return false;
    }
    if(largura == 4) c = (long)(int)c;
    r.imediato = c;
    r.larguraBytes = largura;
    resultado = r;
    return true;
}

inline long inteiroDoImediato(const ArgumentoIR& a) {
    return a.larguraBytes == 4 ? (long)(int)a.imediato : a.imediato;
}

inline double realDoImediato(const ArgumentoIR& a) {
    if(!a.ehFlutuante) return (double)inteiroDoImediato(a);
    if(a.larguraBytes == 4) {
        unsigned int bits = (unsigned int)a.imediato;
        float f;
        memcpy(&f, &bits, 4);
        return f;
    }
    double d;
    memcpy(&d, &a.imediato, 8);
    return d;
}

inline bool compararImediatos(OperadorComparacao op, const ArgumentoIR& esq, const ArgumentoIR& dir, bool& resultado) {
    if(esq.tipo != ArgumentoIR::Tipo::IMEDIATO || dir.tipo != ArgumentoIR::Tipo::IMEDIATO) return false;
    if(esq.ehPonteiro || dir.ehPonteiro) return false;
    int ordem;
    if(esq.ehFlutuante || dir.ehFlutuante) {
        double a = realDoImediato(esq);
        double b = realDoImediato(dir);
        if(a != a || b != b) return false;
        ordem = a < b ? -1 : (a > b ? 1 : 0);
    } else {
        long a = inteiroDoImediato(esq);
        long b = inteiroDoImediato(dir);
        ordem = a < b ? -1 : (a > b ? 1 : 0);
    }
    if(op == OperadorComparacao::IGUAL) resultado = ordem == 0;
    else if(op == OperadorComparacao::DIFERENTE) resultado = ordem != 0;
    else if(op == OperadorComparacao::MAIOR) resultado = ordem > 0;
    else if(op == OperadorComparacao::MENOR) resultado = ordem < 0;
    else if(op == OperadorComparacao::MAIOR_IGUAL) resultado = ordem >= 0;
    else resultado = ordem <= 0;
    return true;
}