// util/ir/gerador_comandos.h
#pragma once
#include "geradorir.h"

inline void coletarChamadasUsuario(const Vetor<ComandoIR>& bloco, VetorStr& saida); // definida em gerador_funcoes.h

inline ComandoIR montarTentar(ComandoIR::Tipo tipo, int id, int posContexto, int slotDestino) {
    ComandoIR c;
    c.tipo = tipo;
    c.instrucaoTentar.id = id;
    c.instrucaoTentar.posContexto = posContexto;
    c.instrucaoTentar.slotDestino = slotDestino;
    return c;
}

// gera IR pra "retorne;" ou "retorne expr;", validando que a presença(ou
// ausência) de valor bate com o tipo de retorno declarado da função.
// "saida" e a lista de instruções da funcao(ou do bloco atual): recebe
// quaisquer comandos auxiliares que a resolucao da expressao precisar
// emitir ANTES do retorno(ex: uma chamada de funcao ou operacao
// aritmetica dentro de "retorne f() + 1;"). O ComandoIR::RETORNE em si
// e' empurrado por ultimo, igual todo outro "gerar*" deste arquivo.
inline void GeradorIR::gerarRetorne(const ComandoRetorne& comandoRetorne, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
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
        if(valorRetorno.ehTemporario) removerTemporario(valorRetorno.registrador, ctx); // quem recebe vira dono
        valorRetorno = valorRepresentante(valorRetorno, ctx.funcao.tipoRetorno.tipo, saida, ctx);
        TipoVariavel tipoRetorno = ctx.funcao.tipoRetorno.tipo;
        comandoIR.instrucaoRetorne.valor = converterParaTipo(valorRetorno, tipoEhFlutuante(tipoRetorno), larguraDoTipo(tipoRetorno), saida, ctx);
    }
    emitirLiberacaoTemporarios(0, false, saida, ctx);
    emitirLiberacoesDeEscopo(0, false, saida, ctx);
    if(ctx.posTentar.tam > 0) emitirDesempilharTentar(0, saida, ctx);
    saida.empurrar(comandoIR);
}

// "int nome = expr;", "car* nome = expr;", array local ("int[10] nome;") ou, com valor de chamada de sistema,
// "nulo* p = #chamada_sistema id, ...;". Aloca um slot novo na tabela de variáveis locais e empurra em "saida" as
// instruções que materializam o valor nesse slot. A entrada na tabela é sempre REGISTRADOR (lê o slot em tempo de
// execução), nunca o literal resolvido: reatribuições futuras precisam ser enxergadas.
inline void GeradorIR::gerarDeclaracaoVariavel(const DeclaracaoVariavel& decl, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    int slot = ctx.variaveisLocais.proximoSlot++; // reserva já: temporários da expressão não podem pegar o mesmo slot
    ArgumentoIR referenciaSlot = argumentoSlot(slot, decl.tipo);
    
    if(decl.nomeEspaco) referenciaSlot.idEspaco = obterIdEspaco(decl.nomeEspaco);
    if(decl.ehArray) {
        if(decl.tamArray <= 0) falhar("Array precisa ter tamanho maior que zero");
        ctx.variaveisLocais.definirComSlot(decl.nome, referenciaSlot, slot);
        reservarNoFrame(decl.tamArray * larguraElementoApontado(decl.tipo), slot, saida);
        if(decl.temLista) {
            // "tipo[N] nome = { v0, v1, ... };": um ESCRITA_INDEXADA por elemento; os que a lista não cobre são zerados
            for(int i = 0; i < decl.tamArray; i++) {
                ArgumentoIR valor;
                if(i < decl.listaInicial.tam) valor = resolverExpressao(decl.listaInicial[i], saida, ctx);
                else valor = imediatoInt(0);
                valor = converterParaTipo(valor, referenciaSlot.elementoFlutuante, referenciaSlot.larguraElemento, saida, ctx);
                if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) valor.larguraBytes = referenciaSlot.larguraElemento;
                empurrarEscritaIndexada(saida, copiarArgumento(referenciaSlot), imediatoInt(i), valor);
            }
        }
        return;
    }
    if(decl.tipo == TipoVariavel::ESPACO) {
        // espaço por valor: o corpo mora na area de arrays do frame(mesmo mecanismo dos arrays locais) e o slot guarda o endereço base.
        // cada valor da lista vira uma escrita em base + posicao do campo.
        int id = referenciaSlot.idEspaco;
        const DeclaracaoEspaco& espaco = *espacos.declaracoes[id];
        if(espaco.ehInterface) {
            falhar("'", espaco.nome, "' é #interface: use um ponteiro('", espaco.nome, "* x')");
        }
        bool listaDeElementos = decl.temLista && aceitaListaDeElementos(id);
        if(decl.temLista && !listaDeElementos && !temConstrutor(id) && decl.listaInicial.tam != espaco.campos.tam) {
            falhar("Espaço '", espaco.nome, "' tem ", espaco.campos.tam, " campo(s), mas a lista de inicialização tem ", decl.listaInicial.tam, " valor(es)");
        }
        referenciaSlot.espacoPorValor = true;
        ctx.variaveisLocais.definirComSlot(decl.nome, referenciaSlot, slot);
        reservarNoFrame(tamDoEspaco(id), slot, saida);
        emitirGravarTabela(referenciaSlot, id, saida, ctx);
        registrarLiberacaoAutomatica(slot, id, ctx);
        if(listaDeElementos) {
            emitirListaElementos(decl.nome, decl.listaInicial, id, referenciaSlot, saida, ctx);
            return;
        }
        if(decl.temLista && temConstrutor(id)) {
            emitirConstrutor(decl, id, saida, ctx);
            return;
        }
        if(!decl.temLista && decl.listaInicial.tam == 1 && decl.listaInicial[0].tipo == Expressao::Tipo::NOVO && obterIdEspaco(decl.listaInicial[0].nomeFuncao) == id && temConstrutor(id)) {
            // "Nome x = novo Nome(args);": constrói direto na variável(sem alocar no heap nem copiar), igual a "Nome x = { args };"
            DeclaracaoVariavel construcao = decl;
            construcao.listaInicial = *decl.listaInicial[0].argumentosFuncao;
            emitirConstrutor(construcao, id, saida, ctx);
            return;
        }
        if(!decl.temLista && decl.listaInicial.tam == 1) {
            // "Nome x = expr;": se expr é um espaço do mesmo tipo, move(temporário) ou copia; senão chama o construtor "Nome_criar(x, expr)".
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
            // "Nome x;": chama o construtor sem argumentos, se existir(só o "este"); senão zera os campos
            int totalParametrosCriar = 0;
            std::string nomeCriar = std::string(espacos.declaracoes[id]->nome) + "_.criar";
            if(funcoesUsuario.buscar(nomeCriar.c_str(), &totalParametrosCriar) && totalParametrosCriar == 1) {
                emitirConstrutor(decl, id, saida, ctx);
                return;
            }
            zerarEspaco(referenciaSlot, id, saida);
            return;
        }
        for(int i = 0; i < espaco.campos.tam; i++) {
            int posCampo;
            TipoVariavel tipoCampo;
            posicaoDoCampo(id, espaco.campos[i].nome, &posCampo, &tipoCampo);
            ArgumentoIR valor = resolverExpressao(decl.listaInicial[i], saida, ctx);
            valor = converterParaTipo(valor, tipoEhFlutuante(tipoCampo), larguraDoTipo(tipoCampo), saida, ctx);
            emitirEscritaCampo(referenciaSlot, posCampo, tipoCampo, valor, saida);
        }
        return;
    }
    if(decl.tipo == TipoVariavel::ESPACO_PONTEIRO && decl.temLista) {
        // "Nome* x = { ... };": objeto no heap. Quem libera é o "apagar", então não entra na lista de liberação de escopo.
        int id = referenciaSlot.idEspaco;
        const DeclaracaoEspaco& espaco = *espacos.declaracoes[id];
        if(espaco.ehInterface) {
            falhar("'", espaco.nome, "' é #interface: não tem lista de inicialização");
        }
        if(!temConstrutor(id) && decl.listaInicial.tam != espaco.campos.tam) {
            falhar("Espaço '", espaco.nome, "' tem ", espaco.campos.tam, " campo(s), mas a lista de inicialização tem ", decl.listaInicial.tam, " valor(es)");
        }
        ctx.variaveisLocais.definirComSlot(decl.nome, referenciaSlot, slot);
        emitirAlocar(slot, id, saida, ctx);
        if(temConstrutor(id)) {
            emitirConstrutor(decl, id, saida, ctx);
            return;
        }
        for(int i = 0; i < espaco.campos.tam; i++) {
            int posCampo;
            TipoVariavel tipoCampo;
            posicaoDoCampo(id, espaco.campos[i].nome, &posCampo, &tipoCampo);
            ArgumentoIR valor = resolverExpressao(decl.listaInicial[i], saida, ctx);
            valor = converterParaTipo(valor, tipoEhFlutuante(tipoCampo), larguraDoTipo(tipoCampo), saida, ctx);
            emitirEscritaCampo(referenciaSlot, posCampo, tipoCampo, valor, saida);
        }
        return;
    }
    if(decl.ehChamadaSistema) {
        // a entrada na tabela precisa existir ANTES de gerar a chamada de
        // sistema(mesmo raciocínio do caso normal abaixo: leitura futura
        // tem que enxergar o slot, nao um valor congelado), mas o slot em
        // si so e definido de fato pelo ComandoIR::CHAMADA_SISTEMA_CRUA emitido a seguir(capturaResultado grava x0 nele apos o "svc").
        ctx.variaveisLocais.definirComSlot(decl.nome, referenciaSlot, slot);

        if(decl.chamadaSistemaInicial.identificadores.tam == 0) {
            falhar("#chamada_sistema precisa de ao menos o número da chamada de sistema");
        }
        ComandoIR comandoIR;
        comandoIR.tipo = ComandoIR::Tipo::CHAMADA_SISTEMA_CRUA;
        comandoIR.chamadaSistemaCrua.iniciar();
        for(int i = 0; i < decl.chamadaSistemaInicial.identificadores.tam; i++) {
            comandoIR.chamadaSistemaCrua.argumentos.empurrar(resolverExpressao(decl.chamadaSistemaInicial.identificadores[i], saida, ctx));
        }
        comandoIR.chamadaSistemaCrua.capturaResultado = true;
        comandoIR.chamadaSistemaCrua.slotDestino = slot;
        saida.empurrar(comandoIR);
        return;
    }
    ArgumentoIR valor = resolverExpressao(decl.valorInicial, saida, ctx);
    valor = valorRepresentante(valor, decl.tipo, saida, ctx);
    if(referenciaSlot.idEspaco >= 0 && valor.tipo == ArgumentoIR::Tipo::REGISTRADOR && valor.idEspaco >= 0 && !ehSubespaco(valor.idEspaco, referenciaSlot.idEspaco)) {
        falhar("Variável '", decl.nome, "' recebe um ponteiro de outro espaço");
    }
    valor = converterParaTipo(valor, referenciaSlot.ehFlutuante, larguraDoTipo(decl.tipo), saida, ctx);
    if(decl.ehFinal) {
        // constante: a entrada na tabela é o próprio IMEDIATO, então nenhum uso lê slot e nada é gravado
        if(valor.tipo != ArgumentoIR::Tipo::IMEDIATO) {
            falhar("'final' exige um valor constante em tempo de compilação (variável '", decl.nome, "')");
        }
        ctx.variaveisLocais.definirComSlot(decl.nome, constanteDoTipo(valor.imediato, decl.tipo), slot);
        return;
    }
    int larguraDestino = larguraDoTipo(decl.tipo); // a largura da gravacao no slot segue o tipo declarado da variavel, não o tipo da expressão
    if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) valor.larguraBytes = larguraDestino; // imediato não tem slot de origem: monta direto na largura do destino. Registrador mantém largura e sinal de origem pra ser carregado com a extensão certa

    // a entrada na tabela precisa ser sempre REGISTRADOR(lê o slot em tempo de execução), nunca o literal resolvido(SIMBOLO_TEXTO/IMEDIATO): o
    // slot pode ser sobrescrito por uma reatribuição mais adiante, e um
    // uso futuro da variável tem que enxergar o valor atual, não o valor
    // congelado da declaração. O "valor" resolvido serve so pra
    // materializar o conteúdo inicial no slot, no ComandoIR abaixo.
    ctx.variaveisLocais.definirComSlot(decl.nome, referenciaSlot, slot);

    empurrarReatribuicao(saida, slot, valor, larguraDestino);
}

// grava "valor"(já resolvido) na global escalar "nome", direto na memória dela. Devolve false se "nome" não é global escalar.
inline bool GeradorIR::gravarEmGlobalEscalar(const char* nome, ArgumentoIR& valor, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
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

// grava "valor"(já resolvido) na variável local "nome". Miolo de "nome = expr;" e de "nome = expr" usado como valor.
inline ArgumentoIR GeradorIR::gravarEmVariavel(const char* nome, ArgumentoIR valor, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR existente;
    int slot;
    if(!ctx.variaveisLocais.buscar(nome, &existente, &slot)) {
        // nome solto dentro de um método: campo de instância ou estatico da classe de "este"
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
            if(valor.registrador == slot) return valor; // x = x
            emitirLiberar(existente, id, saida);
            if(valor.ehTemporario) moverEspaco(valor, existente, id, saida, ctx);
            else copiarObjeto(valor, existente, id, saida, ctx);
            return valor;
        }
        emitirLiberar(existente, id, saida); // texto = "literal"
        emitirCriar(existente, valor, id, saida);
        return valor;
    }
    valor = valorRepresentante(valor, existente, saida, ctx);
    valor = converterParaTipo(valor, existente.ehFlutuante, existente.larguraBytes, saida, ctx);
    if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) valor.larguraBytes = existente.larguraBytes; // a gravação segue o tipo do slot já declarado

    empurrarReatribuicao(saida, slot, valor, existente.larguraBytes);
    return valor;
}

// "nome = expr;": resolve o lado direito e grava.
inline void GeradorIR::gerarReatribuicao(const Reatribuicao& reat, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR valor = resolverExpressao(reat.valor, saida, ctx);
    gravarEmVariavel(reat.nome, valor, saida, ctx);
}

// grava "valor"(já resolvido) em ponteiro[indice]: converte pro tipo do elemento e emite a escrita.
inline ArgumentoIR GeradorIR::gravarEmIndexacao(const ArgumentoIR& ponteiro, const ArgumentoIR& indice, ArgumentoIR valor, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(ponteiro.idEspaco >= 0) {
        // "p[i] = valor" com "p" apontando pra espaço: copia o corpo pro elemento i. A memória do elemento ainda não tem conteúdo, então não há "liberar" do valor antigo.
        int id = ponteiro.idEspaco;
        if(valor.tipo != ArgumentoIR::Tipo::REGISTRADOR || valor.idEspaco < 0 || !ehSubespaco(valor.idEspaco, id)) {
            falhar("O elemento de um vetor de '", espacos.declaracoes[id]->nome, "' só pode receber um espaço do mesmo tipo");
        }
        ArgumentoIR destino = enderecoDoElementoEspaco(ponteiro, indice, saida, ctx);
        emitirGravarTabela(destino, id, saida, ctx); // o elemento ainda não tem conteúdo: ganha a tabela da própria classe
        if(valor.ehTemporario) moverEspaco(valor, destino, id, saida, ctx);
        else copiarObjeto(valor, destino, id, saida, ctx);
        return valor;
    }
    valor = converterParaTipo(valor, ponteiro.elementoFlutuante, ponteiro.larguraElemento, saida, ctx);
    if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) valor.larguraBytes = ponteiro.larguraElemento;

    empurrarEscritaIndexada(saida, copiarArgumento(ponteiro), indice, valor);
    return valor;
}

// "nome[indice] = expr;"
inline void GeradorIR::gerarAtribuicaoIndexada(const AtribuicaoIndexada& atr, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    // "p[i] = e" com "p" campo de "este": vira "este.p[i] = e"
    const char* nomeBase = atr.nome;
    const char* campoBase = atr.campo;
    ArgumentoIR local;
    ArgumentoIR este;
    if(!atr.campo && !ctx.variaveisLocais.buscar(atr.nome, &local) && ctx.variaveisLocais.buscar("este", &este) && este.idEspaco >= 0 && existeCampo(este.idEspaco, atr.nome)) {
        nomeBase = "este";
        campoBase = atr.nome;
    }
    ArgumentoIR ponteiro = resolverPonteiroIndexado(nomeBase, campoBase, saida, ctx);
    ArgumentoIR indice = resolverExpressao(atr.indice, saida, ctx);
    ArgumentoIR valor = resolverExpressao(atr.valor, saida, ctx);
    gravarEmIndexacao(ponteiro, indice, valor, saida, ctx);
}

// gera IR pra "#chamada_sistema id, arg1, arg2, ...;" ou, com destino,
// "nome = #chamada_sistema id, arg1, arg2, ...;"(captura x0 apos o "svc"
// num slot ja existente, mesma ideia de resolverChamadaFuncaoComoValor
// pra "bl", so que "nome" precisa ja ter sido declarado antes: o
// slot(memoria) tem que existir pra receber o valor). "saida" recebe
// tanto os comandos auxiliares de cada argumento(ex: um "bl" se algum
// identificador for uma chamada de função) quanto o proprio comando final.
// Se "nome" é global escalar, x0 vai pra um slot temporário e dali pra memória da global.
inline void GeradorIR::gerarChamadaSistemaCrua(const ChamadaSistemaCrua& chamada, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(chamada.identificadores.tam == 0) {
        falhar("#chamada_sistema precisa de ao menos o número da chamada de sistema");
    }
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::CHAMADA_SISTEMA_CRUA;
    comandoIR.chamadaSistemaCrua.iniciar();

    for(int i = 0; i < chamada.identificadores.tam; i++) {
        comandoIR.chamadaSistemaCrua.argumentos.empurrar(resolverExpressao(chamada.identificadores[i], saida, ctx));
    }
    if(chamada.temDestino) {
        ArgumentoIR existente;
        int slot;
        if(!ctx.variaveisLocais.buscar(chamada.nomeDestino, &existente, &slot)) {
            CampoEstatico global;
            std::string simbolo;
            if(buscarGlobalEscalar(chamada.nomeDestino, global, simbolo)) {
                int slotTemp = ctx.variaveisLocais.proximoSlot++;
                comandoIR.chamadaSistemaCrua.capturaResultado = true;
                comandoIR.chamadaSistemaCrua.slotDestino = slotTemp;
                saida.empurrar(comandoIR);
                ArgumentoIR resultado = argumentoSlotLargura(slotTemp, 8);
                gravarEmGlobalEscalar(chamada.nomeDestino, resultado, saida, ctx);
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
    saida.empurrar(comandoIR);
}

// gera IR pra "se(esquerda OP direita) { então } senao { senaoCorpo }".
// "saida" recebe os comandos auxiliares da condição(ex: chamada de
// função usada como operando) ANTES do proprio ComandoIR::SE, e por
// fim o ComandoIR::SE em si.
// Os escopos abertos aqui são fechados mesmo se algo lançar no meio: senão as variáveis do bloco vazariam pro comando seguinte.
inline void GeradorIR::gerarComandoSe(const ComandoSe& comandoSe, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::SE;
    comandoIR.instrucaoSe.iniciar();
    resolverCondicao(comandoSe.condicao, saida, ctx, comandoIR.instrucaoSe.esquerda, comandoIR.instrucaoSe.operador, comandoIR.instrucaoSe.direita);
    
    int marcaEntao = ctx.variaveisLocais.abrirEscopo();
    int marcaLibEntao = ctx.liberarSlot.tam;
    try {
        gerarBlocoComandos(*comandoSe.entao, *comandoIR.instrucaoSe.entao, ctx);
        emitirLiberacoesDeEscopo(marcaLibEntao, true, *comandoIR.instrucaoSe.entao, ctx);
    } catch(...) {
        ctx.variaveisLocais.fecharEscopo(marcaEntao);
        ctx.liberarSlot.tam = marcaLibEntao;
        throw;
    }
    ctx.variaveisLocais.fecharEscopo(marcaEntao);

    if(comandoSe.temSenao) {
        comandoIR.instrucaoSe.temSenao = true;
        comandoIR.instrucaoSe.senaoCorpo = new Vetor<ComandoIR>();
        comandoIR.instrucaoSe.senaoCorpo->iniciar();
        int marcaSenao = ctx.variaveisLocais.abrirEscopo();
        int marcaLibSenao = ctx.liberarSlot.tam;
        try {
            gerarBlocoComandos(*comandoSe.senaoCorpo, *comandoIR.instrucaoSe.senaoCorpo, ctx);
            emitirLiberacoesDeEscopo(marcaLibSenao, true, *comandoIR.instrucaoSe.senaoCorpo, ctx);
        } catch(...) {
            ctx.variaveisLocais.fecharEscopo(marcaSenao);
            ctx.liberarSlot.tam = marcaLibSenao;
            throw;
        }
        ctx.variaveisLocais.fecharEscopo(marcaSenao);
    }
    saida.empurrar(comandoIR);
}

// gera IR pra "enquanto(esquerda OP direita) { corpo }". Diferente de gerarComandoSe, as instruções auxiliares da
// condição (ex: LEITURA_INDEXADA de "txt[i]") vão em comandosCondicao (reemitidas a cada iteração pela arquitetura),
// NÃO em "saida": senão a condição seria avaliada só uma vez antes do laço e nunca refletiria o "i" atualizado no corpo.
// marcasLaco: enquanto o corpo é gerado, a marca do laço fica no topo da pilha: é até ela que um "pare" libera.
inline void GeradorIR::gerarComandoEnquanto(const ComandoEnquanto& comandoEnquanto, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::ENQUANTO;
    comandoIR.instrucaoEnquanto.iniciar();
    resolverCondicao(comandoEnquanto.condicao, *comandoIR.instrucaoEnquanto.comandosCondicao, ctx, comandoIR.instrucaoEnquanto.esquerda, comandoIR.instrucaoEnquanto.operador, comandoIR.instrucaoEnquanto.direita);
    
    int marca = ctx.variaveisLocais.abrirEscopo();
    int marcaLib = ctx.liberarSlot.tam;
    int tamLacos = ctx.marcasLaco.tam;
    try {
        ctx.marcarLaco(marcaLib);
        gerarBlocoComandos(*comandoEnquanto.corpo, *comandoIR.instrucaoEnquanto.corpo, ctx);
        ctx.marcasLaco.tam = tamLacos;
        emitirLiberacoesDeEscopo(marcaLib, true, *comandoIR.instrucaoEnquanto.corpo, ctx);
    } catch(...) {
        ctx.marcasLaco.tam = tamLacos;
        ctx.variaveisLocais.fecharEscopo(marca);
        ctx.liberarSlot.tam = marcaLib;
        throw;
    }
    ctx.variaveisLocais.fecharEscopo(marca);
    saida.empurrar(comandoIR);
}

// descarta o IR parcial e os temporários do comando que falhou em gerarBlocoComandos. Declaração que falhou ainda deixa o nome no
// escopo, com o tipo declarado: senão todo uso seguinte daria "não foi declarada" em cascata. "slotAntes" = slot do nome antes da declaração.
inline void GeradorIR::recuperarDeclaracao(const Comando& comando, int marcaSaida, int marcaTemp, int slotAntes, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    saida.tam = marcaSaida;
    ctx.tempSlot.tam = marcaTemp;
    if(comando.tipo != Comando::Tipo::DECLARACAO_VARIAVEL) return;
    const DeclaracaoVariavel& decl = comando.declaracaoVariavel;
    ArgumentoIR existente;
    int slotDepois = -1;
    if(ctx.variaveisLocais.buscar(decl.nome, &existente, &slotDepois) && slotDepois != slotAntes) return; // a declaração já tinha definido o nome antes de falhar
    int slot = ctx.variaveisLocais.proximoSlot++;
    ArgumentoIR substituto = argumentoSlot(slot, decl.tipo);
    if(decl.nomeEspaco) substituto.idEspaco = espacos.buscar(decl.nomeEspaco);
    if(decl.tipo == TipoVariavel::ESPACO) substituto.espacoPorValor = true;
    ctx.variaveisLocais.definirComSlot(decl.nome, substituto, slot);
}

// chamada a função que não existe só seria notada em gerarFuncaoAlcancavel, já sem a posição do comando: confere os comandos gerados desde "marcaSaida".
inline void GeradorIR::conferirChamadasDeclaradas(int marcaSaida, Vetor<ComandoIR>& saida) {
    Vetor<ComandoIR> novos;
    novos.iniciar();
    for(int k = marcaSaida; k < saida.tam; k++) novos.empurrar(saida[k]);
    VetorStr chamadas;
    chamadas.iniciar();
    coletarChamadasUsuario(novos, chamadas);
    novos.liberar(); // só o array: os comandos continuam sendo de "saida"
    std::string faltando;
    for(int k = 0; k < chamadas.tam && faltando.empty(); k++) {
        int tamNome;
        const char* texto = chamadas.obter(k, &tamNome);
        std::string nomeChamada(texto, tamNome);
        const DeclaracaoFuncao* declarada;
        if(!corposFuncoesUsuario.buscar(nomeChamada.c_str(), &declarada)) faltando = nomeChamada;
    }
    chamadas.liberar();
    if(!faltando.empty()) falhar("Função '", faltando, "' não foi declarada (faltou #incluir a biblioteca correta?)");
}

// "#instrucao<NOME>;": converte o nome em InstrucaoId. Cada arquitetura traduz o ID pro mnemônico real.
inline void GeradorIR::gerarInstrucaoCrua(const Comando& comando, Vetor<ComandoIR>& saida) {
    InstrucaoId id;
    if(!obterInstrucaoId(comando.instrucaoCrua.texto, &id)) falhar("Instrução desconhecida '", comando.instrucaoCrua.texto, "'");
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::INSTRUCAO_CRUA;
    comandoIR.instrucaoCrua.id = id;
    saida.empurrar(comandoIR);
}

// gera IR pra cada comando de um bloco("então" ou "senão" de um "se", ou
// corpo de um "enquanto"), empurrando na lista de saida já alocada pelo
// chamador. "ctx.funcao" e a declaracao da funcao que contem este bloco,
// usada so pra validar "retorne" aninhado(tipo bate com a assinatura).
// Ponto de recuperação por comando: o erro de um comando vira diagnóstico na posição dele e a geração segue pro próximo.
inline void GeradorIR::gerarBlocoComandos(const Vetor<Comando>& corpo, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    for(int i = 0; i < corpo.tam; i++) {
        const Comando& comando = corpo[i];
        int marcaTemp = ctx.tempSlot.tam;
        int marcaSaida = saida.tam;
        // slot do nome antes da declaração: depois de um erro, diz se a própria declaração chegou a definir o nome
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

// gera IR pra "por(inicio; condicao; passo) { corpo }" desdobrando em
// "inicio; enquanto(condicao) { corpo; passo; }": reaproveita o ENQUANTO do IR, então
// alocador de registradores e arquitetura não precisam saber que o "por" existe.
// O passo fica num bloco à parte(InstrucaoEnquanto::passo): "continue" salta pra antes dele, "pare" salta pro fim e o pula.
// A variável declarada no inicio só existe dentro do "por"(escopo de bloco).
inline void GeradorIR::gerarComandoPor(const ComandoPor& comandoPor, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    int marca = ctx.variaveisLocais.abrirEscopo(); // a variável do inicio só existe dentro do "por"
    int marcaPor = ctx.liberarSlot.tam;
    int tamLacos = ctx.marcasLaco.tam;
    ComandoIR comandoIR;
    try {
        gerarBlocoComandos(*comandoPor.inicio, saida, ctx);
        int marcaCorpo = ctx.liberarSlot.tam;

        comandoIR.tipo = ComandoIR::Tipo::ENQUANTO;
        comandoIR.instrucaoEnquanto.iniciar();
        resolverCondicao(comandoPor.condicao, *comandoIR.instrucaoEnquanto.comandosCondicao, ctx, comandoIR.instrucaoEnquanto.esquerda, comandoIR.instrucaoEnquanto.operador, comandoIR.instrucaoEnquanto.direita);

        ctx.marcarLaco(marcaCorpo); // a variável do inicio sobrevive ao "pare": quem libera é o fim do "por"
        gerarBlocoComandos(*comandoPor.corpo, *comandoIR.instrucaoEnquanto.corpo, ctx);
        ctx.marcasLaco.tam = tamLacos;
        emitirLiberacoesDeEscopo(marcaCorpo, true, *comandoIR.instrucaoEnquanto.corpo, ctx);
        gerarBlocoComandos(*comandoPor.passo, *comandoIR.instrucaoEnquanto.passo, ctx);
    } catch(...) {
        ctx.marcasLaco.tam = tamLacos;
        // erro na condição(o resto já se recupera por comando): fecha o escopo do "por" antes de repassar, senão a variável do inicio vazaria pro bloco de fora
        ctx.variaveisLocais.fecharEscopo(marca);
        ctx.liberarSlot.tam = marcaPor;
        throw;
    }
    ctx.variaveisLocais.fecharEscopo(marca);
    saida.empurrar(comandoIR);
    emitirLiberacoesDeEscopo(marcaPor, true, saida, ctx);
}

// "pare;": sai do laço mais interno. Libera os espaços por valor declarados desde o início do corpo(sem tirá-los da lista: o fim normal do bloco ainda os libera no caminho sem "pare") e salta pro fim do laço.
inline void GeradorIR::gerarPare(Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(ctx.marcasLaco.tam == 0) falhar("'pare' só vale dentro de um laço");
    emitirLiberacoesDeEscopo(ctx.marcasLaco[ctx.marcasLaco.tam - 1], false, saida, ctx);
    int marcaTentar = ctx.marcasLacoTentar[ctx.marcasLaco.tam - 1];
    if(ctx.posTentar.tam > marcaTentar) emitirDesempilharTentar(marcaTentar, saida, ctx);
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::PARE;
    saida.empurrar(comandoIR);
}

// "continue;": volta pro teste do laço mais interno(no "por", passando pelo passo). Libera e desempilha os "tentar" igual ao "pare".
inline void GeradorIR::gerarContinue(Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(ctx.marcasLaco.tam == 0) falhar("'continue' só vale dentro de um laço");
    emitirLiberacoesDeEscopo(ctx.marcasLaco[ctx.marcasLaco.tam - 1], false, saida, ctx);
    int marcaTentar = ctx.marcasLacoTentar[ctx.marcasLaco.tam - 1];
    if(ctx.posTentar.tam > marcaTentar) emitirDesempilharTentar(marcaTentar, saida, ctx);
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::CONTINUE;
    saida.empurrar(comandoIR);
}

// "apagar alvo;": chama "Nome_liberar(alvo)"(se existir) e devolve a casca com "mliberar". Se o alvo é um temporário
// (ex: "apagar a + b;"), tira ele da lista de temporários: senão o fim do comando liberaria a mesma casca duas vezes.
inline void GeradorIR::gerarApagar(const ComandoApagar& comando, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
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

// tira o contexto de posTentar[indice] da pilha de exceções, sem saltar
inline void GeradorIR::emitirDesempilharTentar(int indice, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    saida.empurrar(montarTentar(ComandoIR::Tipo::TENTAR_DESEMPILHAR, 0, ctx.posTentar[indice], -1));
}

// "tentar { corpo } pegar(Nome* e) { ... }": marcadores planos no mesmo bloco(ver InstrucaoTentar).
// O corpo roda com o contexto empilhado; dentro do "pegar" ele já saiu da pilha, então um "lancar" ali vai pro "tentar" de fora.
inline void GeradorIR::gerarTentar(const ComandoTentar& comando, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    int idEspaco = obterIdEspaco(comando.nomeEspaco);
    int id = contadorSimbolos++;
    int pos = bytesArraysAtual;
    bytesArraysAtual += TAM_CONTEXTO_TENTAR;
    usaTentarAtual = true;
    usaExcecaoAtual = true;
    int marcaTentar = ctx.posTentar.tam;
    saida.empurrar(montarTentar(ComandoIR::Tipo::TENTAR_ENTRAR, id, pos, -1));
    ctx.posTentar.empurrar(pos);
    int marca = ctx.variaveisLocais.abrirEscopo();
    int marcaLib = ctx.liberarSlot.tam;
    try {
        gerarBlocoComandos(*comando.corpo, saida, ctx);
        emitirLiberacoesDeEscopo(marcaLib, true, saida, ctx);
    } catch(...) {
        ctx.variaveisLocais.fecharEscopo(marca);
        ctx.liberarSlot.tam = marcaLib;
        ctx.posTentar.tam = marcaTentar;
        throw;
    }
    ctx.variaveisLocais.fecharEscopo(marca);
    ctx.posTentar.tam = marcaTentar;
    saida.empurrar(montarTentar(ComandoIR::Tipo::TENTAR_SAIR, id, pos, -1));

    int slot = ctx.variaveisLocais.proximoSlot++;
    saida.empurrar(montarTentar(ComandoIR::Tipo::TENTAR_PEGAR, id, pos, slot));
    ArgumentoIR variavel = argumentoSlot(slot, TipoVariavel::ESPACO_PONTEIRO);
    variavel.idEspaco = idEspaco;
    int marcaPegar = ctx.variaveisLocais.abrirEscopo();
    ctx.variaveisLocais.definirComSlot(comando.nomeVar, variavel, slot);
    int marcaLibPegar = ctx.liberarSlot.tam;
    try {
        gerarBlocoComandos(*comando.pegar, saida, ctx);
        emitirLiberacoesDeEscopo(marcaLibPegar, true, saida, ctx);
    } catch(...) {
        ctx.variaveisLocais.fecharEscopo(marcaPegar);
        ctx.liberarSlot.tam = marcaLibPegar;
        throw;
    }
    ctx.variaveisLocais.fecharEscopo(marcaPegar);
    saida.empurrar(montarTentar(ComandoIR::Tipo::TENTAR_FIM, id, pos, -1));
}

// "lancar expr;": expr é um objeto(Nome*). Quem captura é o dono e libera com "apagar".
inline void GeradorIR::gerarLancar(const ComandoLancar& comando, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR valor = resolverExpressao(comando.valor, saida, ctx);
    if(valor.tipo != ArgumentoIR::Tipo::REGISTRADOR || valor.idEspaco < 0) falhar("'lancar' só vale para um objeto (Nome*)");
    if(valor.espacoPorValor) falhar("'lancar' em variável por valor: use 'novo' ou um ponteiro");
    if(valor.ehTemporario) removerTemporario(valor.registrador, ctx);
    usaExcecaoAtual = true;
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::LANCAR;
    comandoIR.instrucaoLancar.valor = valor;
    saida.empurrar(comandoIR);
}