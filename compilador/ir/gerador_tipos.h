// compilador/ir/gerador_tipos.h
#pragma once
#include "geradorir.h"

// as funções abaixo só consultam TABELA_TIPOS(ast.h), que é o ponto único de verdade sobre tipos: tipo novo = linha nova lá.

// largura em bytes que o proprio VALOR de um tipo ocupa, usada tanto por
// resolverBytes("bytes(tipo)") quanto pra popular ArgumentoIR.larguraBytes(decide w32/x64 e a instrução de memória usada pela arquitetura).
// car=1, int=4(32 bits), longo=8(64 bits), qualquer ponteiro=8(endereco).
inline int GeradorIR::larguraDoTipo(TipoVariavel tipo) {
    return infoTipo(tipo).largura;
}

// largura em bytes de CADA ELEMENTO apontado por um tipo ponteiro,
// usada por ArgumentoIR.larguraElemento(indexacao nome[indice]).
// Nao confundir com larguraDoTipo() acima: o PONTEIRO em si sempre
// ocupa 8 bytes(endereco de 64 bits); aqui e' a largura do que ele APONTA.
inline int GeradorIR::larguraElementoApontado(TipoVariavel tipoPonteiro) {
    if(!temElementoTipado(tipoPonteiro)) return 1;
    return infoTipo(infoTipo(tipoPonteiro).elemento).largura;
}

// sinal do VALOR de um tipo: car e bool são sem sinal(zero-estendem), todos os outros com sinal. So importa pra largura 1 e 2.
inline bool GeradorIR::tipoEhSinalizado(TipoVariavel tipo) {
    return infoTipo(tipo).sinalizado;
}

// true pra flu(32 bits) e dobro(64 bits): o valor mora nos slots como o padrao de bits do float/double.
inline bool GeradorIR::tipoEhFlutuante(TipoVariavel tipo) {
    return infoTipo(tipo).flutuante;
}

// sinal de CADA ELEMENTO apontado por um tipo ponteiro: byte*, curto*, int* e longo* com sinal; car*, bool*, flu*, dobro*, nulo* e Nome* sem.
inline bool GeradorIR::elementoEhSinalizado(TipoVariavel tipoPonteiro) {
    if(!temElementoTipado(tipoPonteiro)) return false;
    const InfoTipo& elemento = infoTipo(infoTipo(tipoPonteiro).elemento);
    return elemento.sinalizado && !elemento.flutuante;
}

inline bool GeradorIR::elementoEhFlutuante(TipoVariavel tipoPonteiro) {
    return temElementoTipado(tipoPonteiro) && infoTipo(infoTipo(tipoPonteiro).elemento).flutuante;
}

// AST e IR compartilham o mesmo enum(operadores.h): tradução é identidade.
// Mantidas as duas funções pra não tocar em todos os chamadores.
inline OperadorAritmetico GeradorIR::traduzirOperadorAritmetico(OperadorAritmetico op) {
    return op;
}

inline OperadorComparacao GeradorIR::traduzirOperadorComparacao(OperadorComparacao op) {
    return op;
}

inline ArgumentoIR GeradorIR::imediatoInt(long valor) {
    ArgumentoIR arg;
    arg.tipo = ArgumentoIR::Tipo::IMEDIATO;
    arg.imediato = valor;
    arg.larguraBytes = 4;
    return arg;
}

inline ArgumentoIR GeradorIR::referenciaSlotInt(int slot) {
    ArgumentoIR arg;
    arg.tipo = ArgumentoIR::Tipo::REGISTRADOR;
    arg.registrador = slot;
    arg.larguraBytes = 4;
    return arg;
}

// cópia independente de um ArgumentoIR. Como todos os campos são RAII(std::string),
// basta a atribuição de cópia padrão: nada de strdup.
inline ArgumentoIR GeradorIR::copiarArgumento(const ArgumentoIR& original) {
    return original;
}

inline std::string GeradorIR::gerarNomeSimbolo(const std::string& textoOriginal) {
    // gera um nome de símbolo legível a partir do conteúdo do texto,
    // ex: "Ola Mundo\n" -> "_ola_mundo_0"
    std::string base;
    for(char ch : textoOriginal) {
        unsigned char c = (unsigned char)ch;
        if(isalnum(c)) {
            base.push_back((char)tolower(c));
        } else if(c == ' ' && !base.empty() && base.back() != '_') {
            base.push_back('_');
        }
    }
    while(!base.empty() && base.back() == '_') base.pop_back();
    if(base.empty()) base = "str";
    return "_" + base + "_" + std::to_string(contadorSimbolos++);
}

// IMEDIATO que representa uma constante "final" do tipo dado(variável local final ou campo estatico final). Inteiros são truncados
// na largura do tipo(com extensão de sinal quando é com sinal); flu/dobro já chegam como padrão de bits na largura certa.
// Ler a constante não emite nada: o valor entra direto na instrução que usa.
inline ArgumentoIR GeradorIR::constanteDoTipo(long valor, TipoVariavel tipo) {
    int largura = larguraDoTipo(tipo);
    bool sinal = tipoEhSinalizado(tipo);
    if(!tipoEhFlutuante(tipo)) {
        if(largura == 1) valor = sinal ? (long)(signed char)valor : (valor & 0xFF);
        else if(largura == 2) valor = sinal ? (long)(short)valor : (valor & 0xFFFF);
        else if(largura == 4) valor = sinal ? (long)(int)valor : (valor & 0xFFFFFFFFL);
    }
    ArgumentoIR arg;
    arg.tipo = ArgumentoIR::Tipo::IMEDIATO;
    arg.imediato = valor;
    arg.larguraBytes = largura;
    arg.sinalizado = sinal;
    arg.elementoSinalizado = elementoEhSinalizado(tipo);
    arg.larguraElemento = larguraElementoApontado(tipo);
    arg.ehPonteiro = tipoEhPonteiro(tipo);
    arg.ehFlutuante = tipoEhFlutuante(tipo);
    arg.elementoFlutuante = elementoEhFlutuante(tipo);
    return arg;
}

// REGISTRADOR de um slot com todos os atributos derivados do tipo declarado.
inline ArgumentoIR GeradorIR::argumentoSlot(int slot, TipoVariavel tipo) {
    ArgumentoIR arg;
    arg.tipo = ArgumentoIR::Tipo::REGISTRADOR;
    arg.registrador = slot;
    arg.larguraBytes = larguraDoTipo(tipo);
    arg.sinalizado = tipoEhSinalizado(tipo);
    arg.elementoSinalizado = elementoEhSinalizado(tipo);
    arg.larguraElemento = larguraElementoApontado(tipo);
    arg.ehPonteiro = tipoEhPonteiro(tipo);
    arg.ehFlutuante = tipoEhFlutuante(tipo);
    arg.elementoFlutuante = elementoEhFlutuante(tipo);
    return arg;
}

// REGISTRADOR de um slot temporário que só tem largura(e talvez flutuante).
inline ArgumentoIR GeradorIR::argumentoSlotLargura(int slot, int largura, bool flutuante) {
    ArgumentoIR arg;
    arg.tipo = ArgumentoIR::Tipo::REGISTRADOR;
    arg.registrador = slot;
    arg.larguraBytes = largura;
    arg.ehFlutuante = flutuante;
    return arg;
}