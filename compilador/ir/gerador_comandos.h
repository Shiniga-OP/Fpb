// compilador/ir/gerador_comandos.h
#pragma once
#include "geradorir.h"

inline void coletarChamadasUsuario(const std::vector<ComandoIR>& bloco, std::vector<std::string>& saida); // definida em gerador_funcoes.h

inline ComandoIR montarTentar(ComandoIR::Tipo tipo, int id, int posContexto, int slotDestino) {
    ComandoIR c;
    c.tipo = tipo;
    c.instrucaoTentar.id = id;
    c.instrucaoTentar.posContexto = posContexto;
    c.instrucaoTentar.slotDestino = slotDestino;
    return c;
}

inline void GeradorIR::gerarRetorne(const ComandoRetorne& comandoRetorne, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    std::string nomeStr = ctx.funcao.nome;
    if(ctx.funcao.tipoRetorno.ehNulo && comandoRetorne.temValor) {
        falhar("Função '", nomeStr, "' é 'nulo' e não pode retornar um valor");
    }
    if(!ctx.funcao.tipoRetorno.ehNulo && !comandoRetorne.temValor) {
        falhar("Função '", nomeStr, "' precisa retornar um valor do tipo declarado");
    }
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::RETORNE;
    comandoIR.instrucaoRetorne.temValor = comandoRetorne.temValor;
    if(comandoRetorne.temValor) {
        ArgumentoIR valorRetorno = resolverExpressao(comandoRetorne.valor, saida, ctx);
        if(valorRetorno.ehTemporario) removerTemporario(valorRetorno.registrador, ctx);
        valorRetorno = valorRepresentante(valorRetorno, ctx.funcao.tipoRetorno.tipo, saida, ctx);
        TipoVariavel tipoRetorno = ctx.funcao.tipoRetorno.tipo;
        comandoIR.instrucaoRetorne.valor = converterParaTipo(valorRetorno, tipoEhFlutuante(tipoRetorno), larguraDoTipo(tipoRetorno), saida, ctx);
    }
    emitirLiberacaoTemporarios(0, false, saida, ctx);
    emitirLiberacoesDeEscopo(0, false, saida, ctx);
    if(!ctx.posTentar.empty()) emitirDesempilharTentar(0, saida, ctx);
    saida.push_back(std::move(comandoIR));
}

inline void GeradorIR::gerarDeclaracaoVariavel(const DeclaracaoVariavel& decl, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    int slot = ctx.variaveisLocais.proximoSlot++;
    ArgumentoIR referenciaSlot = argumentoSlot(slot, decl.tipo);

    if(!decl.nomeEspaco.empty()) referenciaSlot.idEspaco = obterIdEspaco(decl.nomeEspaco.c_str());
    if(decl.ehArray) {
        if(decl.tamArray <= 0) falhar("Array precisa ter tamanho maior que zero");
        ctx.variaveisLocais.definirComSlot(decl.nome, referenciaSlot, slot);
        reservarNoFrame(decl.tamArray * larguraElementoApontado(decl.tipo), slot, saida);
        if(decl.temLista) {
            for(int i = 0; i < decl.tamArray; i++) {
                ArgumentoIR valor;
                if(i < (int)decl.listaInicial.size()) valor = resolverExpressao(decl.listaInicial[i], saida, ctx);
                else valor = imediatoInt(0);
                valor = converterParaTipo(valor, referenciaSlot.elementoFlutuante, referenciaSlot.larguraElemento, saida, ctx);
                if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) valor.larguraBytes = referenciaSlot.larguraElemento;
                empurrarEscritaIndexada(saida, copiarArgumento(referenciaSlot), imediatoInt(i), valor);
            }
        }
        return;
    }
    if(decl.tipo == TipoVariavel::ESPACO) {
        int id = referenciaSlot.idEspaco;
        const DeclaracaoEspaco& espaco = *espacos.declaracoes[id];
        if(espaco.ehInterface) {
            falhar("'", espaco.nome, "' é #interface: use um ponteiro('", espaco.nome, "* x')");
        }
        bool listaDeElementos = decl.temLista && aceitaListaDeElementos(id);
        if(decl.temLista && !listaDeElementos && !temConstrutor(id) && decl.listaInicial.size() != espaco.campos.size()) {
            falhar("Espaço '", espaco.nome, "' tem ", espaco.campos.size(), " campo(s), mas a lista de inicialização tem ", decl.listaInicial.size(), " valor(es)");
        }
        referenciaSlot.espacoPorValor = true;
        ctx.variaveisLocais.definirComSlot(decl.nome, referenciaSlot, slot);
        reservarNoFrame(tamDoEspaco(id), slot, saida);
        emitirGravarTabela(referenciaSlot, id, saida, ctx);
        registrarLiberacaoAutomatica(slot, id, ctx);
        if(listaDeElementos) {
            emitirListaElementos(decl.nome.c_str(), decl.listaInicial, id, referenciaSlot, saida, ctx);
            return;
        }
        if(decl.temLista && temConstrutor(id)) {
            emitirConstrutor(decl, id, saida, ctx);
            return;
        }
        if(!decl.temLista && decl.listaInicial.size() == 1 && decl.listaInicial[0].tipo == Expressao::Tipo::NOVO
           && obterIdEspaco(decl.listaInicial[0].nomeFuncao.c_str()) == id && temConstrutor(id)) {
            DeclaracaoVariavel construcao = decl;
            construcao.listaInicial = decl.listaInicial[0].argumentosFuncao;
            emitirConstrutor(construcao, id, saida, ctx);
            return;
        }
        if(!decl.temLista && decl.listaInicial.size() == 1) {
            ArgumentoIR valor = resolverExpressao(decl.listaInicial[0], saida, ctx);
            if(valor.tipo == ArgumentoIR::Tipo::REGISTRADOR && valor.idEspaco == id) {
                if(valor.ehTemporario) moverEspaco(valor, referenciaSlot, id, saida, ctx);
                else copiarObjeto(valor, referenciaSlot, id, saida, ctx);
                return;
            }
            emitirCriar(referenciaSlot, valor, id, saida);
            return;
        }
        if(!decl.temLista) {
            int totalParametrosCriar = 0;
            std::string nomeCriar = espacos.declaracoes[id]->nome + "_.criar";
            if(funcoesUsuario.buscar(nomeCriar, &totalParametrosCriar) && totalParametrosCriar == 1) {
                emitirConstrutor(decl, id, saida, ctx);
                return;
            }
            zerarEspaco(referenciaSlot, id, saida);
            return;
        }
        for(size_t i = 0; i < espaco.campos.size(); i++) {
            int posCampo;
            TipoVariavel tipoCampo;
            posicaoDoCampo(id, espaco.campos[i].nome.c_str(), &posCampo, &tipoCampo);
            ArgumentoIR valor = resolverExpressao(decl.listaInicial[i], saida, ctx);
            valor = converterParaTipo(valor, tipoEhFlutuante(tipoCampo), larguraDoTipo(tipoCampo), saida, ctx);
            emitirEscritaCampo(referenciaSlot, posCampo, tipoCampo, valor, saida);
        }
        return;
    }
    if(decl.tipo == TipoVariavel::ESPACO_PONTEIRO && decl.temLista) {
        int id = referenciaSlot.idEspaco;
        const DeclaracaoEspaco& espaco = *espacos.declaracoes[id];
        if(espaco.ehInterface) {
            falhar("'", espaco.nome, "' é #interface: não tem lista de inicialização");
        }
        if(!temConstrutor(id) && decl.listaInicial.size() != espaco.campos.size()) {
            falhar("Espaço '", espaco.nome, "' tem ", espaco.campos.size(), " campo(s), mas a lista de inicialização tem ", decl.listaInicial.size(), " valor(es)");
        }
        ctx.variaveisLocais.definirComSlot(decl.nome, referenciaSlot, slot);
        emitirAlocar(slot, id, saida, ctx);
        if(temConstrutor(id)) {
            emitirConstrutor(decl, id, saida, ctx);
            return;
        }
        for(size_t i = 0; i < espaco.campos.size(); i++) {
            int posCampo;
            TipoVariavel tipoCampo;
            posicaoDoCampo(id, espaco.campos[i].nome.c_str(), &posCampo, &tipoCampo);
            ArgumentoIR valor = resolverExpressao(decl.listaInicial[i], saida, ctx);
            valor = converterParaTipo(valor, tipoEhFlutuante(tipoCampo), larguraDoTipo(tipoCampo), saida, ctx);
            emitirEscritaCampo(referenciaSlot, posCampo, tipoCampo, valor, saida);
        }
        return;
    }
    if(decl.ehChamadaSistema) {
        ctx.variaveisLocais.definirComSlot(decl.nome, referenciaSlot, slot);

        if(decl.chamadaSistemaInicial.identificadores.empty()) {
            falhar("#chamada_sistema precisa de ao menos o número da chamada de sistema");
        }
        ComandoIR comandoIR;
        comandoIR.tipo = ComandoIR::Tipo::CHAMADA_SISTEMA_CRUA;
        for(size_t i = 0; i < decl.chamadaSistemaInicial.identificadores.size(); i++) {
            comandoIR.chamadaSistemaCrua.argumentos.push_back(resolverExpressao(decl.chamadaSistemaInicial.identificadores[i], saida, ctx));
        }
        comandoIR.chamadaSistemaCrua.capturaResultado = true;
        comandoIR.chamadaSistemaCrua.slotDestino = slot;
        saida.push_back(std::move(comandoIR));
        return;
    }
    ArgumentoIR valor = resolverExpressao(decl.valorInicial, saida, ctx);
    valor = valorRepresentante(valor, decl.tipo, saida, ctx);
    if(referenciaSlot.idEspaco >= 0 && valor.tipo == ArgumentoIR::Tipo::REGISTRADOR && valor.idEspaco >= 0 && !ehSubespaco(valor.idEspaco, referenciaSlot.idEspaco)) {
        falhar("Variável '", decl.nome, "' recebe um ponteiro de outro espaço");
    }
    valor = converterParaTipo(valor, referenciaSlot.ehFlutuante, larguraDoTipo(decl.tipo), saida, ctx);
    if(decl.ehFinal) {
        if(valor.tipo != ArgumentoIR::Tipo::IMEDIATO) {
            falhar("'final' exige um valor constante em tempo de compilação (variável '", decl.nome, "')");
        }
        ctx.variaveisLocais.definirComSlot(decl.nome, constanteDoTipo(valor.imediato, decl.tipo), slot);
        return;
    }
    int larguraDestino = larguraDoTipo(decl.tipo);
    if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) valor.larguraBytes = larguraDestino;

    ctx.variaveisLocais.definirComSlot(decl.nome, referenciaSlot, slot);

    empurrarReatribuicao(saida, slot, valor, larguraDestino);
}

inline bool GeradorIR::gravarEmGlobalEscalar(const char* nome, ArgumentoIR& valor, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    CampoEstatico global;
    std::string simbolo;
    if(!buscarGlobalEscalar(nome, global, simbolo)) return false;
    if(global.tipo == TipoVariavel::ESPACO_PONTEIRO && valor.tipo == ArgumentoIR::Tipo::REGISTRADOR && valor.idEspaco >= 0 && !ehSubespaco(valor.idEspaco, idEspacoDaGlobal(nome))) {
        falhar("Variável global '", nome, "' recebe um ponteiro de outro espaço");
    }
    ArgumentoIR endereco = enderecoDeGlobal(simbolo, global, saida, ctx);
    valor = valorRepresentante(valor, global.tipo, saida, ctx);
    valor = converterParaTipo(valor, tipoEhFlutuante(global.tipo), larguraDoTipo(global.tipo), saida, ctx);
    if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) valor.larguraBytes = larguraDoTipo(global.tipo);
    emitirEscritaCampo(endereco, 0, global.tipo, copiarArgumento(valor), saida);
    return true;
}

inline ArgumentoIR GeradorIR::gravarEmVariavel(const char* nome, ArgumentoIR valor, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR existente;
    int slot;
    if(!ctx.variaveisLocais.buscar(nome, &existente, &slot)) {
        ArgumentoIR este;
        if(ctx.variaveisLocais.buscar("este", &este) && este.idEspaco >= 0) {
            std::string simbolo;
            if(existeCampo(este.idEspaco, nome) || buscarEstatico(este.idEspaco, nome, simbolo)) {
                return gravarEmCampo("este", nome, valor, saida, ctx);
            }
        }
        if(gravarEmGlobalEscalar(nome, valor, saida, ctx)) return valor;
        falhar("Variável '", nome, "' não foi declarada");
    }
    if(existente.tipo == ArgumentoIR::Tipo::IMEDIATO) {
        falhar("Variável '", nome, "' é final e não pode ser alterada");
    }
    if(existente.espacoPorValor) {
        std::string nomeStr = nome;
        int id = existente.idEspaco;
        if(valor.tipo == ArgumentoIR::Tipo::REGISTRADOR && valor.idEspaco >= 0 && valor.idEspaco != id) {
            falhar("Variável '", nomeStr, "' só pode receber um espaço do mesmo tipo");
        }
        if(valor.tipo == ArgumentoIR::Tipo::REGISTRADOR && valor.idEspaco == id) {
            if(valor.registrador == slot) return valor;
            emitirLiberar(existente, id, saida);
            if(valor.ehTemporario) moverEspaco(valor, existente, id, saida, ctx);
            else copiarObjeto(valor, existente, id, saida, ctx);
            return valor;
        }
        emitirLiberar(existente, id, saida);
        emitirCriar(existente, valor, id, saida);
        return valor;
    }
    valor = valorRepresentante(valor, existente, saida, ctx);
    valor = converterParaTipo(valor, existente.ehFlutuante, existente.larguraBytes, saida, ctx);
    if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) valor.larguraBytes = existente.larguraBytes;

    empurrarReatribuicao(saida, slot, valor, existente.larguraBytes);
    return valor;
}

inline void GeradorIR::gerarReatribuicao(const Reatribuicao& reat, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR valor = resolverExpressao(reat.valor, saida, ctx);
    gravarEmVariavel(reat.nome.c_str(), valor, saida, ctx);
}

inline ArgumentoIR GeradorIR::gravarEmIndexacao(const ArgumentoIR& ponteiro, const ArgumentoIR& indice, ArgumentoIR valor, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(ponteiro.idEspaco >= 0) {
        int id = ponteiro.idEspaco;
        if(valor.tipo != ArgumentoIR::Tipo::REGISTRADOR || valor.idEspaco < 0 || !ehSubespaco(valor.idEspaco, id)) {
            falhar("O elemento de um vetor de '", espacos.declaracoes[id]->nome, "' só pode receber um espaço do mesmo tipo");
        }
        ArgumentoIR destino = enderecoDoElementoEspaco(ponteiro, indice, saida, ctx);
        emitirGravarTabela(destino, id, saida, ctx);
        if(valor.ehTemporario) moverEspaco(valor, destino, id, saida, ctx);
        else copiarObjeto(valor, destino, id, saida, ctx);
        return valor;
    }
    valor = converterParaTipo(valor, ponteiro.elementoFlutuante, ponteiro.larguraElemento, saida, ctx);
    if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) valor.larguraBytes = ponteiro.larguraElemento;

    empurrarEscritaIndexada(saida, copiarArgumento(ponteiro), indice, valor);
    return valor;
}

inline void GeradorIR::gerarAtribuicaoIndexada(const AtribuicaoIndexada& atr, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    std::string nomeBase = atr.nome;
    std::string campoBase = atr.campo;
    ArgumentoIR local;
    ArgumentoIR este;
    if(campoBase.empty() && !ctx.variaveisLocais.buscar(nomeBase, &local)
       && ctx.variaveisLocais.buscar("este", &este) && este.idEspaco >= 0
       && existeCampo(este.idEspaco, nomeBase.c_str())) {
        nomeBase = "este";
        campoBase = atr.nome;
    }
    ArgumentoIR ponteiro = resolverPonteiroIndexado(nomeBase.c_str(), campoBase.c_str(), saida, ctx);
    ArgumentoIR indice = resolverExpressao(atr.indice, saida, ctx);
    ArgumentoIR valor = resolverExpressao(atr.valor, saida, ctx);
    gravarEmIndexacao(ponteiro, indice, valor, saida, ctx);
}

inline void GeradorIR::gerarChamadaSistemaCrua(const ChamadaSistemaCrua& chamada, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(chamada.identificadores.empty()) {
        falhar("#chamada_sistema precisa de ao menos o número da chamada de sistema");
    }
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::CHAMADA_SISTEMA_CRUA;

    for(size_t i = 0; i < chamada.identificadores.size(); i++) {
        comandoIR.chamadaSistemaCrua.argumentos.push_back(resolverExpressao(chamada.identificadores[i], saida, ctx));
    }
    if(chamada.temDestino) {
        ArgumentoIR existente;
        int slot;
        if(!ctx.variaveisLocais.buscar(chamada.nomeDestino, &existente, &slot)) {
            CampoEstatico global;
            std::string simbolo;
            if(buscarGlobalEscalar(chamada.nomeDestino.c_str(), global, simbolo)) {
                int slotTemp = ctx.variaveisLocais.proximoSlot++;
                comandoIR.chamadaSistemaCrua.capturaResultado = true;
                comandoIR.chamadaSistemaCrua.slotDestino = slotTemp;
                saida.push_back(std::move(comandoIR));
                ArgumentoIR resultado = argumentoSlotLargura(slotTemp, 8);
                gravarEmGlobalEscalar(chamada.nomeDestino.c_str(), resultado, saida, ctx);
                return;
            }
            falhar("Variável '", chamada.nomeDestino, "' não foi declarada");
        }
        if(existente.tipo == ArgumentoIR::Tipo::IMEDIATO) {
            falhar("Variável '", chamada.nomeDestino, "' é final e não pode ser alterada");
        }
        comandoIR.chamadaSistemaCrua.capturaResultado = true;
        comandoIR.chamadaSistemaCrua.slotDestino = slot;
    }
    saida.push_back(std::move(comandoIR));
}

inline void GeradorIR::gerarComandoSe(const ComandoSe& comandoSe, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::SE;
    resolverCondicao(comandoSe.condicao, saida, ctx, comandoIR.instrucaoSe.esquerda, comandoIR.instrucaoSe.operador, comandoIR.instrucaoSe.direita);

    int marcaEntao = ctx.variaveisLocais.abrirEscopo();
    int marcaLibEntao = (int)ctx.liberarSlot.size();
    try {
        gerarBlocoComandos(comandoSe.entao, comandoIR.instrucaoSe.entao, ctx);
        emitirLiberacoesDeEscopo(marcaLibEntao, true, comandoIR.instrucaoSe.entao, ctx);
    } catch(...) {
        ctx.variaveisLocais.fecharEscopo(marcaEntao);
        ctx.liberarSlot.resize(marcaLibEntao);
        throw;
    }
    ctx.variaveisLocais.fecharEscopo(marcaEntao);

    if(comandoSe.temSenao) {
        comandoIR.instrucaoSe.temSenao = true;
        int marcaSenao = ctx.variaveisLocais.abrirEscopo();
        int marcaLibSenao = (int)ctx.liberarSlot.size();
        try {
            gerarBlocoComandos(comandoSe.senaoCorpo, comandoIR.instrucaoSe.senaoCorpo, ctx);
            emitirLiberacoesDeEscopo(marcaLibSenao, true, comandoIR.instrucaoSe.senaoCorpo, ctx);
        } catch(...) {
            ctx.variaveisLocais.fecharEscopo(marcaSenao);
            ctx.liberarSlot.resize(marcaLibSenao);
            throw;
        }
        ctx.variaveisLocais.fecharEscopo(marcaSenao);
    }
    saida.push_back(std::move(comandoIR));
}

inline void GeradorIR::gerarComandoEnquanto(const ComandoEnquanto& comandoEnquanto, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::ENQUANTO;
    resolverCondicao(comandoEnquanto.condicao, comandoIR.instrucaoEnquanto.comandosCondicao, ctx, comandoIR.instrucaoEnquanto.esquerda, comandoIR.instrucaoEnquanto.operador, comandoIR.instrucaoEnquanto.direita);

    int marca = ctx.variaveisLocais.abrirEscopo();
    int marcaLib = (int)ctx.liberarSlot.size();
    size_t tamLacos = ctx.marcasLaco.size();
    try {
        ctx.marcarLaco(marcaLib);
        gerarBlocoComandos(comandoEnquanto.corpo, comandoIR.instrucaoEnquanto.corpo, ctx);
        ctx.marcasLaco.resize(tamLacos);
        emitirLiberacoesDeEscopo(marcaLib, true, comandoIR.instrucaoEnquanto.corpo, ctx);
    } catch(...) {
        ctx.marcasLaco.resize(tamLacos);
        ctx.variaveisLocais.fecharEscopo(marca);
        ctx.liberarSlot.resize(marcaLib);
        throw;
    }
    ctx.variaveisLocais.fecharEscopo(marca);
    saida.push_back(std::move(comandoIR));
}

inline void GeradorIR::recuperarDeclaracao(const Comando& comando, int marcaSaida, int marcaTemp, int slotAntes, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    saida.resize(marcaSaida);
    ctx.tempSlot.resize(marcaTemp);
    if(comando.tipo != Comando::Tipo::DECLARACAO_VARIAVEL) return;
    const DeclaracaoVariavel& decl = comando.declaracaoVariavel;
    ArgumentoIR existente;
    int slotDepois = -1;
    if(ctx.variaveisLocais.buscar(decl.nome, &existente, &slotDepois) && slotDepois != slotAntes) return;
    int slot = ctx.variaveisLocais.proximoSlot++;
    ArgumentoIR substituto = argumentoSlot(slot, decl.tipo);
    if(!decl.nomeEspaco.empty()) substituto.idEspaco = espacos.buscar(decl.nomeEspaco);
    if(decl.tipo == TipoVariavel::ESPACO) substituto.espacoPorValor = true;
    ctx.variaveisLocais.definirComSlot(decl.nome, substituto, slot);
}

inline void GeradorIR::conferirChamadasDeclaradas(int marcaSaida, std::vector<ComandoIR>& saida) {
    std::vector<ComandoIR> novos(saida.begin() + marcaSaida, saida.end());
    std::vector<std::string> chamadas;
    coletarChamadasUsuario(novos, chamadas);
    std::string faltando;
    for(size_t k = 0; k < chamadas.size() && faltando.empty(); k++) {
        const DeclaracaoFuncao* declarada = nullptr;
        if(!corposFuncoesUsuario.buscar(chamadas[k], &declarada)) faltando = chamadas[k];
    }
    if(!faltando.empty()) falhar("Função '", faltando, "' não foi declarada (faltou #incluir a biblioteca correta?)");
}

inline void GeradorIR::gerarInstrucaoCrua(const Comando& comando, std::vector<ComandoIR>& saida) {
    InstrucaoId id;
    if(!obterInstrucaoId(comando.instrucaoCrua.texto.c_str(), &id)) falhar("Instrução desconhecida '", comando.instrucaoCrua.texto, "'");
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::INSTRUCAO_CRUA;
    comandoIR.instrucaoCrua.id = id;
    saida.push_back(std::move(comandoIR));
}

inline void GeradorIR::gerarBlocoComandos(const std::vector<Comando>& corpo, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    for(size_t i = 0; i < corpo.size(); i++) {
        const Comando& comando = corpo[i];
        int marcaTemp = (int)ctx.tempSlot.size();
        int marcaSaida = (int)saida.size();
        int slotAntes = -1;
        if(comando.tipo == Comando::Tipo::DECLARACAO_VARIAVEL) {
            ArgumentoIR anterior;
            if(!ctx.variaveisLocais.buscar(comando.declaracaoVariavel.nome, &anterior, &slotAntes)) slotAntes = -1;
        }
        try {
            if(comando.tipo == Comando::Tipo::DECLARACAO_VARIAVEL) {
                gerarDeclaracaoVariavel(comando.declaracaoVariavel, saida, ctx);
            } else if(comando.tipo == Comando::Tipo::REATRIBUICAO) {
                gerarReatribuicao(comando.reatribuicao, saida, ctx);
            } else if(comando.tipo == Comando::Tipo::CHAMADA_SISTEMA_CRUA) {
                gerarChamadaSistemaCrua(comando.chamadaSistemaCrua, saida, ctx);
            } else if(comando.tipo == Comando::Tipo::INSTRUCAO_CRUA) {
                gerarInstrucaoCrua(comando, saida);
            } else if(comando.tipo == Comando::Tipo::SE) {
                gerarComandoSe(comando.comandoSe, saida, ctx);
            } else if(comando.tipo == Comando::Tipo::ENQUANTO) {
                gerarComandoEnquanto(comando.comandoEnquanto, saida, ctx);
            } else if(comando.tipo == Comando::Tipo::POR) {
                gerarComandoPor(comando.comandoPor, saida, ctx);
            } else if(comando.tipo == Comando::Tipo::RETORNE) {
                gerarRetorne(comando.comandoRetorne, saida, ctx);
            } else if(comando.tipo == Comando::Tipo::ATRIBUICAO_INDEXADA) {
                gerarAtribuicaoIndexada(comando.atribuicaoIndexada, saida, ctx);
            } else if(comando.tipo == Comando::Tipo::ATRIBUICAO_CAMPO) {
                gerarAtribuicaoCampo(comando.atribuicaoCampo, saida, ctx);
            } else if(comando.tipo == Comando::Tipo::APAGAR) {
                gerarApagar(comando.comandoApagar, saida, ctx);
            } else if(comando.tipo == Comando::Tipo::TENTAR) {
                gerarTentar(comando.comandoTentar, saida, ctx);
            } else if(comando.tipo == Comando::Tipo::LANCAR) {
                gerarLancar(comando.comandoLancar, saida, ctx);
            } else if(comando.tipo == Comando::Tipo::PARE) {
                gerarPare(saida, ctx);
            } else if(comando.tipo == Comando::Tipo::CONTINUE) {
                gerarContinue(saida, ctx);
            } else if(comando.tipo == Comando::Tipo::EXPRESSAO) {
                resolverExpressao(comando.expressao, saida, ctx);
            } else {
                gerarChamadaFuncao(comando.chamadaFuncao, saida, ctx);
            }
            conferirChamadasDeclaradas(marcaSaida, saida);
            emitirLiberacaoTemporarios(marcaTemp, true, saida, ctx);
        } catch(const ErroCompilacao& e) {
            registrarDiagnostico(e);
            recuperarDeclaracao(comando, marcaSaida, marcaTemp, slotAntes, saida, ctx);
        } catch(const std::runtime_error& e) {
            registrarErroSemantico(e, comando.arquivo, comando.linha, comando.coluna, comando.tam);
            recuperarDeclaracao(comando, marcaSaida, marcaTemp, slotAntes, saida, ctx);
        }
    }
}

inline void GeradorIR::gerarComandoPor(const ComandoPor& comandoPor, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    int marca = ctx.variaveisLocais.abrirEscopo();
    int marcaPor = (int)ctx.liberarSlot.size();
    size_t tamLacos = ctx.marcasLaco.size();
    ComandoIR comandoIR;
    try {
        gerarBlocoComandos(comandoPor.inicio, saida, ctx);
        int marcaCorpo = (int)ctx.liberarSlot.size();

        comandoIR.tipo = ComandoIR::Tipo::ENQUANTO;
        resolverCondicao(comandoPor.condicao, comandoIR.instrucaoEnquanto.comandosCondicao, ctx, comandoIR.instrucaoEnquanto.esquerda, comandoIR.instrucaoEnquanto.operador, comandoIR.instrucaoEnquanto.direita);

        ctx.marcarLaco(marcaCorpo);
        gerarBlocoComandos(comandoPor.corpo, comandoIR.instrucaoEnquanto.corpo, ctx);
        ctx.marcasLaco.resize(tamLacos);
        emitirLiberacoesDeEscopo(marcaCorpo, true, comandoIR.instrucaoEnquanto.corpo, ctx);
        gerarBlocoComandos(comandoPor.passo, comandoIR.instrucaoEnquanto.passo, ctx);
    } catch(...) {
        ctx.marcasLaco.resize(tamLacos);
        ctx.variaveisLocais.fecharEscopo(marca);
        ctx.liberarSlot.resize(marcaPor);
        throw;
    }
    ctx.variaveisLocais.fecharEscopo(marca);
    saida.push_back(std::move(comandoIR));
    emitirLiberacoesDeEscopo(marcaPor, true, saida, ctx);
}

inline void GeradorIR::gerarPare(std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(ctx.marcasLaco.empty()) falhar("'pare' só vale dentro de um laço");
    emitirLiberacoesDeEscopo(ctx.marcasLaco.back(), false, saida, ctx);
    int marcaTentar = ctx.marcasLacoTentar[ctx.marcasLaco.size() - 1];
    if((int)ctx.posTentar.size() > marcaTentar) emitirDesempilharTentar(marcaTentar, saida, ctx);
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::PARE;
    saida.push_back(std::move(comandoIR));
}

inline void GeradorIR::gerarContinue(std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(ctx.marcasLaco.empty()) falhar("'continue' só vale dentro de um laço");
    emitirLiberacoesDeEscopo(ctx.marcasLaco.back(), false, saida, ctx);
    int marcaTentar = ctx.marcasLacoTentar[ctx.marcasLaco.size() - 1];
    if((int)ctx.posTentar.size() > marcaTentar) emitirDesempilharTentar(marcaTentar, saida, ctx);
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::CONTINUE;
    saida.push_back(std::move(comandoIR));
}

inline void GeradorIR::gerarApagar(const ComandoApagar& comando, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR alvo = resolverExpressao(comando.alvo, saida, ctx);
    if(alvo.tipo != ArgumentoIR::Tipo::REGISTRADOR || alvo.idEspaco < 0) {
        falhar("'apagar' só vale para um objeto (Nome*)");
    }
    if(alvo.espacoPorValor) {
        falhar("'apagar' em variável por valor: o liberar já é automático no fim do escopo");
    }
    if(alvo.ehTemporario) removerTemporario(alvo.registrador, ctx);
    emitirLiberar(alvo, alvo.idEspaco, saida);
    emitirMliberar(alvo, saida);
}

inline void GeradorIR::emitirDesempilharTentar(int indice, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    saida.push_back(montarTentar(ComandoIR::Tipo::TENTAR_DESEMPILHAR, 0, ctx.posTentar[indice], -1));
}

inline void GeradorIR::gerarTentar(const ComandoTentar& comando, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    int idEspaco = obterIdEspaco(comando.nomeEspaco.c_str());
    int id = contadorSimbolos++;
    int pos = bytesArraysAtual;
    bytesArraysAtual += TAM_CONTEXTO_TENTAR;
    usaTentarAtual = true;
    usaExcecaoAtual = true;
    int marcaTentar = (int)ctx.posTentar.size();
    saida.push_back(montarTentar(ComandoIR::Tipo::TENTAR_ENTRAR, id, pos, -1));
    ctx.posTentar.push_back(pos);
    int marca = ctx.variaveisLocais.abrirEscopo();
    int marcaLib = (int)ctx.liberarSlot.size();
    try {
        gerarBlocoComandos(comando.corpo, saida, ctx);
        emitirLiberacoesDeEscopo(marcaLib, true, saida, ctx);
    } catch(...) {
        ctx.variaveisLocais.fecharEscopo(marca);
        ctx.liberarSlot.resize(marcaLib);
        ctx.posTentar.resize(marcaTentar);
        throw;
    }
    ctx.variaveisLocais.fecharEscopo(marca);
    ctx.posTentar.resize(marcaTentar);
    saida.push_back(montarTentar(ComandoIR::Tipo::TENTAR_SAIR, id, pos, -1));

    int slot = ctx.variaveisLocais.proximoSlot++;
    saida.push_back(montarTentar(ComandoIR::Tipo::TENTAR_PEGAR, id, pos, slot));
    ArgumentoIR variavel = argumentoSlot(slot, TipoVariavel::ESPACO_PONTEIRO);
    variavel.idEspaco = idEspaco;
    int marcaPegar = ctx.variaveisLocais.abrirEscopo();
    ctx.variaveisLocais.definirComSlot(comando.nomeVar, variavel, slot);
    int marcaLibPegar = (int)ctx.liberarSlot.size();
    try {
        gerarBlocoComandos(comando.pegar, saida, ctx);
        emitirLiberacoesDeEscopo(marcaLibPegar, true, saida, ctx);
    } catch(...) {
        ctx.variaveisLocais.fecharEscopo(marcaPegar);
        ctx.liberarSlot.resize(marcaLibPegar);
        throw;
    }
    ctx.variaveisLocais.fecharEscopo(marcaPegar);
    saida.push_back(montarTentar(ComandoIR::Tipo::TENTAR_FIM, id, pos, -1));
}

inline void GeradorIR::gerarLancar(const ComandoLancar& comando, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR valor = resolverExpressao(comando.valor, saida, ctx);
    if(valor.tipo != ArgumentoIR::Tipo::REGISTRADOR || valor.idEspaco < 0) falhar("'lancar' só vale para um objeto (Nome*)");
    if(valor.espacoPorValor) falhar("'lancar' em variável por valor: use 'novo' ou um ponteiro");
    if(valor.ehTemporario) removerTemporario(valor.registrador, ctx);
    usaExcecaoAtual = true;
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::LANCAR;
    comandoIR.instrucaoLancar.valor = valor;
    saida.push_back(std::move(comandoIR));
}