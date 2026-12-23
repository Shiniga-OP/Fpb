// compilador/otimi/otimizador.h
#pragma once
#include <memory>
#include <vector>
#include <iostream>
#include "otimizacao.h"
#include "../ir/alocadorreg.h"

// gerenciador de otimizações: roda as registradas, função por função, até nenhuma alterar mais(ou maxPassadas).
// Roda DEPOIS do GeradorIR::gerar e ANTES da arquitetura gerar o assembly.
struct Otimizador {
    std::vector<std::unique_ptr<Otimizacao>> otimizacoes;
    int nivel = 0; // 0 = desligado
    bool verboso = false; // imprime no stderr o que cada otimização alterou
    int maxPassadas = 8;

    void registrar(std::unique_ptr<Otimizacao> otimizacao) {
        otimizacoes.push_back(std::move(otimizacao));
    }

    void executar(ProgramaIR& programa) {
        if(nivel <= 0) return;
        for(size_t i = 0; i < programa.funcoes.size(); i++) otimizarFuncao(programa.funcoes[i]);
    }

private:
    void otimizarFuncao(FuncaoIR& funcao) {
        bool alterou = false;
        for(int passada = 0; passada < maxPassadas; passada++) {
            bool mudou = false;
            for(auto& otimizacao : otimizacoes) {
                if(otimizacao->nivelMinimo() > nivel) continue;
                if(!otimizacao->executar(funcao)) continue;
                mudou = true;
                if(verboso) std::cerr << "[otimi] " << otimizacao->nome() << " alterou " << (!funcao.nome.empty() ? funcao.nome : "?") << " (passada " << passada + 1 << ")\n";
            }
            if(!mudou) break;
            alterou = true;
        }
        // a alocação de registradores foi feita pelo GeradorIR em cima da IR antiga: refaz em cima da nova
        if(alterou) {
            funcao.registradorDoSlot.clear();
            alocarRegistradores(funcao);
        }
    }
};