// compilador/ir/gerador_ponteiros.h
#pragma once
#include "geradorir.h"

// "valor" passa a ser um ponteiro, com largura, sinal e flutuante do elemento tirados do tipo "tipoPonteiro".
inline void GeradorIR::marcarComoPonteiroDe(ArgumentoIR& valor, TipoVariavel tipoPonteiro) {
    valor.ehPonteiro = true;
    if(tipoEhPonteiro(tipoPonteiro)) valor.tipoPonteiro = tipoPonteiro;
    valor.larguraElemento = larguraElementoApontado(tipoPonteiro);
    valor.elementoSinalizado = elementoEhSinalizado(tipoPonteiro);
    valor.elementoFlutuante = elementoEhFlutuante(tipoPonteiro);
}

// "lido" é o valor que "ponteiro[i]" leu da memória. Se o ponteiro tem mais de um nível(int**, car***...), o que se leu é outro ponteiro: ele passa a ser ponteiro do tipo do elemento.
inline void GeradorIR::marcarElementoLido(ArgumentoIR& lido, const ArgumentoIR& ponteiro) {
    if(!ponteiro.ehPonteiro || !tipoEhPonteiro(ponteiro.tipoPonteiro)) return;
    TipoVariavel elemento = infoTipo(ponteiro.tipoPonteiro).elemento;
    if(elemento == ponteiro.tipoPonteiro || !tipoEhPonteiro(elemento)) return;
    marcarComoPonteiroDe(lido, elemento);
}

// "ponteiro" é o valor já lido do campo "campo" de "base"(um espaço): confere que o campo é ponteiro e devolve o que "base.campo[i]" indexa.
// Se o campo é o próprio representante("xs.dados[i]"), ele já é o array cru; senão, passa por indexarRepresentante.
inline ArgumentoIR GeradorIR::ponteiroDoCampo(const ArgumentoIR& base, const char* campo, ArgumentoIR ponteiro, std::vector<ComandoIR>& saida, ContextoFuncao& ctx, int idEspacoEsperado) {
    int posCampo;
    TipoVariavel tipoCampo;
    posicaoDoCampo(base.idEspaco, campo, &posCampo, &tipoCampo);
    if(tipoCampo == TipoVariavel::ESPACO && ponteiro.idEspaco >= 0 && campoRepresentante(ponteiro.idEspaco)) {
        // campo que é outro espaço por valor com representante("a.lista[i]" com "Vetor<T> lista"): "[i]" indexa o representante dele, como em "lista[i]" sendo variável
        return indexarRepresentante(ponteiro, saida, ctx, idEspacoEsperado);
    }
    if(!tipoEhPonteiro(tipoCampo)) {
        falhar("O campo '", campo, "' não é um ponteiro, não pode ser indexado");
    }
    marcarComoPonteiroDe(ponteiro, tipoCampo);
    const CampoEspaco* representante = campoRepresentante(base.idEspaco);
    if(representante && representante->nome == campo) return ponteiro;
    return indexarRepresentante(ponteiro, saida, ctx, idEspacoEsperado);
}

// endereço da global no .data, com o sinal e o flutuante do tipo dela como os do elemento: "nome[i]" anda de largura em largura do tipo.
inline ArgumentoIR GeradorIR::enderecoDeGlobalIndexavel(const std::string& simbolo, const CampoEstatico& estatico, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR endereco = enderecoDeGlobal(simbolo, estatico, saida, ctx);
    endereco.elementoSinalizado = tipoEhSinalizado(estatico.tipo);
    endereco.elementoFlutuante = tipoEhFlutuante(estatico.tipo);
    endereco.tipoPonteiro = apontadorPara(estatico.tipo);
    return endereco;
}

// "xs[i]" com "xs" de uma classe que tem campo "representante": indexa esse campo(vira "xs.dados[i]"). Sem representante devolve o ponteiro intacto.
// "idEspacoEsperado" >= 0: a situação pede um corpo desse espaço por valor("Nome v = xs[i]", argumento de parâmetro "Nome"...). Se "xs" aponta pra esse mesmo
// espaço, "xs[i]" é o i-ésimo corpo e não o i-ésimo elemento do representante: devolve o ponteiro intacto. Pra outra classe, segue o representante.
inline ArgumentoIR GeradorIR::indexarRepresentante(const ArgumentoIR& ponteiro, std::vector<ComandoIR>& saida, ContextoFuncao& ctx, int idEspacoEsperado) {
    if(ponteiro.idEspaco < 0 || nivelEspaco(ponteiro) > 0) return ponteiro; // Nome**: o que se indexa é o array de ponteiros, não o representante de Nome
    if(idEspacoEsperado >= 0 && ponteiro.idEspaco == idEspacoEsperado) return ponteiro;
    const CampoEspaco* representante = campoRepresentante(ponteiro.idEspaco);
    if(!representante) return ponteiro;
    ArgumentoIR resultado = lerCampoDeBase(ponteiro, representante->nome.c_str(), saida, ctx);
    marcarComoPonteiroDe(resultado, representante->tipo);
    return resultado;
}

// devolve o ponteiro sendo indexado: a variável "nome" ou, se "campo" não é vazio, o valor do campo ponteiro "nome.campo".
// Pro campo, a largura do elemento vem do tipo declarado do campo.
inline ArgumentoIR GeradorIR::resolverPonteiroIndexado(const char* nome, const char* campo, std::vector<ComandoIR>& saida, ContextoFuncao& ctx, int idEspacoEsperado) {
    bool temCampo = campo && campo[0] != '\0';
    // "dados[i]" dentro de um método, com "dados" campo de "este": vale "este.dados[i]"
    if(!temCampo) {
        ArgumentoIR local;
        ArgumentoIR este;
        if(!ctx.variaveisLocais.buscar(nome, &local) && ctx.variaveisLocais.buscar("este", &este) && este.idEspaco >= 0 && existeCampo(este.idEspaco, nome)) {
            return resolverPonteiroIndexado("este", nome, saida, ctx, idEspacoEsperado);
        }
    }
    if(temCampo) {
        // "Classe.campo[i]" com campo estatico: ponteiro escalar(car*, Nome*...) lido da global, ou array/espaço por valor ligado a um slot
        std::string simbolo;
        const CampoEstatico* estatico = nullptr;
        if(localizarEstatico(nome, campo, ctx, simbolo, &estatico)) {
            if(!tipoEhPonteiro(estatico->tipo)) {
                falhar("O campo estatico '", campo, "' não é um ponteiro, não pode ser indexado");
            }
            ArgumentoIR leitura = resolverAcessoEstatico(simbolo, *estatico, saida, ctx);
            if(estatico->tipo == TipoVariavel::ESPACO_PONTEIRO && !estatico->nome.empty()) leitura.idEspaco = idEspacoDaGlobal(estatico->nome.c_str());
            return indexarRepresentante(leitura, saida, ctx, idEspacoEsperado);
        }
        ArgumentoIR globalDaClasse;
        if(localizarGlobalDeClasse(nome, campo, ctx, &globalDaClasse)) return indexarRepresentante(globalDaClasse, saida, ctx, idEspacoEsperado);
    }
    ArgumentoIR base;
    if(temCampo) {
        // "campo.dados[i]" dentro de um método: "nome" pode ser campo de "este"
        if(!buscarBaseDeCampo(nome, base, saida, ctx)) falhar("Variável '", nome, "' não foi declarada");
    } else if(!ctx.variaveisLocais.buscar(nome, &base)) {
        // "p[i]" com "p" global escalar(car*, int*...): lê o ponteiro da memória
        CampoEstatico global;
        std::string simbolo;
        if(buscarGlobalEscalar(nome, global, simbolo)) {
            ArgumentoIR leitura = resolverAcessoEstatico(simbolo, global, saida, ctx);
            leitura.idEspaco = idEspacoDaGlobal(nome);
            return indexarRepresentante(leitura, saida, ctx, idEspacoEsperado);
        }
        falhar("Variável '", nome, "' não foi declarada");
    }
    if(!temCampo) return indexarRepresentante(base, saida, ctx, idEspacoEsperado);
    if(base.idEspaco < 0) {
        falhar("Variável '", nome, "' não é um espaço, não tem campos");
    }
    return ponteiroDoCampo(base, campo, lerCampoDeBase(base, campo, saida, ctx), saida, ctx, idEspacoEsperado);
}

// ponteiro sendo indexado em "alvo[i]": variável, "nome.campo" ou "qualquer.coisa.campo".
inline ArgumentoIR GeradorIR::resolverPonteiroDaExpressao(const Expressao& e, std::vector<ComandoIR>& saida, ContextoFuncao& ctx, int idEspacoEsperado) {
    if(e.tipo == Expressao::Tipo::IDENTIFICADOR) return resolverPonteiroIndexado(e.valor.c_str(), nullptr, saida, ctx, idEspacoEsperado);
    if(e.tipo != Expressao::Tipo::ACESSO_CAMPO) return indexarRepresentante(resolverExpressao(e, saida, ctx), saida, ctx, idEspacoEsperado);
    if(e.esquerda->tipo == Expressao::Tipo::IDENTIFICADOR) return resolverPonteiroIndexado(e.esquerda->valor.c_str(), e.valor.c_str(), saida, ctx, idEspacoEsperado);
    ArgumentoIR base = resolverExpressao(*e.esquerda, saida, ctx);
    return ponteiroDoCampo(base, e.valor.c_str(), lerCampoDeBase(base, e.valor.c_str(), saida, ctx), saida, ctx, idEspacoEsperado);
}

// "p[i]" com "p" apontando pra espaço(Nome*): os corpos ficam um depois do outro, então o elemento "i" mora em p + i * tamDoEspaco.
// Devolve o endereço dele como um Nome*(mesmo idEspaco do ponteiro): serve pra leitura("a.b[i].campo") e pra escrita(cópia do corpo em gravarEmIndexacao).
inline ArgumentoIR GeradorIR::enderecoDoElementoEspaco(const ArgumentoIR& ponteiro, const ArgumentoIR& indice, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    long tamanho = tamDoEspaco(ponteiro.idEspaco);
    ArgumentoIR deslocamento;
    if(indice.tipo == ArgumentoIR::Tipo::IMEDIATO && !indice.ehFlutuante) {
        deslocamento = imediatoInt(indice.imediato * tamanho);
    } else {
        ArgumentoIR passo = imediatoInt(tamanho);
        passo.larguraBytes = 8; // promove o produto pra 64 bits
        int slotProduto = ctx.variaveisLocais.proximoSlot++;
        empurrarOperacao(saida, slotProduto, indice, OperadorAritmetico::MULTIPLICACAO, passo);
        deslocamento = argumentoSlotLargura(slotProduto, 8);
    }
    deslocamento.larguraBytes = 8;
    int slot = ctx.variaveisLocais.proximoSlot++;
    empurrarOperacao(saida, slot, comoEndereco(ponteiro), OperadorAritmetico::SOMA, deslocamento);

    ArgumentoIR elemento = argumentoSlotLargura(slot, 8);
    elemento.ehPonteiro = true;
    elemento.idEspaco = ponteiro.idEspaco;
    return elemento;
}

// resolve "ponteiro[indice]" como valor de leitura: le "larguraElemento"
// bytes(1, 8, ou qualquer largura futura), decidido pelo tipo declarado
// do ponteiro(ver larguraElementoApontado()). Emite InstrucaoLeituraIndexada
// (carrega em tempo de execucao o valor no endereco ponteiro+(indice*larguraElemento))
// num slot temporario novo, e devolve uma referencia REGISTRADOR pra esse
// slot(mesmo padrao de resolverExpressao pra BINARIA/chamada de funcao).
// "ponteiro" precisa ser uma variavel já declarada(parâmetro ou local); indice pode ser qualquer expressão.
// Se o ponteiro tem mais de um nível(int**), o valor lido é outro ponteiro e volta marcado como tal(marcarElementoLido): "pp[i][j]" funciona em qualquer nível.
// "idEspacoEsperado" >= 0: a situação pede um corpo desse espaço por valor(ver indexarRepresentante).
inline ArgumentoIR GeradorIR::resolverIndexacao(const Expressao& expressao, std::vector<ComandoIR>& saida, ContextoFuncao& ctx, int idEspacoEsperado) {
    ArgumentoIR ponteiro = resolverPonteiroDaExpressao(*expressao.esquerda, saida, ctx, idEspacoEsperado);
    ArgumentoIR indice = resolverExpressao(*expressao.direita, saida, ctx);
    if(ponteiro.idEspaco >= 0 && nivelEspaco(ponteiro) == 0) return enderecoDoElementoEspaco(ponteiro, indice, saida, ctx); // ponteiro pra espaço: o elemento é o corpo inteiro, não um valor de 8 bytes

    int slot = ctx.variaveisLocais.proximoSlot++;
    empurrarLeituraIndexada(saida, slot, ponteiro, indice);

    ArgumentoIR referenciaSlot = argumentoSlotLargura(slot, ponteiro.larguraElemento, ponteiro.elementoFlutuante); // largura do valor lido segue a largura do elemento apontado pelo ponteiro
    referenciaSlot.sinalizado = ponteiro.elementoSinalizado;
    marcarElementoLido(referenciaSlot, ponteiro);
    if(nivelEspaco(ponteiro) > 0) {
        // Nome** lido: o elemento é Nome*(ou Nome** em Nome***) do mesmo espaço
        referenciaSlot.idEspaco = ponteiro.idEspaco;
        referenciaSlot.tipoPonteiro = infoTipo(ponteiro.tipoPonteiro).elemento;
        referenciaSlot.ehPonteiro = true;
    }
    return referenciaSlot;
}

// resolve "@(expr)" e "@nome".
// "@(expr)": o valor de expr passa a ser tratado como endereço(8 bytes), sem instrução nova: serve pra "nulo* f = @(0x1000);" e pra converter um número em endereço.
// "@nome": se "nome" é ponteiro ou espaço, o slot dele já guarda um endereço, então o valor é o próprio conteúdo do slot. Se é escalar(int, car, longo...), o valor
// é o endereço do slot na pilha: emite ENDERECO_SLOT, e o alocador de registradores deixa esse slot sempre na pilha(registrador físico não tem endereço).
// Se "nome" é global escalar, o valor é o endereço dela no .data.
inline ArgumentoIR GeradorIR::resolverEndereco(const Expressao& expressao, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(expressao.enderecoDeValor) {
        ArgumentoIR valor = resolverExpressao(*expressao.esquerda, saida, ctx);
        if(valor.tipo == ArgumentoIR::Tipo::REGISTRADOR && valor.larguraBytes < 8) {
            // alargar pra 64 bits: copia pra um slot novo, estendendo pelo sinal/largura de origem(mesmo caminho de resolverConversao)
            int slot = ctx.variaveisLocais.proximoSlot++;
            empurrarReatribuicao(saida, slot, valor, 8);
            valor.registrador = slot;
        }
        valor.larguraBytes = 8;
        valor.idEspaco = -1;
        valor.espacoPorValor = false;
        valor.ehPonteiro = true;
        return valor;
    }
    if(expressao.esquerda->tipo == Expressao::Tipo::INDEXACAO) {
        // "@p[i]": endereço p + i * larguraElemento, sem ler o elemento
        const Expressao& alvo = *expressao.esquerda;
        ArgumentoIR ponteiro = resolverPonteiroDaExpressao(*alvo.esquerda, saida, ctx);
        ArgumentoIR indice = resolverExpressao(*alvo.direita, saida, ctx);
        if(ponteiro.idEspaco >= 0 && nivelEspaco(ponteiro) == 0) return enderecoDoElementoEspaco(ponteiro, indice, saida, ctx);

        ArgumentoIR deslocamento;
        if(indice.tipo == ArgumentoIR::Tipo::IMEDIATO && !indice.ehFlutuante) {
            deslocamento = imediatoInt(indice.imediato * ponteiro.larguraElemento);
        } else {
            ArgumentoIR passo = imediatoInt(ponteiro.larguraElemento);
            passo.larguraBytes = 8; // promove o produto pra 64 bits
            int slotProduto = ctx.variaveisLocais.proximoSlot++;
            empurrarOperacao(saida, slotProduto, indice, OperadorAritmetico::MULTIPLICACAO, passo);
            deslocamento = argumentoSlotLargura(slotProduto, 8);
        }
        deslocamento.larguraBytes = 8;
        int slot = ctx.variaveisLocais.proximoSlot++;
        empurrarOperacao(saida, slot, comoEndereco(ponteiro), OperadorAritmetico::SOMA, deslocamento);

        ArgumentoIR resultado = argumentoSlotLargura(slot, 8);
        resultado.ehPonteiro = true;
        resultado.larguraElemento = ponteiro.larguraElemento;
        resultado.elementoSinalizado = ponteiro.elementoSinalizado;
        resultado.elementoFlutuante = ponteiro.elementoFlutuante;
        resultado.tipoPonteiro = ponteiro.tipoPonteiro;
        return resultado;
    }
    if(expressao.esquerda->tipo == Expressao::Tipo::ACESSO_CAMPO) {
        // "@nome.campo": endereço base do espaço + posição do campo, via SOMA(mesmo caminho de "ponteiro + int")
        const Expressao& acesso = *expressao.esquerda;
        if(acesso.esquerda->tipo == Expressao::Tipo::IDENTIFICADOR) {
            // "@Classe.campo" com campo estatico: endereço da global no .data(ou o corpo, se for array/espaço por valor)
            std::string simbolo;
            const CampoEstatico* estatico = nullptr;
            if(localizarEstatico(acesso.esquerda->valor.c_str(), acesso.valor.c_str(), ctx, simbolo, &estatico) && !estatico->ehFinal) {
                return enderecoDeGlobalIndexavel(simbolo, *estatico, saida, ctx);
            }
            ArgumentoIR globalDaClasse;
            if(localizarGlobalDeClasse(acesso.esquerda->valor.c_str(), acesso.valor.c_str(), ctx, &globalDaClasse)) return globalDaClasse;
        }
        ArgumentoIR base;
        if(acesso.esquerda->tipo != Expressao::Tipo::IDENTIFICADOR) {
            // "@a.b.c": a base("a.b") é outro acesso a campo, resolvido como valor: tem que ser um espaço(por valor ou ponteiro)
            base = resolverExpressao(*acesso.esquerda, saida, ctx);
            if(base.idEspaco < 0) falhar("O campo antes de '.", acesso.valor, "' não é um espaço, não tem campos");
        } else {
            if(!ctx.variaveisLocais.buscar(acesso.esquerda->valor, &base)) {
                falhar("Variável '", acesso.esquerda->valor, "' não foi declarada");
            }
            if(base.idEspaco < 0) {
                falhar("Variável '", acesso.esquerda->valor, "' não é um espaço, não tem campos");
            }
        }
        int posCampo;
        TipoVariavel tipoCampo;
        posicaoDoCampo(base.idEspaco, acesso.valor.c_str(), &posCampo, &tipoCampo);
        int slotCampo = ctx.variaveisLocais.proximoSlot++;
        empurrarOperacao(saida, slotCampo, comoEndereco(base), OperadorAritmetico::SOMA, imediatoInt(posCampo));

        ArgumentoIR referenciaCampo = argumentoSlotLargura(slotCampo, 8);
        referenciaCampo.ehPonteiro = true;
        referenciaCampo.larguraElemento = larguraDoTipo(tipoCampo);
        referenciaCampo.elementoSinalizado = tipoEhSinalizado(tipoCampo);
        referenciaCampo.elementoFlutuante = tipoEhFlutuante(tipoCampo);
        referenciaCampo.tipoPonteiro = apontadorPara(tipoCampo);
        return referenciaCampo;
    }
    ArgumentoIR variavel;
    int slotVariavel;
    if(!ctx.variaveisLocais.buscar(expressao.esquerda->valor, &variavel, &slotVariavel)) {
        CampoEstatico global;
        std::string simbolo;
        if(buscarGlobalEscalar(expressao.esquerda->valor.c_str(), global, simbolo)) {
            // "@global": endereço dela no .data, que "nome[i]" percorre de largura em largura do tipo dela
            return enderecoDeGlobalIndexavel(simbolo, global, saida, ctx);
        }
        int totalParametrosIgnorado;
        if(funcoesUsuario.buscar(expressao.esquerda->valor, &totalParametrosIgnorado)) {
            // "@funcao": endereço do símbolo da função(adrp/add, o mesmo caminho do endereço de um texto literal)
            ArgumentoIR enderecoFuncao;
            enderecoFuncao.tipo = ArgumentoIR::Tipo::SIMBOLO_TEXTO;
            enderecoFuncao.simbolo = expressao.esquerda->valor;
            enderecoFuncao.imediato = 0;
            enderecoFuncao.larguraBytes = 8;
            enderecoFuncao.ehPonteiro = true;
            enderecoFuncao.ehFuncao = true;
            return enderecoFuncao;
        }
        falhar("'", expressao.esquerda->valor, "' não é uma variável nem uma função");
    }
    if(variavel.ehPonteiro || variavel.idEspaco >= 0) {
        return comoEndereco(variavel);
    }
    if(variavel.tipo == ArgumentoIR::Tipo::IMEDIATO) {
        falhar("Variável '", expressao.esquerda->valor, "' é final: constante não tem endereço");
    }
    int slotDestino = ctx.variaveisLocais.proximoSlot++;
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::ENDERECO_SLOT;
    comandoIR.instrucaoEnderecoSlot.slotDestino = slotDestino;
    comandoIR.instrucaoEnderecoSlot.slotOrigem = slotVariavel;
    saida.push_back(std::move(comandoIR));

    ArgumentoIR referenciaSlot = argumentoSlotLargura(slotDestino, 8);
    referenciaSlot.ehPonteiro = true;
    referenciaSlot.larguraElemento = variavel.larguraBytes; // "nome[i]" sobre o endereço de um escalar anda de largura em largura do próprio escalar
    referenciaSlot.elementoSinalizado = variavel.sinalizado;
    referenciaSlot.elementoFlutuante = variavel.ehFlutuante;
    return referenciaSlot;
}