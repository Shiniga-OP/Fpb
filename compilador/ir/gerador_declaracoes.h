// compilador/ir/gerador_declaracoes.h
#pragma once
#include "geradorir.h"
#include "gerador_globais.h"

// "Nome x = { v1, v2 }" sem construtor: cada valor da lista vai pro campo de mesma posição do objeto já criado em "objeto".
inline void GeradorIR::gravarListaNosCampos(const DeclaracaoVariavel& decl, int idEspaco, const ArgumentoIR& objeto, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    const DeclaracaoEspaco& espaco = *espacos.declaracoes[idEspaco];
    for(size_t i = 0; i < espaco.campos.size(); i++) {
        int posCampo;
        TipoVariavel tipoCampo;
        posicaoDoCampo(idEspaco, espaco.campos[i].nome.c_str(), &posCampo, &tipoCampo);
        ArgumentoIR valor = resolverExpressao(decl.listaInicial[i], saida, ctx);
        valor = converterParaTipo(valor, tipoEhFlutuante(tipoCampo), larguraDoTipo(tipoCampo), saida, ctx);
        emitirEscritaCampo(objeto, posCampo, tipoCampo, valor, saida);
    }
}

// "int[N] v;" e "int[N] v = { ... };": reserva o array no frame e grava a lista(o que falta fica zero).
inline void GeradorIR::gerarDeclaracaoArray(const DeclaracaoVariavel& decl, int slot, ArgumentoIR referenciaSlot, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(decl.tamArray <= 0) falhar("Array precisa ter tamanho maior que zero");
    ctx.variaveisLocais.definirComSlot(decl.nome, referenciaSlot, slot);
    if(decl.tipo == TipoVariavel::ESPACO_PONTEIRO && referenciaSlot.idEspaco >= 0) {
        gerarDeclaracaoArrayEspaco(decl, slot, referenciaSlot, saida, ctx);
        return;
    }
    reservarNoFrame(decl.tamArray * larguraElementoApontado(decl.tipo), slot, saida);
    if(!decl.temLista) return;
    for(int i = 0; i < decl.tamArray; i++) {
        ArgumentoIR valor;
        if(i < (int)decl.listaInicial.size()) valor = resolverExpressao(decl.listaInicial[i], saida, ctx);
        else valor = imediatoInt(0);
        valor = converterParaTipo(valor, referenciaSlot.elementoFlutuante, referenciaSlot.larguraElemento, saida, ctx);
        if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) valor.larguraBytes = referenciaSlot.larguraElemento;
        empurrarEscritaIndexada(saida, referenciaSlot, imediatoInt(i), valor);
    }
}

// "Nome[N] v;" e "Nome[N] v = { {a, b}, {c, d} };" dentro de função: os N corpos ficam em sequência no frame e "v" guarda o endereço do primeiro("v[i]" anda de tamDoEspaco em tamDoEspaco).
// Cada campo é gravado na hora(o que a lista não cobre fica zero). Espaço com construtor, destrutor ou campo por valor não vale aqui: nenhum deles seria chamado.
inline void GeradorIR::gerarDeclaracaoArrayEspaco(const DeclaracaoVariavel& decl, int slot, ArgumentoIR referenciaSlot, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    int id = referenciaSlot.idEspaco;
    const DeclaracaoEspaco& espaco = *espacos.declaracoes[id];
    if(espaco.ehInterface) {
        falhar("'", espaco.nome, "' é #interface: não existe array de corpos dela");
    }
    if(temConstrutor(id) || espacoTemDestrutor(id)) {
        falhar("Array '", decl.nome, "': espaço '", espaco.nome, "' com construtor ou destrutor ainda não é suportado em array local");
    }
    if(decl.listaInicial.size() > (size_t)decl.tamArray) {
        falhar("Array '", decl.nome, "': a lista tem mais itens que o tamanho do array");
    }
    int total = totalCampos(id);
    reservarNoFrame(decl.tamArray * tamDoEspaco(id), slot, saida);
    for(int j = 0; j < decl.tamArray; j++) {
        const std::vector<Expressao>* itens = nullptr;
        if(j < (int)decl.listaInicial.size()) {
            if(decl.listaInicial[j].tipo != Expressao::Tipo::LISTA) {
                falhar("Array '", decl.nome, "': cada item do array de espaço precisa ser uma lista '{ ... }'");
            }
            itens = &decl.listaInicial[j].argumentosFuncao;
            if((int)itens->size() > total) {
                falhar("Array '", decl.nome, "': item com mais valores que os ", total, " campo(s) de '", espaco.nome, "'");
            }
        }
        ArgumentoIR elemento = enderecoDoElementoEspaco(referenciaSlot, imediatoInt(j), saida, ctx);
        emitirGravarTabela(elemento, id, saida, ctx);
        for(int k = 0; k < total; k++) {
            int posCampo;
            TipoVariavel tipoCampo;
            posicaoDoCampo(id, campoDoIndice(id, k).nome.c_str(), &posCampo, &tipoCampo);
            if(tipoCampo == TipoVariavel::ESPACO) {
                falhar("Array '", decl.nome, "': campo de espaço por valor ainda não é suportado em array local");
            }
            ArgumentoIR valor = itens && k < (int)itens->size() ? resolverExpressao((*itens)[k], saida, ctx) : imediatoInt(0);
            valor = converterParaTipo(valor, tipoEhFlutuante(tipoCampo), larguraDoTipo(tipoCampo), saida, ctx);
            emitirEscritaCampo(elemento, posCampo, tipoCampo, valor, saida);
        }
    }
}

// "Nome x;", "Nome x = expr;", "Nome x = { ... };": corpo no frame, tabela gravada, liberação agendada e depois o valor inicial.
inline void GeradorIR::gerarDeclaracaoEspaco(const DeclaracaoVariavel& decl, int slot, ArgumentoIR referenciaSlot, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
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
        ArgumentoIR valor = resolverExpressaoDeEspaco(decl.listaInicial[0], id, saida, ctx);
        // só na cópia: o "criar" precisa dos valores padrão intactos
        if(valor.tipo == ArgumentoIR::Tipo::REGISTRADOR && valor.idEspaco == id && !valor.ehTemporario) zerarAntesDeCopiar(referenciaSlot, id, saida);
        atribuirEspaco(referenciaSlot, valor, id, saida, ctx);
        return;
    }
    if(!decl.temLista) {
        int totalParametrosCriar = 0;
        if(funcoesUsuario.buscar(nomeCriar(id), &totalParametrosCriar) && totalParametrosCriar == 1) {
            emitirConstrutor(decl, id, saida, ctx);
            return;
        }
        zerarEspaco(referenciaSlot, id, saida);
        return;
    }
    gravarListaNosCampos(decl, id, referenciaSlot, saida, ctx);
}

// "Nome* x = { ... };": aloca o corpo no heap e inicia com o construtor ou com um valor por campo.
inline void GeradorIR::gerarDeclaracaoPonteiroEspaco(const DeclaracaoVariavel& decl, int slot, ArgumentoIR referenciaSlot, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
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
    gravarListaNosCampos(decl, id, referenciaSlot, saida, ctx);
}

// variável de valor(int, car, flu, ponteiro...) com "valorInicial": o valor vira escrita no slot, ou constante se for 'final'.
inline void GeradorIR::gerarDeclaracaoEscalar(const DeclaracaoVariavel& decl, int slot, ArgumentoIR referenciaSlot, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR valor = resolverExpressao(decl.valorInicial, saida, ctx);
    bool adotarTemporario = valor.tipo == ArgumentoIR::Tipo::REGISTRADOR && valor.ehTemporario;
    int slotTemporario = valor.registrador;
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
    // a variável virou dona do objeto: o temporário não pode ser liberado no fim do comando
    if(adotarTemporario) removerTemporario(slotTemporario, ctx);
}

inline void GeradorIR::gerarDeclaracaoVariavel(const DeclaracaoVariavel& decl, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    int slot = ctx.variaveisLocais.proximoSlot++;
    ArgumentoIR referenciaSlot = argumentoSlot(slot, decl.tipo);
    if(!decl.nomeEspaco.empty()) referenciaSlot.idEspaco = obterIdEspaco(decl.nomeEspaco.c_str());
    if(decl.ehArray) {
        gerarDeclaracaoArray(decl, slot, referenciaSlot, saida, ctx);
    } else if(decl.tipo == TipoVariavel::ESPACO) {
        gerarDeclaracaoEspaco(decl, slot, referenciaSlot, saida, ctx);
    } else if(decl.tipo == TipoVariavel::ESPACO_PONTEIRO && decl.temLista) {
        gerarDeclaracaoPonteiroEspaco(decl, slot, referenciaSlot, saida, ctx);
    } else if(decl.ehChamadaSistema) {
        ctx.variaveisLocais.definirComSlot(decl.nome, referenciaSlot, slot);
        empurrarChamadaSistema(saida, resolverArgumentosSistema(decl.chamadaSistemaInicial, saida, ctx), slot);
    } else {
        gerarDeclaracaoEscalar(decl, slot, referenciaSlot, saida, ctx);
    }
}

inline void GeradorIR::recuperarDeclaracao(const Comando& comando, int marcaSaida, int marcaTemp, int slotAntes, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    saida.resize(marcaSaida);
    ctx.truncarTemp(marcaTemp);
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

// "Nome_criar(variavel, args...)": a variável já precisa estar definida na tabela
inline void GeradorIR::emitirConstrutor(const DeclaracaoVariavel& decl, int idEspaco, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    std::string criar = nomeCriar(idEspaco);
    std::vector<Expressao> args;
    Expressao este;
    este.tipo = Expressao::Tipo::IDENTIFICADOR;
    este.valor = decl.nome;
    args.push_back(este);
    for(size_t i = 0; i < decl.listaInicial.size(); i++) args.push_back(decl.listaInicial[i]);
    ComandoIR comando = montarChamada(criar.c_str(), {});
    resolverArgumentosChamada(criar.c_str(), args, comando.chamadaFuncaoUsuario.argumentos, saida, ctx);
    saida.push_back(std::move(comando));
}

// cada campo por valor("Nome campo;") do objeto começa assim que o corpo existe, antes do construtor do objeto: grava a tabela dele, chama o construtor
// sem argumentos(se tiver) ou zera os campos. Em criarCopiaEspaco(iniciarInternosZerados) só zera, porque a cópia que vem depois sobrescreve tudo.
inline void GeradorIR::iniciarCamposInternos(const ArgumentoIR& objeto, int idEspaco, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    int total = totalCampos(idEspaco);
    for(int i = 0; i < total; i++) {
        const CampoEspaco& campo = campoDoIndice(idEspaco, i);
        if(campo.tipo != TipoVariavel::ESPACO) continue;
        int posCampo;
        TipoVariavel tipoCampo;
        posicaoDoCampo(idEspaco, campo.nome.c_str(), &posCampo, &tipoCampo);
        int idInterno = obterIdEspaco(campo.nomeEspaco.c_str());
        ArgumentoIR interno = enderecoDoCampoEspaco(objeto, posCampo, idInterno, saida, ctx);
        emitirGravarTabela(interno, idInterno, saida, ctx);
        std::string criar = nomeCriar(idInterno);
        int totalParametros = 0;
        if(!iniciarInternosZerados && funcoesUsuario.buscar(criar, &totalParametros) && totalParametros == 1) {
            emitirChamada(criar.c_str(), {interno}, saida);
        } else {
            zerarEspaco(interno, idInterno, saida);
        }
    }
}

// método marcado "@lista" da classe(ou de uma base). "nomeMetodo" recebe o nome dele(sem o prefixo da classe).
inline bool GeradorIR::buscarMetodoLista(int idEspaco, std::string& nomeMetodo) {
    for(int id = idEspaco; id >= 0; id = baseDoEspaco(id)) {
        const DeclaracaoEspaco& espaco = *espacos.declaracoes[id];
        for(size_t i = 0; i < espaco.metodos.size(); i++) {
            if(!espaco.metodos[i].ehLista) continue;
            nomeMetodo = espaco.metodos[i].nome;
            return true;
        }
    }
    return false;
}

// "Nome x = { a, b };" vale como lista de elementos quando a classe(ou uma base) tem um método "@lista". Senão continua sendo construtor ou um valor por campo.
inline bool GeradorIR::aceitaListaDeElementos(int idEspaco) {
    std::string nomeMetodo;
    return buscarMetodoLista(idEspaco, nomeMetodo);
}

// começa o espaço como em "Nome x;"(construtor sem argumentos, se existir, senão zera os campos) e emite "nome.metodoLista(item)" por item.
// Item "{...}" vira uma variável oculta do tipo do parâmetro do método, construída do mesmo jeito(recursivo).
inline void GeradorIR::emitirListaElementos(const char* nome, const std::vector<Expressao>& itens, int idEspaco, const ArgumentoIR& destino, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    int totalParametrosCriar = 0;
    if(funcoesUsuario.buscar(nomeCriar(idEspaco), &totalParametrosCriar) && totalParametrosCriar == 1) {
        DeclaracaoVariavel semArgumentos;
        semArgumentos.nome = nome;
        emitirConstrutor(semArgumentos, idEspaco, saida, ctx);
    } else {
        zerarEspaco(destino, idEspaco, saida);
    }
    std::string nomeMetodo;
    buscarMetodoLista(idEspaco, nomeMetodo);
    std::string nomeFuncao;
    buscarMetodo(idEspaco, nomeMetodo.c_str(), nomeFuncao);
    const DeclaracaoFuncao* declaracao = nullptr;
    corposFuncoesUsuario.buscar(nomeFuncao, &declaracao);
    std::string nomeChamada = std::string(nome) + "." + nomeMetodo;
    for(size_t i = 0; i < itens.size(); i++) {
        ChamadaFuncao chamada;
        chamada.nome = nomeChamada;
        Expressao identificador;
        bool oculto = itens[i].tipo == Expressao::Tipo::LISTA;
        if(oculto) {
            if(!declaracao || declaracao->parametros[1].tipo != TipoVariavel::ESPACO || declaracao->parametros[1].nomeEspaco.empty()) {
                falhar("Item '{ ... }' só vale quando o parâmetro de '", nomeFuncao, "' é um espaço por valor");
            }
            std::string nomeOculto = "#lista" + std::to_string(contadorSimbolos++);
            DeclaracaoVariavel oculta;
            oculta.tipo = TipoVariavel::ESPACO;
            oculta.nome = nomeOculto;
            oculta.nomeEspaco = declaracao->parametros[1].nomeEspaco;
            oculta.listaInicial = itens[i].argumentosFuncao;
            oculta.temLista = true;
            gerarDeclaracaoVariavel(oculta, saida, ctx);
            identificador.tipo = Expressao::Tipo::IDENTIFICADOR;
            identificador.valor = nomeOculto;
            chamada.argumentos.push_back(identificador);
        } else {
            chamada.argumentos.push_back(itens[i]);
        }
        gerarChamadaFuncao(chamada, saida, ctx);
    }
}

// valor inicial de uma global escalar no formato do .data: inteiro, ou padrão de bits pra flu/dobro.
// Texto e "novo" valem 0 aqui: o endereço é gravado em _iniciar_globais.
inline long GeradorIR::valorInicialGlobal(const DeclaracaoVariavel& g) {
    if(g.valorInicial.tipo != Expressao::Tipo::NUMERO_LITERAL && g.valorInicial.tipo != Expressao::Tipo::DECIMAL_LITERAL) return 0;
    return valorConstanteGlobal(g.valorInicial, g.tipo);
}

// literal numérico no formato do .data pro tipo dado(de valor, não de ponteiro): inteiro, ou padrão de bits pra flu/dobro.
inline long GeradorIR::valorConstanteGlobal(const Expressao& expressao, TipoVariavel tipo) {
    const std::string& texto = expressao.valor;
    if(!tipoEhFlutuante(tipo)) return atol(texto.c_str());
    double d = strtod(texto.c_str(), nullptr);
    if(larguraDoTipo(tipo) == 4) {
        float f = (float)d;
        unsigned int bits;
        memcpy(&bits, &f, 4);
        return (long)bits;
    }
    long bits;
    memcpy(&bits, &d, 8);
    return bits;
}

// "estatico int[N] v;" ou "estatico int[N] v = { ... };": registra o array no .data(com valores) ou .bss(sem valores, zerado). Os elementos que a lista não cobre ficam zero.
inline void GeradorIR::registrarArrayGlobal(const DeclaracaoVariavel& g, const std::string& simbolo) {
    if(temGlobal(globais, simbolo)) return;
    TipoVariavel tipoElemento = infoTipo(g.tipo).elemento;
    VariavelGlobalIR global;
    global.simbolo = simbolo;
    global.largura = larguraElementoApontado(g.tipo);
    global.valorInicial = 0;
    global.ehArray = true;
    global.quantidade = g.tamArray;
    global.alinhamento = g.alinhamento;
    int totalValores = tipoElemento == TipoVariavel::CAR_PONTEIRO ? 0 : (int)g.listaInicial.size(); // array de textos(car*[N]) começa zerado(.bss): os endereços entram em _iniciar_globais
    if(totalValores > 0) {
        global.valores.resize(totalValores);
        global.simbolosValores.resize(totalValores);
        for(int i = 0; i < totalValores; i++) {
            if(ehEnderecoDeFuncao(g.listaInicial[i])) {
                // "@funcao": o endereço é constante de link, vai como ".quad funcao" no .data
                global.valores[i] = 0;
                global.simbolosValores[i] = g.listaInicial[i].esquerda->valor;
                continue;
            }
            global.valores[i] = valorConstanteGlobal(g.listaInicial[i], tipoElemento);
        }
    }
    globais.push_back(std::move(global));
}