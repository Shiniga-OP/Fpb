// compilador/ir/gerador_nomes.h
#pragma once
#include "geradorir.h"

// nome do espaço(classe) de id "idEspaco".
inline const std::string& GeradorIR::nomeDoEspaco(int idEspaco) {
    return espacos.declaracoes[idEspaco]->nome;
}

// nome da função construtora da classe: "Nome_.criar".
inline std::string GeradorIR::nomeCriar(int idEspaco) {
    return nomeDoEspaco(idEspaco) + "_.criar";
}

// nome da função destrutora da classe: "Nome_.liberar".
inline std::string GeradorIR::nomeLiberar(int idEspaco) {
    return nomeDoEspaco(idEspaco) + "_.liberar";
}