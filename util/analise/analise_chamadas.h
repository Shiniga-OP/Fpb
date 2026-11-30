// util/analise/analise_chamadas.h
#pragma once
#include "../analisador.h"

// analisa os argumentos de "#chamada_sistema id, arg1, arg2, ..." SEM consumir o ';' final: usada por
// analisarChamadaSistemaCrua (comando de topo, consome o ';') e por analisarExpressaoPrimaria (chamada embutida em
// outra construção, ex: "retorne #chamada_sistema ...;", onde quem fecha com ';' é o "retorne").
inline ChamadaSistemaCrua Analisador::analisarNucleoChamadaSistema() {
    consumir(TipoToken::CHAMADA_SISTEMA, "esperado #chamada_sistema");
    ChamadaSistemaCrua chamada;
    chamada.iniciar();

    chamada.identificadores.empurrar(analisarExpressaoAditiva());
    while(verificar(TipoToken::VIRGULA)) {
        pos++;
        chamada.identificadores.empurrar(analisarExpressaoAditiva());
    }
    return chamada;
}

// analisa: #chamada_sistema id, arg1, arg2, ...; COMO COMANDO DE TOPO(consome o ';' final). Ver analisarNucleoChamadaSistema() pra
// versão sem ';', usada quando a chamada de sistema aparece embutida
// dentro de outra expressao.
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
    chamada.nomeDestino = strdup(nome.valor);
    return chamada;
}

inline ChamadaFuncao Analisador::analisarChamadaFuncao() {
    const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado chamada de função");
    ChamadaFuncao chamada;
    chamada.iniciar();
    chamada.nome = strdup(nome.valor);

    consumir(TipoToken::ABRE_PARENTESE, "esperado '(' após nome da função chamada");
    analisarArgumentos(chamada.argumentos);
    if(verificar(TipoToken::PONTO_VIRGULA)) {
        consumir(TipoToken::PONTO_VIRGULA, "esperado ';' após chamada de função");
    }
    return chamada;
}

// true se o comando/expressão atual é "nome.metodo(": identificador, '.', identificador e '('.
inline bool Analisador::ehChamadaMetodo() {
    if(pos + 3 >= (size_t)tokens.tam) return false;
    return verificar(TipoToken::IDENTIFICADOR) && tokens[pos + 1].tipo == TipoToken::PONTO && tokens[pos + 2].tipo == TipoToken::IDENTIFICADOR && tokens[pos + 3].tipo == TipoToken::ABRE_PARENTESE;
}

// analisa: nome.metodo(args); como comando. Vira uma ChamadaFuncao de nome "nome.metodo": o GeradorIR decide se "nome" é
// variável(chama Classe_metodo(nome, args)) ou o nome de uma classe(chama Classe_metodo(args), método estático).
inline ChamadaFuncao Analisador::analisarChamadaMetodo() {
    const Token& base = consumir(TipoToken::IDENTIFICADOR, "esperado nome da variável ou da classe");
    std::string nomeCompleto = base.valor;
    consumir(TipoToken::PONTO, "esperado '.' após o nome");
    const Token& metodo = consumir(TipoToken::IDENTIFICADOR, "esperado nome do método após '.'");
    nomeCompleto = nomeCompleto + "." + metodo.valor;
    ChamadaFuncao chamada;
    chamada.iniciar();
    chamada.nome = strdup(nomeCompleto.c_str());
    consumir(TipoToken::ABRE_PARENTESE, "esperado '(' após nome do método");
    analisarArgumentos(chamada.argumentos);
    if(verificar(TipoToken::PONTO_VIRGULA)) {
        consumir(TipoToken::PONTO_VIRGULA, "esperado ';' após chamada de método");
    }
    return chamada;
}

// lê "a, b, c)" a partir do que vem depois do '(' (já consumido por quem chama) e consome o ')'. Cada argumento vai pra "destino".
inline void Analisador::analisarArgumentos(Vetor<Expressao>& destino) {
    while(!verificar(TipoToken::FECHA_PARENTESE)) {
        destino.empurrar(analisarExpressaoAditiva());
        if(verificar(TipoToken::VIRGULA)) pos++;
    }
    consumir(TipoToken::FECHA_PARENTESE, "esperado ')' após argumentos");
}

// analisa "nome(arg1, arg2, ...)" como expressao(nao consome ';': quem
// chamou a expressao decide o que vem depois). Usado em declaracao,
// reatribuicao, retorne, condicao de "se"/"enquanto" e operandos de "+"/"-"".
inline Expressao Analisador::analisarChamadaFuncaoComoExpressao() {
    const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado nome da função chamada");
    Expressao e;
    e.tipo = Expressao::Tipo::CHAMADA_FUNCAO;
    e.valor = nullptr;
    e.nomeFuncao = strdup(nome.valor);
    e.argumentosFuncao = new Vetor<Expressao>();
    e.argumentosFuncao->iniciar();

    consumir(TipoToken::ABRE_PARENTESE, "esperado '(' após nome da função chamada");
    analisarArgumentos(*e.argumentosFuncao);
    return e;
}

// analisa "nome.metodo(args)" como expressao: CHAMADA_FUNCAO de nome "nome.metodo"(ver analisarChamadaMetodo).
inline Expressao Analisador::analisarChamadaMetodoComoExpressao() {
    const Token& base = consumir(TipoToken::IDENTIFICADOR, "esperado nome da variável ou da classe");
    std::string nomeCompleto = base.valor;
    consumir(TipoToken::PONTO, "esperado '.' após o nome");
    const Token& metodo = consumir(TipoToken::IDENTIFICADOR, "esperado nome do método após '.'");
    nomeCompleto = nomeCompleto + "." + metodo.valor;
    Expressao e;
    e.tipo = Expressao::Tipo::CHAMADA_FUNCAO;
    e.valor = nullptr;
    e.nomeFuncao = strdup(nomeCompleto.c_str());
    e.argumentosFuncao = new Vetor<Expressao>();
    e.argumentosFuncao->iniciar();
    consumir(TipoToken::ABRE_PARENTESE, "esperado '(' após nome do método");
    analisarArgumentos(*e.argumentosFuncao);
    return e;
}