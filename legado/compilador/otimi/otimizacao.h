// compilador/otimi/otimizacao.h
#pragma once
#include <vector>
#include "../ir/ir.h"
#include "../ir/imediatos.h"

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
// fn recebe o comando por referência(não-const se "bloco" não é const): pode alterá-lo no lugar.
template<typename B, typename F>
inline void paraCadaComando(B& bloco, F&& fn) {
    for(size_t i = 0; i < bloco.size(); i++) {
        auto& c = bloco[i];
        fn(c);
        paraCadaFilho(c, [&](auto& filho) { paraCadaComando(filho, fn); });
    }
}