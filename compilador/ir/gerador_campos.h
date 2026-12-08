// compilador/ir/gerador_campos.h
#pragma once
#include "geradorir.h"
#include "emissao_ir.h"
#include "../entrada/diagnostico.h"
#include <vector>
#include <string>

// base de "nome.campo": variável local, campo "nome" de "este"(vira "este.nome") ou global de espaço. false se não achar nada.
inline bool GeradorIR::buscarBaseDeCampo(const char* nome, ArgumentoIR& base, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(ctx.variaveisLocais.buscar(nome, &base)) return true;
    ArgumentoIR esteBase;
    if(ctx.variaveisLocais.buscar("este", &esteBase) && esteBase.idEspaco >= 0 && existeCampo(esteBase.idEspaco, nome)) {
        base = lerCampoDeBase(esteBase, nome, saida, ctx);
        return true;
    }
    return baseGlobalDeEspaco(nome, base, saida, ctx);
}

// registra cada #espaco de "programa" na tabela global, checando nome de espaço e de campo repetidos. "origem" só entra na mensagem de erro.
inline void GeradorIR::registrarEspacos(const Programa& programa, const std::string& origem) {
    for(size_t i = 0; i < programa.espacos.size(); i++) {
        const DeclaracaoEspaco& espaco = programa.espacos[i];
        if(espacos.buscar(espaco.nome) >= 0) {
            falhar("Espaço '", espaco.nome, "' definido mais de uma vez (conflito ao incluir '", origem, "')");
        }
        for(size_t a = 0; a < espaco.campos.size(); a++) {
            for(size_t b = a + 1; b < espaco.campos.size(); b++) {
                if(espaco.campos[a].nome == espaco.campos[b].nome) {
                    falhar("Espaço '", espaco.nome, "' tem o campo '", espaco.campos[a].nome, "' repetido");
                }
            }
        }
        espacos.definir(espaco.nome, &espaco);
    }
}

// id do espaço de nome "nome"(erro se não existir).
inline int GeradorIR::obterIdEspaco(const char* nome) {
    int id = espacos.buscar(nome);
    if(id < 0) falhar("Espaço '", nome, "' não foi declarado (faltou #incluir a biblioteca correta?)");
    return id;
}

// total de campos de instância, contando os da base primeiro.
inline int GeradorIR::totalCampos(int idEspaco) {
    int idBase = baseDoEspaco(idEspaco);
    int total = (int)espacos.declaracoes[idEspaco]->campos.size();
    if(idBase >= 0) total += totalCampos(idBase);
    return total;
}

// campo de índice "indice" na ordem do layout: primeiro os da base, depois os próprios.
inline const CampoEspaco& GeradorIR::campoDoIndice(int idEspaco, int indice) {
    int idBase = baseDoEspaco(idEspaco);
    int totalBase = idBase >= 0 ? totalCampos(idBase) : 0;
    if(indice < totalBase) return campoDoIndice(idBase, indice);
    return espacos.declaracoes[idEspaco]->campos[indice - totalBase];
}

// true se o espaço tem o campo de instância "campo"(próprio ou da base).
inline bool GeradorIR::existeCampo(int idEspaco, const char* campo) {
    int total = totalCampos(idEspaco);
    for(int i = 0; i < total; i++) {
        if(campoDoIndice(idEspaco, i).nome == campo) return true;
    }
    return false;
}

// campo "representante" da classe ou de uma base(o que "xs[i]" indexa), ou nullptr.
inline const CampoEspaco* GeradorIR::campoRepresentante(int idEspaco) {
    int total = totalCampos(idEspaco);
    for(int i = 0; i < total; i++) {
        const CampoEspaco& atual = campoDoIndice(idEspaco, i);
        if(atual.ehRepresentante) return &atual;
    }
    return nullptr;
}

// objeto de classe com "representante" usado onde se espera o tipo do representante(ex: Texto onde se espera car*): vale o campo, não o objeto.
inline ArgumentoIR GeradorIR::valorRepresentante(ArgumentoIR valor, TipoVariavel tipoDestino, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(valor.tipo != ArgumentoIR::Tipo::REGISTRADOR || valor.idEspaco < 0) return valor;
    // destino espaço(Nome ou Nome*): o próprio objeto já serve. Sem isso, em Vetor<Vetor<int>> o representante bateria com o "este" e seria trocado pelo campo "dados"
    if(tipoDestino == TipoVariavel::ESPACO || tipoDestino == TipoVariavel::ESPACO_PONTEIRO) return valor;
    const CampoEspaco* representante = campoRepresentante(valor.idEspaco);
    if(!representante || representante->tipo != tipoDestino) return valor;
    return lerCampoDeBase(valor, representante->nome.c_str(), saida, ctx);
}

// mesma regra, com o destino já resolvido(variável existente na reatribuição, onde a tabela só guarda o ArgumentoIR).
inline ArgumentoIR GeradorIR::valorRepresentante(ArgumentoIR valor, const ArgumentoIR& destino, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(valor.tipo != ArgumentoIR::Tipo::REGISTRADOR || valor.idEspaco < 0) return valor;
    if(!destino.ehPonteiro || destino.idEspaco >= 0) return valor;
    const CampoEspaco* representante = campoRepresentante(valor.idEspaco);
    if(!representante) return valor;
    ArgumentoIR modelo = argumentoSlot(0, representante->tipo);
    if(modelo.larguraElemento != destino.larguraElemento || modelo.elementoSinalizado != destino.elementoSinalizado || modelo.elementoFlutuante != destino.elementoFlutuante) return valor;
    return lerCampoDeBase(valor, representante->nome.c_str(), saida, ctx);
}

// bytes que o campo ocupa no objeto: a largura do tipo, ou o tamanho do espaço inteiro se o campo é um espaço por valor("Nome campo;").
inline int GeradorIR::tamDoCampo(const CampoEspaco& campo) {
    if(campo.tipo != TipoVariavel::ESPACO) return larguraDoTipo(campo.tipo);
    if(++profundidadeLayout > 32) {
        profundidadeLayout = 0;
        falhar("O espaço '", campo.nomeEspaco, "' contém a si mesmo por valor: use 'Nome*'");
    }
    int tam = tamDoEspaco(obterIdEspaco(campo.nomeEspaco.c_str()));
    profundidadeLayout--;
    return tam;
}

// alinhamento do campo: a própria largura, ou o maior alinhamento do espaço interno se o campo é um espaço por valor.
inline int GeradorIR::alinhamentoDoCampo(const CampoEspaco& campo) {
    if(campo.tipo != TipoVariavel::ESPACO) return larguraDoTipo(campo.tipo);
    if(++profundidadeLayout > 32) {
        profundidadeLayout = 0;
        falhar("O espaço '", campo.nomeEspaco, "' contém a si mesmo por valor: use 'Nome*'");
    }
    int alinhamento = alinhamentoDoEspaco(obterIdEspaco(campo.nomeEspaco.c_str()));
    profundidadeLayout--;
    return alinhamento;
}

// maior alinhamento entre os campos(8 se o objeto tem o ponteiro da tabela). O tamanho do espaço é arredondado pra ele.
inline int GeradorIR::alinhamentoDoEspaco(int idEspaco) {
    int maior = tamCabecalho(idEspaco) > 0 ? 8 : 1;
    int total = totalCampos(idEspaco);
    for(int i = 0; i < total; i++) {
        int alinhamento = alinhamentoDoCampo(campoDoIndice(idEspaco, i));
        if(alinhamento > maior) maior = alinhamento;
    }
    return maior;
}

// posição(em bytes, a partir do endereço base) e tipo do campo "campo" do espaço "idEspaco". Os campos da base vêm primeiro(mesmas posições na derivada)
// e cada campo é alinhado ao próprio alinhamento, então a posição é múltipla da largura: dá pra reusar LEITURA_INDEXADA/ESCRITA_INDEXADA com índice = pos / largura.
// Espaço por valor(tipo ESPACO) ocupa o tamanho inteiro do espaço interno, dentro do objeto.
inline void GeradorIR::posicaoDoCampo(int idEspaco, const char* campo, int* posSaida, TipoVariavel* tipoSaida) {
    int total = totalCampos(idEspaco);
    int pos = tamCabecalho(idEspaco); // com tabela, os campos começam depois do ponteiro(posição 0)
    for(int i = 0; i < total; i++) {
        const CampoEspaco& atual = campoDoIndice(idEspaco, i);
        int alinhamento = alinhamentoDoCampo(atual);
        pos = ((pos + alinhamento - 1) / alinhamento) * alinhamento;
        if(atual.nome == campo) {
            *posSaida = pos;
            *tipoSaida = atual.tipo;
            return;
        }
        pos += tamDoCampo(atual);
    }
    falhar("Espaço '", espacos.declaracoes[idEspaco]->nome, "' não tem o campo '", campo, "'");
}

// tamanho total em bytes do espaço(com os campos da base), arredondado pro maior alinhamento entre os campos.
inline int GeradorIR::tamDoEspaco(int idEspaco) {
    int total = totalCampos(idEspaco);
    int pos = tamCabecalho(idEspaco);
    for(int i = 0; i < total; i++) {
        const CampoEspaco& atual = campoDoIndice(idEspaco, i);
        int alinhamento = alinhamentoDoCampo(atual);
        pos = ((pos + alinhamento - 1) / alinhamento) * alinhamento + tamDoCampo(atual);
    }
    int maior = alinhamentoDoEspaco(idEspaco);
    return ((pos + maior - 1) / maior) * maior;
}

// endereço do espaço interno(campo por valor) que começa em "base + posCampo": SOMA num slot novo, devolvido já como espaço "idInterno" por valor,
// pronto pra ser base de "a.b.x", receber "este" numa chamada ou ser origem/destino de cópia.
inline ArgumentoIR GeradorIR::enderecoDoCampoEspaco(const ArgumentoIR& base, int posCampo, int idInterno, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    int slot = ctx.variaveisLocais.proximoSlot++;
    ComandoIR comando;
    comando.tipo = ComandoIR::Tipo::OPERACAO_ARITMETICA;
    comando.instrucaoOperacaoAritmetica.slotDestino = slot;
    comando.instrucaoOperacaoAritmetica.esquerda = copiarArgumento(base);
    comando.instrucaoOperacaoAritmetica.esquerda.larguraBytes = 8;
    comando.instrucaoOperacaoAritmetica.operador = OperadorAritmetico::SOMA;
    comando.instrucaoOperacaoAritmetica.direita = imediatoInt(posCampo);
    comando.instrucaoOperacaoAritmetica.direita.larguraBytes = 8;
    saida.push_back(std::move(comando));
    ArgumentoIR interno = argumentoEspaco(slot, idInterno);
    interno.espacoPorValor = true;
    return interno;
}

// id do espaço apontado pelo campo "Nome* campo" (ou -1 se o campo não aponta pra espaço).
inline int GeradorIR::idEspacoDoCampo(int idEspaco, const char* campo) {
    int total = totalCampos(idEspaco);
    for(int i = 0; i < total; i++) {
        const CampoEspaco& atual = campoDoIndice(idEspaco, i);
        if(atual.nome != campo) continue;
        if(atual.nomeEspaco.empty()) return -1;
        return obterIdEspaco(atual.nomeEspaco.c_str());
    }
    return -1;
}

// lê o campo "campo" do espaço cujo endereço base está em "base": emite LEITURA_INDEXADA num slot novo e devolve REGISTRADOR com a largura e o sinal
// do campo. Campo "Nome*" devolve o idEspaco, pra permitir a.b.c.
inline ArgumentoIR GeradorIR::lerCampoDeBase(const ArgumentoIR& base, const char* campo, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(base.idEspaco < 0) falhar("O valor à esquerda de '.", campo, "' não é um espaço, não tem campos");
    int posCampo;
    TipoVariavel tipoCampo;
    posicaoDoCampo(base.idEspaco, campo, &posCampo, &tipoCampo);
    // espaço por valor: o "valor" do campo é o endereço dele dentro do objeto
    if(tipoCampo == TipoVariavel::ESPACO) return enderecoDoCampoEspaco(base, posCampo, idEspacoDoCampo(base.idEspaco, campo), saida, ctx);
    int largura = larguraDoTipo(tipoCampo);

    int slot = ctx.variaveisLocais.proximoSlot++;
    ArgumentoIR ponteiro = copiarArgumento(base);
    ponteiro.larguraElemento = largura;
    empurrarLeituraIndexada(saida, slot, ponteiro, imediatoInt(posCampo / largura));

    ArgumentoIR referenciaSlot = argumentoSlot(slot, tipoCampo);
    if(tipoCampo == TipoVariavel::ESPACO_PONTEIRO) {
        referenciaSlot.idEspaco = idEspacoDoCampo(base.idEspaco, campo);
    }
    return referenciaSlot;
}

// resolve "nome.campo" (ou "qualquer.coisa.campo") como valor de leitura. "nome" pode ser um espaço por valor ou um parâmetro/variável "Nome*": nos dois o
// slot guarda o endereço base, então o acesso é o mesmo.
inline ArgumentoIR GeradorIR::resolverAcessoCampo(const Expressao& expressao, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(expressao.esquerda->tipo != Expressao::Tipo::IDENTIFICADOR) {
        ArgumentoIR baseComposta = resolverExpressao(*expressao.esquerda, saida, ctx);
        return lerCampoDeBase(baseComposta, expressao.valor.c_str(), saida, ctx);
    }
    if(expressao.valor == "iid") {
        ArgumentoIR variavelIid;
        int idIid = espacos.buscar(expressao.esquerda->valor);
        if(idIid >= 0 && espacos.declaracoes[idIid]->temIid && !ctx.variaveisLocais.buscar(expressao.esquerda->valor, &variavelIid)) {
            return enderecoDoIid(idIid, saida, ctx);
        }
    }
    std::string simbolo;
    const CampoEstatico* estatico = nullptr;
    if(localizarEstatico(expressao.esquerda->valor.c_str(), expressao.valor.c_str(), ctx, simbolo, &estatico)) {
        ArgumentoIR valorEstatico = resolverAcessoEstatico(simbolo, *estatico, saida, ctx);
        if(estatico->tipo == TipoVariavel::ESPACO_PONTEIRO && !estatico->nome.empty()) valorEstatico.idEspaco = idEspacoDaGlobal(estatico->nome.c_str()); // "Classe.ptr.campo" e "Classe.ptr.metodo()"
        return valorEstatico;
    }
    ArgumentoIR globalDaClasse;
    if(localizarGlobalDeClasse(expressao.esquerda->valor.c_str(), expressao.valor.c_str(), ctx, &globalDaClasse)) return globalDaClasse; // array ou espaço por valor
    ArgumentoIR base;
    bool achouBase = buscarBaseDeCampo(expressao.esquerda->valor.c_str(), base, saida, ctx);
    if(!achouBase) {
        if(espacos.buscar(expressao.esquerda->valor) >= 0) {
            falhar("Classe '", expressao.esquerda->valor, "' não tem o campo estatico '", expressao.valor, "'");
        }
        falhar("Variável '", expressao.esquerda->valor, "' não foi declarada");
    }
    if(base.idEspaco < 0) falhar("Variável '", expressao.esquerda->valor, "' não é um espaço, não tem campos");
    return lerCampoDeBase(base, expressao.valor.c_str(), saida, ctx);
}

// emite ESCRITA_INDEXADA de "valor" no campo(posCampo, tipoCampo) do espaço cujo endereço base está em "base". Usada pela lista de
// inicialização e por "nome.campo = expr;". Imediato é montado direto na largura do campo; registrador mantém a largura de origem.
inline void GeradorIR::emitirEscritaCampo(const ArgumentoIR& base, int posCampo, TipoVariavel tipoCampo, ArgumentoIR valor, std::vector<ComandoIR>& saida) {
    int largura = larguraDoTipo(tipoCampo);
    if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) valor.larguraBytes = largura;
    ArgumentoIR ponteiro = copiarArgumento(base);
    ponteiro.larguraElemento = largura;
    empurrarEscritaIndexada(saida, ponteiro, imediatoInt(posCampo / largura), valor);
}

// grava "valor"(já resolvido) em "nome.campo": campo estático(global) ou de instância(base + posição).
inline ArgumentoIR GeradorIR::gravarEmCampo(const char* nome, const char* campo, ArgumentoIR valor, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    std::string simbolo;
    const CampoEstatico* estatico = nullptr;
    if(localizarEstatico(nome, campo, ctx, simbolo, &estatico)) {
        if(estatico->ehFinal) falhar("'", nome, ".", campo, "' é final e não pode ser alterado");
        ArgumentoIR endereco = enderecoDeGlobal(simbolo, *estatico, saida, ctx);
        if(estatico->tipo == TipoVariavel::ESPACO_PONTEIRO && !estatico->nome.empty() && valor.tipo == ArgumentoIR::Tipo::REGISTRADOR && valor.idEspaco >= 0 && !ehSubespaco(valor.idEspaco, idEspacoDaGlobal(estatico->nome.c_str()))) {
            falhar("'", nome, ".", campo, "' recebe um ponteiro de outro espaço");
        }
        valor = valorRepresentante(valor, estatico->tipo, saida, ctx);
        valor = converterParaTipo(valor, tipoEhFlutuante(estatico->tipo), larguraDoTipo(estatico->tipo), saida, ctx);
        if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) valor.larguraBytes = larguraDoTipo(estatico->tipo);
        emitirEscritaCampo(endereco, 0, estatico->tipo, valor, saida);
        return valor;
    }
    ArgumentoIR globalDaClasse;
    if(localizarGlobalDeClasse(nome, campo, ctx, &globalDaClasse)) {
        // campo estatico por valor("estatico Nome x;"): mesma regra de gravarEmVariavel numa variável por valor. Array não é atribuível
        int idDestino = globalDaClasse.idEspaco;
        if(idDestino < 0) falhar("'", nome, ".", campo, "' é array e não pode ser atribuído");
        if(valor.tipo == ArgumentoIR::Tipo::REGISTRADOR && valor.idEspaco >= 0 && valor.idEspaco != idDestino) {
            falhar("'", nome, ".", campo, "' só pode receber um espaço do mesmo tipo");
        }
        if(valor.tipo == ArgumentoIR::Tipo::REGISTRADOR && valor.idEspaco == idDestino) {
            if(valor.registrador == globalDaClasse.registrador) return valor; // x = x
            emitirLiberar(globalDaClasse, idDestino, saida);
            if(valor.ehTemporario) moverEspaco(valor, globalDaClasse, idDestino, saida, ctx);
            else copiarObjeto(valor, globalDaClasse, idDestino, saida, ctx);
            return valor;
        }
        emitirLiberar(globalDaClasse, idDestino, saida);
        emitirCriar(globalDaClasse, valor, idDestino, saida);
        return valor;
    }
    ArgumentoIR base;
    bool achouBase = buscarBaseDeCampo(nome, base, saida, ctx);
    if(!achouBase) {
        if(espacos.buscar(nome) >= 0) falhar("Classe '", nome, "' não tem o campo estatico '", campo, "'");
        falhar("Variável '", nome, "' não foi declarada");
    }
    if(base.idEspaco < 0) falhar("Variável '", nome, "' não é um espaço, não tem campos");
    return gravarEmCampoBase(base, campo, valor, saida, ctx);
}

// grava "valor"(já resolvido) no campo "campo" do espaço cujo endereço base está em "base".
inline ArgumentoIR GeradorIR::gravarEmCampoBase(const ArgumentoIR& base, const char* campo, ArgumentoIR valor, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(base.idEspaco < 0) falhar("O valor à esquerda de '.", campo, "' não é um espaço, não tem campos");
    int posCampo;
    TipoVariavel tipoCampo;
    posicaoDoCampo(base.idEspaco, campo, &posCampo, &tipoCampo);
    if(tipoCampo == TipoVariavel::ESPACO) {
        // "a.b = valor" com "b" espaço por valor: mesma regra de "x = valor" numa variável por valor
        int idDestino = idEspacoDoCampo(base.idEspaco, campo);
        ArgumentoIR destino = enderecoDoCampoEspaco(base, posCampo, idDestino, saida, ctx);
        if(valor.tipo == ArgumentoIR::Tipo::REGISTRADOR && valor.idEspaco >= 0 && valor.idEspaco != idDestino) {
            falhar("O campo '", campo, "' só pode receber um espaço do mesmo tipo");
        }
        emitirLiberar(destino, idDestino, saida);
        if(valor.tipo == ArgumentoIR::Tipo::REGISTRADOR && valor.idEspaco == idDestino) {
            if(valor.ehTemporario) moverEspaco(valor, destino, idDestino, saida, ctx);
            else copiarObjeto(valor, destino, idDestino, saida, ctx);
            return valor;
        }
        emitirCriar(destino, valor, idDestino, saida);
        return valor;
    }
    valor = valorRepresentante(valor, tipoCampo, saida, ctx);
    valor = converterParaTipo(valor, tipoEhFlutuante(tipoCampo), larguraDoTipo(tipoCampo), saida, ctx);
    if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) valor.larguraBytes = larguraDoTipo(tipoCampo);
    emitirEscritaCampo(base, posCampo, tipoCampo, valor, saida);
    return valor;
}

// "nome.campo = expr;"
inline void GeradorIR::gerarAtribuicaoCampo(const AtribuicaoCampo& atr, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR valor = resolverExpressao(atr.valor, saida, ctx);
    gravarEmCampo(atr.nome.c_str(), atr.campo.c_str(), valor, saida, ctx);
}