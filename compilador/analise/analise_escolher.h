// compilador/analise/analise_escolher.h
#pragma once
#include "analisador.h"

// "escolher(valor) { caso a, b: ... caso c: ... senao: ... }": sem queda implícita entre casos.
inline ComandoEscolher Analisador::analisarEscolher() {
    pos++; // 'escolher'
    ComandoEscolher escolher;
    consumir(TipoToken::ABRE_PARENTESE, "esperado '(' depois de 'escolher'");
    escolher.valor = analisarExpressaoAditiva();
    consumir(TipoToken::FECHA_PARENTESE, "esperado ')' depois do valor do 'escolher'");
    consumir(TipoToken::ABRE_CHAVE, "esperado '{' para abrir o 'escolher'");
    while(!verificar(TipoToken::FECHA_CHAVE) && !verificar(TipoToken::FIM_ARQUIVO)) {
        if(verificar(TipoToken::CASO)) {
            pos++;
            CasoEscolher caso;
            caso.valores.push_back(analisarExpressaoSemTernario());
            while(verificar(TipoToken::VIRGULA)) {
                pos++;
                caso.valores.push_back(analisarExpressaoSemTernario());
            }
            consumir(TipoToken::DOIS_PONTOS, "esperado ':' depois dos valores do 'caso'");
            analisarCorpoEscolher(caso.corpo);
            escolher.casos.push_back(std::move(caso));
        } else if(verificar(TipoToken::SENAO)) {
            if(escolher.temPadrao) erro("o 'escolher' só pode ter um 'senao'");
            pos++;
            consumir(TipoToken::DOIS_PONTOS, "esperado ':' depois do 'senao'");
            escolher.temPadrao = true;
            analisarCorpoEscolher(escolher.padrao);
        } else {
            erro("esperado 'caso' ou 'senao' dentro do 'escolher'");
        }
    }
    consumir(TipoToken::FECHA_CHAVE, "esperado '}' para fechar o 'escolher'");
    return escolher;
}

inline void Analisador::analisarCorpoEscolher(std::vector<Comando>& corpo) {
    while(!verificar(TipoToken::CASO) && !verificar(TipoToken::SENAO) && !verificar(TipoToken::FECHA_CHAVE) && !verificar(TipoToken::FIM_ARQUIVO)) {
        analisarComandoSeguro(corpo);
    }
}