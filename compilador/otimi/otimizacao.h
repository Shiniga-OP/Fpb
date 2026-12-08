// compilador/otimi/otimizacao.h
#pragma once
#include <vector>
#include "../ir/ir.h"

// interface de uma otimização sobre a IR. Cada otimização é uma classe própria, num arquivo próprio dentro de otimi/.
// Para criar uma nova: herde de Otimizacao, implemente nome()/executar() e registre em otimi/registro.h.
struct Otimizacao {
    virtual ~Otimizacao() {}
    virtual const char* nome() const = 0;
    // menor nível de otimização(-O<n>) em que esta otimização roda
    virtual int nivelMinimo() const { return 1; }
    // otimiza UMA função. Devolve true se alterou algo(o gerenciador repete as passadas até ninguém alterar mais).
    // Não pode mudar totalSlots nem a numeração dos slots: o gerenciador só reexecuta o alocador de registradores depois.
    virtual bool executar(FuncaoIR& funcao) = 0;
};

// chama fn(comando) pra cada comando do bloco e dos blocos aninhados(SE: então/senão; ENQUANTO: comandosCondicao/corpo/passo), na ordem de emissão.
// fn recebe o comando por referência não-const: pode alterá-lo no lugar.
template<typename F>
inline void paraCadaComando(std::vector<ComandoIR>& bloco, F&& fn) {
    for(size_t i = 0; i < bloco.size(); i++) {
        ComandoIR& c = bloco[i];
        fn(c);
        if(c.tipo == ComandoIR::Tipo::SE) {
            paraCadaComando(c.instrucaoSe.entao, fn);
            if(c.instrucaoSe.temSenao) paraCadaComando(c.instrucaoSe.senaoCorpo, fn);
        } else if(c.tipo == ComandoIR::Tipo::ENQUANTO) {
            paraCadaComando(c.instrucaoEnquanto.comandosCondicao, fn);
            paraCadaComando(c.instrucaoEnquanto.corpo, fn);
            paraCadaComando(c.instrucaoEnquanto.passo, fn);
        }
    }
}