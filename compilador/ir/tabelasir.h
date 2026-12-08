// compilador/ir/tabelasir.h
#pragma once
#include <string>
#include <vector>
#include "../entrada/config.h"
#include "../entrada/ast.h"
#include "ir.h"

// índice de "nome" em "nomes", ou -1 se não existir.
inline int buscarNome(const std::vector<std::string>& nomes, const std::string& nome) {
    for(size_t i = 0; i < nomes.size(); i++) {
        if(nomes[i] == nome) return (int)i;
    }
    return -1;
}

// mesmo que buscarNome, mas varre de trás pra frente: devolve a ocorrência mais recente.
inline int buscarUltimoNome(const std::vector<std::string>& nomes, const std::string& nome) {
    for(int i = (int)nomes.size() - 1; i >= 0; i--) {
        if(nomes[i] == nome) return i;
    }
    return -1;
}

// tabela simples nome->total de parâmetros de funcoes de usuario(definidas com corpo normal, não #chamada_sistema). busca linear, mesmo raciocínio 
// das outras tabelas deste arquivo: poucas funções por programa.
struct TabelaFuncoesUsuario {
    std::vector<std::string> nomes;
    std::vector<int> totaisParametros;
    std::vector<TipoRetorno> tiposRetorno;
    std::vector<bool> variadicas; // paralelo a nomes: true se o último parâmetro é "longo... nome"(totaisParametros conta ele)

    void definir(const std::string& nome, int totalParametros, TipoRetorno tipoRetorno, bool ehVariadica = false) {
        nomes.push_back(nome);
        totaisParametros.push_back(totalParametros);
        tiposRetorno.push_back(tipoRetorno);
        variadicas.push_back(ehVariadica);
    }
    bool ehVariadica(const std::string& nome) const {
        int i = buscarNome(nomes, nome);
        return i >= 0 && variadicas[i];
    }
    
    bool buscar(const std::string& nome, int* saida) const {
        int i = buscarNome(nomes, nome);
        if(i < 0) return false;
        *saida = totaisParametros[i];
        return true;
    }
    // retorna true e preenche *saida com o tipo de retorno se encontrar; false caso contrario.
    bool buscarTipoRetorno(const std::string& nome, TipoRetorno* saida) const {
        int i = buscarNome(nomes, nome);
        if(i < 0) return false;
        *saida = tiposRetorno[i];
        return true;
    }
};

// tabela simples nome->declaracao completa(AST) de funcao de usuario,
// incluindo as vindas de bibliotecas incluidas via #incluir. Usada pelo
// "tree shaking": guarda o corpo pra poder gerar FuncaoIR sob demanda, so
// pras funções de fato alcancaveis a partir do programa principal.
struct TabelaCorposFuncoesUsuario {
    std::vector<std::string> nomes;
    std::vector<const DeclaracaoFuncao*> corpos; // não possuí: dono é quem chamou definir()

    void definir(const std::string& nome, const DeclaracaoFuncao* corpo) {
        nomes.push_back(nome);
        corpos.push_back(corpo);
    }
    
    bool buscar(const std::string& nome, const DeclaracaoFuncao** saida) const {
        int i = buscarNome(nomes, nome);
        if(i < 0) return false;
        *saida = corpos[i];
        return true;
    }
};

// tabela simples nome->ArgumentoIR de variaveis locais de uma funcao. busca
// linear, mesmo raciocínio das outras tabelas deste arquivo: poucas variáveis por
// funcao, entao O(n) nao pesa aqui. Guarda o ArgumentoIR ja resolvido(imediato ou simbolo de texto) pra reusar na hora de montar o #chamada_sistema,
// alem do slot(índice de 16 bytes no frame) onde a variavel mora: e nesse
// slot que uma reatribuição futura escreve.
struct TabelaVariaveisLocais {
    std::vector<std::string> nomes;
    std::vector<ArgumentoIR> valores;
    std::vector<int> slots;
    int proximoSlot = 0; // parâmetros ocupam 0..totalParametros-1; variáveis continuam daqui

    void iniciar(int totalParametros) {
        nomes.clear();
        valores.clear();
        slots.clear();
        proximoSlot = totalParametros;
    }
    // usado pros parâmetros(0..totalParametros-1): slot == ind índice do próprio parâmetro.
    void definirComSlot(const std::string& nome, ArgumentoIR valor, int slot) {
        nomes.push_back(nome);
        valores.push_back(valor);
        slots.push_back(slot);
    }
    // escopo de bloco("se"/"senao"/"enquanto"/"por"): abrirEscopo() devolve uma marca, e
    // fecharEscopo(marca) esquece todas as variáveis declaradas depois dela. proximoSlot NÃO
    // volta atrás de propósito: slots nunca são reaproveitados, então o alocador de
    // registradores continua enxergando um slot por variável, sem aliasing entre blocos.
    int abrirEscopo() const { return (int)nomes.size(); }
    void fecharEscopo(int marca) {
        nomes.resize(marca);
        valores.resize(marca);
        slots.resize(marca);
    }
    // retorna true e preenche *saida(copia rasa: símbolo continua sendo dono da tabela) e *saidaSlot se encontrar; false caso contrário.
    // devolve a declaração MAIS RECENTE com esse nome(varre de trás pra frente): uma variável de
    // bloco interno sombreia a de mesmo nome de um bloco externo enquanto o escopo interno existir.
    bool buscar(const std::string& nome, ArgumentoIR* saida, int* saidaSlot = nullptr) const {
        int i = buscarUltimoNome(nomes, nome);
        if(i < 0) return false;
        *saida = valores[i];
        if(saidaSlot) *saidaSlot = slots[i];
        return true;
    }
};

// tabela nome->declaracao de #espaco(struct), incluindo as vindas de bibliotecas. O indice devolvido por buscar() e o "id" do espaco
// (ArgumentoIR::idEspaco). Busca linear: poucos espacos por programa.
struct TabelaEspacos {
    std::vector<std::string> nomes;
    std::vector<const DeclaracaoEspaco*> declaracoes; // não possui: dono é o Programa que contem a declaracao

    void definir(const std::string& nome, const DeclaracaoEspaco* declaracao) {
        nomes.push_back(nome);
        declaracoes.push_back(declaracao);
    }
    // devolve o id(indice) do espaco, ou -1 se nao existir.
    int buscar(const std::string& nome) const {
        return buscarNome(nomes, nome);
    }
};