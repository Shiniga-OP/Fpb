// compilador/analise/analise_chamadas.h
#pragma once
#include "analisador.h"

// analisa os argumentos de "#chamada_sistema id, arg1, arg2, ..." SEM consumir o ';' final: usada por
// analisarChamadaSistemaCrua (comando de topo, consome o ';') e por analisarPrimariaSemPosfixo (chamada embutida em
// outra construção, ex: "retorne #chamada_sistema ...;", onde quem fecha com ';' é o "retorne").
inline ChamadaSistemaCrua Analisador::analisarNucleoChamadaSistema() {
    consumir(TipoToken::CHAMADA_SISTEMA, "esperado #chamada_sistema");
    ChamadaSistemaCrua chamada;

    chamada.identificadores.push_back(analisarExpressaoAditiva());
    while(verificar(TipoToken::VIRGULA)) {
        pos++;
        chamada.identificadores.push_back(analisarExpressaoAditiva());
    }
    return chamada;
}

// analisa: #chamada_sistema id, arg1, arg2, ...; COMO COMANDO DE TOPO(consome o ';' final). Ver analisarNucleoChamadaSistema() pra
// versão sem ';', usada quando a chamada de sistema aparece embutida dentro de outra expressao.
inline ChamadaSistemaCrua Analisador::analisarChamadaSistemaCrua() {
    ChamadaSistemaCrua chamada = analisarNucleoChamadaSistema();
    consumir(TipoToken::PONTO_VIRGULA, "esperado ';' após #chamada_sistema");
    return chamada;
}

// analisa: nome = #chamada_sistema id, arg1, arg2, ...;
// captura o valor devolvido em x0(apos o "svc") na variavel "nome", ja declarada antes. Usada por chamadas de sistema que retornam
// um valor de verdade, ex: o ponteiro alocado por mmap. Mesma gramatica de argumentos de analisarChamadaSistemaCrua, so com o destino na frente.
inline ChamadaSistemaCrua Analisador::analisarChamadaSistemaComDestino() {
    const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado nome da variável de destino");
    consumir(TipoToken::IGUAL, "esperado '=' antes de #chamada_sistema");
    ChamadaSistemaCrua chamada = analisarChamadaSistemaCrua();
    chamada.temDestino = true;
    chamada.nomeDestino = nome.valor;
    return chamada;
}

inline ChamadaFuncao Analisador::analisarChamadaFuncao() {
    const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado chamada de função");
    ChamadaFuncao chamada;
    chamada.nome = nome.valor;

    consumir(TipoToken::ABRE_PARENTESE, "esperado '(' após nome da função chamada");
    analisarArgumentos(chamada.argumentos);
    pularPontoVirgula();
    return chamada;
}

// true se o comando/expressão atual é "nome.metodo(": identificador, '.', identificador e '('.
inline bool Analisador::ehChamadaMetodo() {
    return verificar(TipoToken::IDENTIFICADOR) && tipoEm(1) == TipoToken::PONTO && tipoEm(2) == TipoToken::IDENTIFICADOR && tipoEm(3) == TipoToken::ABRE_PARENTESE;
}

// lê "nome.metodo" e devolve o texto inteiro.
inline std::string Analisador::lerNomeMetodo() {
    const Token& base = consumir(TipoToken::IDENTIFICADOR, "esperado nome da variável ou da classe");
    std::string nomeCompleto = base.valor;
    consumir(TipoToken::PONTO, "esperado '.' após o nome");
    const Token& metodo = consumir(TipoToken::IDENTIFICADOR, "esperado nome do método após '.'");
    return nomeCompleto + "." + metodo.valor;
}

// analisa: nome.metodo(args); como comando. Vira uma ChamadaFuncao de nome "nome.metodo": o GeradorIR decide se "nome" é
// variável(chama Classe_metodo(nome, args)) ou o nome de uma classe(chama Classe_metodo(args), método estático).
inline ChamadaFuncao Analisador::analisarChamadaMetodo() {
    ChamadaFuncao chamada;
    chamada.nome = lerNomeMetodo();
    consumir(TipoToken::ABRE_PARENTESE, "esperado '(' após nome do método");
    analisarArgumentos(chamada.argumentos);
    // encadeamento em comando: a.m1(x).m2(y) vira ".m2" com a chamada anterior como receptor(argumentos[0]).
    // Em expressão, quem encadeia é continuarCadeia(analise_primarias.h).
    while(verificar(TipoToken::PONTO) && tipoEm(1) == TipoToken::IDENTIFICADOR && tipoEm(2) == TipoToken::ABRE_PARENTESE) {
        Expressao receptor = montarComArgumentos(Expressao::Tipo::CHAMADA_FUNCAO, chamada.nome.c_str());
        receptor.argumentosFuncao = chamada.argumentos;
        pos++; // '.'
        const Token& metodo = consumir(TipoToken::IDENTIFICADOR, "esperado nome do método após '.'");
        consumir(TipoToken::ABRE_PARENTESE, "esperado '(' após nome do método");
        ChamadaFuncao proxima;
        proxima.nome = "." + metodo.valor;
        proxima.argumentos.push_back(receptor);
        analisarArgumentos(proxima.argumentos);
        chamada = std::move(proxima);
    }
    pularPontoVirgula();
    return chamada;
}

// lê "a, b, c)" a partir do que vem depois do '(' (já consumido por quem chama) e consome o ')'. Cada argumento vai pra "destino".
inline void Analisador::analisarArgumentos(std::vector<Expressao>& destino) {
    while(!verificar(TipoToken::FECHA_PARENTESE)) {
        destino.push_back(analisarExpressaoAditiva());
        if(verificar(TipoToken::VIRGULA)) pos++;
    }
    consumir(TipoToken::FECHA_PARENTESE, "esperado ')' após argumentos");
}

// analisa "nome(arg1, arg2, ...)" como expressao(nao consome ';': quem chamou a expressao decide o que vem depois).
// Usado em declaracao, reatribuicao, retorne, condicao de "se"/"enquanto" e operandos de "+"/"-".
inline Expressao Analisador::analisarChamadaFuncaoComoExpressao() {
    const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado nome da função chamada");
    Expressao e = montarComArgumentos(Expressao::Tipo::CHAMADA_FUNCAO, nome.valor.c_str());
    consumir(TipoToken::ABRE_PARENTESE, "esperado '(' após nome da função chamada");
    analisarArgumentos(e.argumentosFuncao);
    return e;
}

// analisa "nome.metodo(args)" como expressao: CHAMADA_FUNCAO de nome "nome.metodo"(ver analisarChamadaMetodo).
inline Expressao Analisador::analisarChamadaMetodoComoExpressao() {
    Expressao e = montarComArgumentos(Expressao::Tipo::CHAMADA_FUNCAO, lerNomeMetodo().c_str());
    consumir(TipoToken::ABRE_PARENTESE, "esperado '(' após nome do método");
    analisarArgumentos(e.argumentosFuncao);
    return e;
}