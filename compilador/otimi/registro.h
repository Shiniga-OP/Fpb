// compilador/otimi/registro.h
#pragma once
#include "otimizador.h"
#include "dobra_const.h"
#include "propaga_const.h"
#include "dobra_se.h"

// registro das otimizações disponíveis. Para adicionar uma nova, basta incluir o leitor dela e adicionar uma linha aqui.
inline void registrarOtimizacoes(Otimizador& otimizador) {
    otimizador.registrar(std::make_unique<DobraConstantes>());
    otimizador.registrar(std::make_unique<PropagaConstantes>());
    otimizador.registrar(std::make_unique<DobraSe>());
}