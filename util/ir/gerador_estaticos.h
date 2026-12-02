// util/ir/gerador_estaticos.h
#pragma once
#include "geradorir.h"
#include "emissao_ir.h"
#include "../diagnostico.h"
#include <vector>
#include <string>

// campo estatico "campo" da classe ou de uma base. "simbolo" recebe o nome da variável global(da classe que declarou o campo).
// Campo estatico não-final é a global escalar "Classe.campo"(registrada em globaisDeclarados): vem em campoGlobalAtual.
inline const CampoEstatico* GeradorIR::buscarEstatico(int idEspaco, const char* campo, std::string& simbolo) {
    for(int id = idEspaco; id >= 0; id = baseDoEspaco(id)) {
        const DeclaracaoEspaco& espaco = *espacos.declaracoes[id];
        for(int i = 0; i < espaco.estaticos.tam; i++) {
            if(strcmp(espaco.estaticos[i].nome, campo) == 0) {
                simbolo = juntar("_estatico_", espaco.nome, "_", campo);
                return &espaco.estaticos[i];
            }
        }
        std::string completo = juntar(espaco.nome, ".", campo);
        if(buscarGlobalEscalar(completo.c_str(), campoGlobalAtual, simbolo)) return &campoGlobalAtual;
    }
    return nullptr;
}

// id da classe de "nomeBase.campo" estatico: "nomeBase" é o nome de uma classe ou uma variável de espaço(sem campo de instância com esse nome). -1 se não for.
inline int GeradorIR::idClasseDoEstatico(const char* nomeBase, const char* campo, ContextoFuncao& ctx) {
    ArgumentoIR variavel;
    if(ctx.variaveisLocais.buscar(nomeBase, &variavel)) {
        if(variavel.idEspaco < 0 || existeCampo(variavel.idEspaco, campo)) return -1;
        return variavel.idEspaco;
    }
    return espacos.buscar(nomeBase);
}

// "nomeBase.campo" é um campo estatico escalar(constante "final" ou global "Classe.campo")?
inline bool GeradorIR::localizarEstatico(const char* nomeBase, const char* campo, ContextoFuncao& ctx, std::string& simbolo, const CampoEstatico** estatico) {
    int id = idClasseDoEstatico(nomeBase, campo, ctx);
    if(id < 0) return false;
    *estatico = buscarEstatico(id, campo, simbolo);
    return *estatico != nullptr;
}

// "nomeBase.campo" estatico que é array ou espaço por valor: vincularGlobais já ligou a global a um slot chamado "Classe.campo"(sobe pelas bases).
inline bool GeradorIR::localizarGlobalDeClasse(const char* nomeBase, const char* campo, ContextoFuncao& ctx, ArgumentoIR* resultado) {
    int id = idClasseDoEstatico(nomeBase, campo, ctx);
    for(int i = id; i >= 0; i = baseDoEspaco(i)) {
        std::string completo = juntar(espacos.declaracoes[i]->nome, ".", campo);
        if(ctx.variaveisLocais.buscar(completo.c_str(), resultado)) return true;
    }
    return false;
}

// guarda a variável global na lista que vai pro ProgramaIR(só as usadas são emitidas, sem repetir).
inline void GeradorIR::registrarGlobalUsada(const std::string& simbolo, int largura, long valorInicial) {
    if(temGlobal(globais, simbolo)) return;
    VariavelGlobalIR global;
    global.simbolo = strdup(simbolo.c_str());
    global.largura = largura;
    global.valorInicial = valorInicial;
    globais.empurrar(global);
}

// coloca o endereço da variável global num slot novo(mesmo caminho do endereço de um texto literal) e devolve um REGISTRADOR que serve de base pra
// LEITURA_INDEXADA/ESCRITA_INDEXADA com índice 0.
inline ArgumentoIR GeradorIR::enderecoDeGlobal(const std::string& simbolo, const CampoEstatico& estatico, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    int largura = larguraDoTipo(estatico.tipo);
    registrarGlobalUsada(simbolo, largura, estatico.valorInicial);
    ArgumentoIR textoSimbolo;
    textoSimbolo.tipo = ArgumentoIR::Tipo::SIMBOLO_TEXTO;
    textoSimbolo.simbolo = strdup(simbolo.c_str());
    textoSimbolo.imediato = 0;
    textoSimbolo.larguraBytes = 8;
    textoSimbolo.ehPonteiro = true;
    int slot = ctx.variaveisLocais.proximoSlot++;
    empurrarReatribuicao(saida, slot, textoSimbolo, 8);

    ArgumentoIR endereco = argumentoSlotLargura(slot, 8);
    endereco.ehPonteiro = true;
    endereco.larguraElemento = largura;
    return endereco;
}

// "Classe.campo" estatico como valor de leitura: LEITURA_INDEXADA no endereço da variável global, igual a um campo de instância.
inline ArgumentoIR GeradorIR::resolverAcessoEstatico(const std::string& simbolo, const CampoEstatico& estatico, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(estatico.ehFinal) return constanteDoTipo(estatico.valorInicial, estatico.tipo); // constante: sem global, sem leitura
    ArgumentoIR endereco = enderecoDeGlobal(simbolo, estatico, saida, ctx);
    int slot = ctx.variaveisLocais.proximoSlot++;
    empurrarLeituraIndexada(saida, slot, endereco, imediatoInt(0));
    return argumentoSlot(slot, estatico.tipo);
}

// "Interface.iid": endereço de um array de 2 longos no .data com o IID da interface(emitido uma vez por interface)
inline ArgumentoIR GeradorIR::enderecoDoIid(int idEspaco, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    const DeclaracaoEspaco& espaco = *espacos.declaracoes[idEspaco];
    std::string simbolo = juntar("_iid_", espaco.nome);
    if(!temGlobal(globais, simbolo)) {
        VariavelGlobalIR global;
        global.simbolo = strdup(simbolo.c_str());
        global.largura = 8;
        global.valorInicial = 0;
        global.ehArray = true;
        global.quantidade = 2;
        global.totalValores = 2;
        global.valores = (long*)malloc(sizeof(long) * 2);
        global.valores[0] = espaco.iid0;
        global.valores[1] = espaco.iid1;
        globais.empurrar(global);
    }
    CampoEstatico campo;
    campo.tipo = TipoVariavel::LONGO_PONTEIRO;
    campo.nome = nullptr;
    campo.valorInicial = 0;
    campo.ehFinal = false;
    return enderecoDeGlobal(simbolo, campo, saida, ctx);
}