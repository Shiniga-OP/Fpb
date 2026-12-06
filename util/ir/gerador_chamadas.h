// util/ir/gerador_chamadas.h
#pragma once
#include "geradorir.h"

// "nome.metodo()" com "nome" campo de "este"(e não variável local): preenche "base" com "nome" e devolve true. A chamada vira "este.nome.metodo()".
inline bool GeradorIR::receptorEhCampoDeEste(const char* nome, std::string& base, ContextoFuncao& ctx) {
    const char* ponto = strchr(nome, '.');
    if(!ponto || ponto == nome) return false;
    base.assign(nome, ponto - nome);
    ArgumentoIR local;
    ArgumentoIR este;
    return !ctx.variaveisLocais.buscar(base.c_str(), &local) && ctx.variaveisLocais.buscar("este", &este) && este.idEspaco >= 0 && existeCampo(este.idEspaco, base.c_str());
}

// "nome(argumentos)" de função de usuário, método(por tabela, interface ou direto), função por endereço. Como comando(comoValor=false) o retorno é
// descartado e a função pode ser "nulo"; dentro de expressão(comoValor=true) o retorno vai pra *resultado. Os comandos auxiliares dos argumentos
// vão em "saida", antes do comando da chamada.
inline void GeradorIR::resolverChamada(const char* nome, const Vetor<Expressao>& argumentos, bool comoValor, ArgumentoIR* resultado, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(nome[0] == '.') {
        // "X.metodo(args)" com X qualquer expressão: o receptor vem em argumentos[0]
        std::string nomeOculto = ocultarReceptor(nome, argumentos[0], saida, ctx);
        Vetor<Expressao> restantes;
        restantes.iniciar();
        for(int i = 1; i < argumentos.tam; i++) restantes.empurrar(argumentos[i]);
        resolverChamada(nomeOculto.c_str(), restantes, comoValor, resultado, saida, ctx);
        restantes.liberar();
        return;
    }
    std::string baseEste;
    if(receptorEhCampoDeEste(nome, baseEste, ctx)) {
        // "p.metodo(args)" com "p" campo de "este": reescreve como "este.p.metodo(args)"(forma ".metodo" com o receptor em argumentos[0])
        Expressao receptor = criarAcessoCampo("este", baseEste.c_str());
        Vetor<Expressao> reescritos;
        reescritos.iniciar();
        reescritos.empurrar(receptor);
        for(int i = 0; i < argumentos.tam; i++) reescritos.empurrar(argumentos[i]);
        resolverChamada(strchr(nome, '.'), reescritos, comoValor, resultado, saida, ctx);
        receptor.liberar();
        reescritos.liberar();
        return;
    }
    ArgumentoIR viaTabela;
    if(chamarPorInterface(nome, argumentos, comoValor, &viaTabela, saida, ctx) || chamarPorTabela(nome, argumentos, comoValor, &viaTabela, saida, ctx)) {
        if(comoValor) *resultado = viaTabela;
        return;
    }
    std::string nomeMetodo;
    Vetor<Expressao> novos;
    novos.iniciar();
    if(desdobrarChamadaMetodo(nome, argumentos, nomeMetodo, novos, ctx)) {
        resolverChamada(nomeMetodo.c_str(), novos, comoValor, resultado, saida, ctx);
        liberarDesdobramento(novos, argumentos.tam);
        return;
    }
    novos.liberar();
    int totalParametrosEsperado;
    if(!funcoesUsuario.buscar(nome, &totalParametrosEsperado)) {
        // não é função de usuário: pode ser uma variável que guarda um endereço("f();" com "nulo* f = @(endereco);"). O retorno é tratado como longo(8 bytes).
        ComandoIR comandoIndireto;
        comandoIndireto.tipo = ComandoIR::Tipo::CHAMADA_FUNCAO_USUARIO;
        comandoIndireto.chamadaFuncaoUsuario.iniciar();
        if(!prepararChamadaIndireta(nome, argumentos, comandoIndireto.chamadaFuncaoUsuario, saida, ctx)) {
            falhar("Função '", nome, "' não foi declarada (faltou #incluir a biblioteca correta?)");
        }
        if(comoValor) {
            int slotIndireto = ctx.variaveisLocais.proximoSlot++;
            comandoIndireto.chamadaFuncaoUsuario.capturaResultado = true;
            comandoIndireto.chamadaFuncaoUsuario.slotDestino = slotIndireto;
            comandoIndireto.chamadaFuncaoUsuario.resultadoLargura = 8;
            *resultado = argumentoSlotLargura(slotIndireto, 8);
        }
        saida.empurrar(comandoIndireto);
        return;
    }
    TipoRetorno tipoRetorno;
    funcoesUsuario.buscarTipoRetorno(nome, &tipoRetorno);
    if(comoValor && tipoRetorno.ehNulo) falhar("Função '", nome, "' é 'nulo' e não pode ser usada como valor de expressão");
    ComandoIR comandoIR = montarChamada(nome, {});
    resolverArgumentosChamada(nome, argumentos, comandoIR.chamadaFuncaoUsuario.argumentos, saida, ctx);
    if(comoValor && tentarAvaliarFinal(nome, comandoIR.chamadaFuncaoUsuario.argumentos, resultado)) {
        comandoIR.liberar();
        return;
    }
    if(comoValor) *resultado = capturarChamada(comandoIR, tipoRetorno.tipo, saida, ctx); // relevante se o retorno for usado como ponteiro indexado(ex: "malocar(10)[0]")
    else saida.empurrar(comandoIR);
}

// "nome(args);" como comando de topo: valor de retorno descartado.
inline void GeradorIR::gerarChamadaFuncao(const ChamadaFuncao& chamada, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    resolverChamada(chamada.nome, chamada.argumentos, false, nullptr, saida, ctx);
}

// lê o endereço de 8 bytes na posição "pos" do que "base" aponta
inline ArgumentoIR GeradorIR::lerPosTabela(const ArgumentoIR& base, int pos, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    int slot = ctx.variaveisLocais.proximoSlot++;
    ComandoIR comando;
    comando.tipo = ComandoIR::Tipo::LEITURA_INDEXADA;
    comando.instrucaoLeituraIndexada.slotDestino = slot;
    comando.instrucaoLeituraIndexada.ponteiro = copiarArgumento(base);
    comando.instrucaoLeituraIndexada.ponteiro.larguraElemento = 8;
    comando.instrucaoLeituraIndexada.indice = imediatoInt(pos);
    saida.empurrar(comando);
    ArgumentoIR lido = argumentoSlotLargura(slot, 8);
    lido.ehPonteiro = true;
    lido.larguraElemento = 8;
    return lido;
}

// "nome.metodo(args)" com "nome" do tipo "Interface*"(#interface): carrega a tabela(obj[0]), a função(tabela[pos]) e chama por endereço com "nome" como
// primeiro argumento. A posição é a ordem de declaração do método na interface. Devolve false se "nome" não é uma interface(segue o caminho normal).
// Empurra o comando em "saida"; com "comoValor" devolve o retorno em "resultado".
inline bool GeradorIR::chamarPorInterface(const char* nome, const Vetor<Expressao>& argumentos, bool comoValor, ArgumentoIR* resultado, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    const char* ponto = strchr(nome, '.');
    if(!ponto || ponto == nome) return false;
    std::string base(nome, ponto - nome);
    std::string metodo = ponto + 1;
    ArgumentoIR variavel;
    int id = -1;
    if(ctx.variaveisLocais.buscar(base.c_str(), &variavel)) id = variavel.idEspaco;
    else id = idEspacoDaGlobal(base.c_str());
    if(id < 0 || !espacos.declaracoes[id]->ehInterface) return false;
    const DeclaracaoEspaco& espaco = *espacos.declaracoes[id];
    int pos = -1;
    for(int i = 0; i < espaco.metodos.tam; i++) {
        if(strcmp(espaco.metodos[i].nome, metodo.c_str()) == 0) {
            pos = i;
            break;
        }
    }
    if(pos < 0) falhar("A interface '", espaco.nome, "' não tem o método '", metodo, "'");
    std::string nomeFuncao = juntar(espaco.nome, "_", metodo);
    TipoRetorno tipoRetorno;
    funcoesUsuario.buscarTipoRetorno(nomeFuncao.c_str(), &tipoRetorno);
    if(comoValor && tipoRetorno.ehNulo) falhar("O método '", nomeFuncao, "' é 'nulo' e não pode ser usado como valor de expressão");

    if(espaco.metodos[pos].ehConsulta && argumentos.tam == 1 && argumentos[0].tipo == Expressao::Tipo::IDENTIFICADOR) {
        // "obj.obterInterface(Tipo)": o iid vem do próprio Tipo e o resultado é o ponteiro já tipado(0 se a chamada falhou)
        int idAlvo = espacos.buscar(argumentos[0].valor);
        ArgumentoIR local;
        if(idAlvo >= 0 && espacos.declaracoes[idAlvo]->temIid && !ctx.variaveisLocais.buscar(argumentos[0].valor, &local)) {
            Expressao esteConsulta = criarIdentificador(base.c_str());
            ArgumentoIR objeto;
            try {
                objeto = resolverExpressao(esteConsulta, saida, ctx);
            } catch(...) {
                free(esteConsulta.valor);
                throw;
            }
            free(esteConsulta.valor);
            ArgumentoIR tabela = lerPosTabela(objeto, 0, saida, ctx);
            ArgumentoIR funcao = lerPosTabela(tabela, pos, saida, ctx);
            int slotBuffer = ctx.variaveisLocais.proximoSlot++;
            reservarNoFrame(8, slotBuffer, saida);
            ArgumentoIR buffer = argumentoSlotLargura(slotBuffer, 8);
            buffer.larguraElemento = 8;
            buffer.elementoSinalizado = true;
            ComandoIR zerar;
            zerar.tipo = ComandoIR::Tipo::ESCRITA_INDEXADA;
            zerar.instrucaoEscritaIndexada.ponteiro = copiarArgumento(buffer);
            zerar.instrucaoEscritaIndexada.indice = imediatoInt(0);
            zerar.instrucaoEscritaIndexada.valor = imediatoInt(0);
            zerar.instrucaoEscritaIndexada.valor.larguraBytes = 8;
            saida.empurrar(zerar);
            ComandoIR chamada;
            chamada.tipo = ComandoIR::Tipo::CHAMADA_FUNCAO_USUARIO;
            chamada.chamadaFuncaoUsuario.iniciar();
            chamada.chamadaFuncaoUsuario.indireta = true;
            chamada.chamadaFuncaoUsuario.enderecoAlvo = funcao;
            chamada.chamadaFuncaoUsuario.argumentos.empurrar(objeto);
            chamada.chamadaFuncaoUsuario.argumentos.empurrar(enderecoDoIid(idAlvo, saida, ctx));
            chamada.chamadaFuncaoUsuario.argumentos.empurrar(copiarArgumento(buffer));
            saida.empurrar(chamada);
            ArgumentoIR lido = lerPosTabela(buffer, 0, saida, ctx);
            lido.idEspaco = idAlvo;
            if(comoValor) *resultado = lido;
            return true;
        }
    }

    return emitirChamadaTabela(base, argumentos, pos, nomeFuncao, comoValor, resultado, saida, ctx);
}

// preenche "chamada" como chamada por endereço: lê a tabela(objeto[0]) e a função(tabela[pos]). Os argumentos são do chamador.
inline void GeradorIR::preencherChamadaTabela(const ArgumentoIR& objeto, int pos, InstrucaoChamadaFuncaoUsuario& chamada, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR tabela = lerPosTabela(objeto, 0, saida, ctx);
    chamada.indireta = true;
    chamada.enderecoAlvo = lerPosTabela(tabela, pos, saida, ctx);
}

// "base.metodo(argumentos)" por endereço: o receptor "base" vira o primeiro argumento, a função vem de tabela[pos]. "nomeFuncao" só dá a assinatura
// (parâmetros e retorno): quem sobrepõe tem a mesma. Usada pelas interfaces e pelos métodos sobrepostos.
inline bool GeradorIR::emitirChamadaTabela(const std::string& base, const Vetor<Expressao>& argumentos, int pos, const std::string& nomeFuncao, bool comoValor, ArgumentoIR* resultado, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    TipoRetorno tipoRetorno;
    funcoesUsuario.buscarTipoRetorno(nomeFuncao.c_str(), &tipoRetorno);
    if(comoValor && tipoRetorno.ehNulo) falhar("O método '", nomeFuncao, "' é 'nulo' e não pode ser usado como valor de expressão");
    Vetor<Expressao> args;
    args.iniciar();
    Expressao este = criarIdentificador(base.c_str());
    args.empurrar(este);
    for(int i = 0; i < argumentos.tam; i++) args.empurrar(argumentos[i]);

    ComandoIR comando;
    comando.tipo = ComandoIR::Tipo::CHAMADA_FUNCAO_USUARIO;
    comando.chamadaFuncaoUsuario.iniciar();
    try {
        ArgumentoIR objeto = resolverExpressao(args[0], saida, ctx);
        preencherChamadaTabela(objeto, pos, comando.chamadaFuncaoUsuario, saida, ctx);
        resolverArgumentosChamada(nomeFuncao.c_str(), args, comando.chamadaFuncaoUsuario.argumentos, saida, ctx);
    } catch(...) {
        free(este.valor);
        args.liberar();
        throw;
    }
    free(este.valor);
    args.liberar();
    int totalInteiros = 0;
    int totalFlutuantes = 0;
    for(int i = 0; i < comando.chamadaFuncaoUsuario.argumentos.tam; i++) {
        if(comando.chamadaFuncaoUsuario.argumentos[i].ehFlutuante) totalFlutuantes++;
        else totalInteiros++;
    }
    if(totalInteiros > 8 || totalFlutuantes > 8) {
        falhar("Chamada por '", nomeFuncao, "' aceita no máximo 8 argumentos inteiros e 8 flutuantes");
    }
    if(comoValor) *resultado = capturarChamada(comando, tipoRetorno.tipo, saida, ctx);
    else saida.empurrar(comando);
    return true;
}

// "nome.metodo(args)" com "nome" uma variável de espaço e "metodo" sobreposto por alguma subclasse do tipo declarado de "nome": despacho pela tabela do objeto.
// Devolve false(segue o caminho de chamada direta) se: "nome" não é variável de espaço, é #interface(chamarPorInterface cuida), é espaço por valor local
// (o tipo é exato, então a chamada direta já está certa) ou ninguém abaixo do tipo declarado sobrepõe o método.
inline bool GeradorIR::chamarPorTabela(const char* nome, const Vetor<Expressao>& argumentos, bool comoValor, ArgumentoIR* resultado, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    const char* ponto = strchr(nome, '.');
    if(!ponto || ponto == nome) return false;
    std::string base(nome, ponto - nome);
    std::string metodo = ponto + 1;
    ArgumentoIR variavel;
    int id = -1;
    if(ctx.variaveisLocais.buscar(base.c_str(), &variavel)) {
        if(variavel.espacoPorValor) return false;
        id = variavel.idEspaco;
    } else {
        id = idEspacoDaGlobal(base.c_str());
    }
    if(id < 0 || espacos.declaracoes[id]->ehInterface) return false;
    if(!metodoEhSobreposto(id, metodo.c_str())) return false;
    std::string nomeFuncao;
    if(!buscarMetodo(id, metodo.c_str(), nomeFuncao)) return false; // método inexistente: o caminho direto dá o erro
    int pos = posicaoNaTabela(id, metodo.c_str());
    if(pos < 0) return false;
    return emitirChamadaTabela(base, argumentos, pos, nomeFuncao, comoValor, resultado, saida, ctx);
}

// "X.metodo(args)" com X qualquer expressão (o parser manda ".metodo" e X em argumentos[0]): resolve X uma vez, guarda numa
// variável oculta e devolve "oculta.metodo", que segue o caminho normal de desdobrarChamadaMetodo.
inline std::string GeradorIR::ocultarReceptor(const char* nome, const Expressao& receptor, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR valor = resolverExpressao(receptor, saida, ctx);
    if(valor.tipo != ArgumentoIR::Tipo::REGISTRADOR || valor.idEspaco < 0) {
        falhar("O valor à esquerda de '", nome, "' não é um espaço, não tem métodos");
    }
    std::string oculto = "$r" + std::to_string(valor.registrador);
    ctx.variaveisLocais.definirComSlot(oculto.c_str(), valor, valor.registrador);
    return oculto + nome;
}

// "nome.metodo(args)": se "nome" é uma variável de espaço, vira "Classe_metodo(nome, args)"; se "nome" é o nome de um espaço(classe), vira
// "Classe_metodo(args)"(método estático). Devolve false se "nome" não tem '.'(chamada normal). "novos" já deve estar iniciado: recebe cópias
// rasas das expressões(não é dono delas, só do identificador injetado, ver liberarDesdobramento).
inline bool GeradorIR::desdobrarChamadaMetodo(const char* nome, const Vetor<Expressao>& argumentos, std::string& nomeFuncao, Vetor<Expressao>& novos, ContextoFuncao& ctx) {
    const char* ponto = strchr(nome, '.');
    if(!ponto) return false;
    std::string base(nome, ponto - nome);
    std::string metodo = ponto + 1;
    ArgumentoIR variavel;
    bool ehVariavel = ctx.variaveisLocais.buscar(base.c_str(), &variavel);
    if(!ehVariavel) {
        int idGlobal = idEspacoDaGlobal(base.c_str());
        if(idGlobal >= 0) {
            variavel = argumentoSlotLargura(0, 8); // só carrega o idEspaco: o "este" é lido da global por resolverExpressao
            variavel.idEspaco = idGlobal;
            ehVariavel = true;
        }
    }
    if(ehVariavel) {
        if(variavel.idEspaco < 0) {
            falhar("Variável '", base, "' não é um espaço, não tem métodos");
        }
        if(!buscarMetodo(variavel.idEspaco, metodo.c_str(), nomeFuncao)) {
            nomeFuncao = std::string(espacos.declaracoes[variavel.idEspaco]->nome) + "_" + metodo;
        }
        Expressao este = criarIdentificador(base.c_str());
        novos.empurrar(este);
    } else {
        int idClasse = espacos.buscar(base.c_str());
        if(idClasse < 0) {
            falhar("'", base, "' não é uma variável nem uma classe");
        }
        if(!buscarMetodo(idClasse, metodo.c_str(), nomeFuncao)) nomeFuncao = base + "_" + metodo;
    }
    for(int i = 0; i < argumentos.tam; i++) novos.empurrar(argumentos[i]);
    return true;
}

// libera o que desdobrarChamadaMetodo criou: o identificador injetado(se houve) e o vetor. As demais expressões são do chamador.
inline void GeradorIR::liberarDesdobramento(Vetor<Expressao>& novos, int totalOriginal) {
    if(novos.tam > totalOriginal) free(novos[0].valor);
    novos.liberar();
}

// valida a contagem de argumentos contra a assinatura de "nome" e resolve todos pra "destino"(usada por
// gerarChamadaFuncao e resolverChamadaFuncaoComoValor). Função variádica("longo... args" no fim): os argumentos fixos
// são resolvidos normalmente, e os extras são empacotados num array de longo(8 bytes cada) na área de arrays do frame;
// o endereço desse array vira o último argumento. Cada extra é gravado logo depois de resolvido, então chamadas dentro
// dos argumentos funcionam. Os comandos auxiliares vão em "saida", antes do comando da chamada.
inline void GeradorIR::resolverArgumentosChamada(const char* nome, const Vetor<Expressao>& argumentos, Vetor<ArgumentoIR>& destino, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    int totalParametros = 0;
    funcoesUsuario.buscar(nome, &totalParametros);
    bool variadica = funcoesUsuario.ehVariadica(nome);
    int fixos = variadica ? totalParametros - 1 : totalParametros;
    bool contagemOk = variadica ? (argumentos.tam >= fixos) : (argumentos.tam == fixos);
    if(!contagemOk) {
        falhar("Função '", nome, "' espera ", (variadica ? "pelo menos " : ""), fixos, " argumento(s), recebeu ", argumentos.tam);
    }
    const DeclaracaoFuncao* declaracao = nullptr;
    corposFuncoesUsuario.buscar(nome, &declaracao);
    for(int j = 0; j < fixos; j++) {
        ArgumentoIR arg = resolverExpressao(argumentos[j], saida, ctx);
        if(declaracao) {
            arg = valorRepresentante(arg, declaracao->parametros[j].tipo, saida, ctx);
            arg = converterParaTipo(arg, tipoEhFlutuante(declaracao->parametros[j].tipo), larguraDoTipo(declaracao->parametros[j].tipo), saida, ctx);
        }
        if(declaracao && declaracao->parametros[j].tipo == TipoVariavel::ESPACO) {
            // parâmetro "Nome x"(por valor, como em C): a função recebe o endereço de uma CÓPIA no frame de quem chama.
            int idParametro = obterIdEspaco(declaracao->parametros[j].nomeEspaco);
            if(arg.tipo != ArgumentoIR::Tipo::REGISTRADOR || arg.idEspaco != idParametro) {
                falhar("Função '", nome, "': o argumento ", j + 1, " precisa ser um espaço do tipo esperado");
            }
            arg = criarCopiaEspaco(arg, idParametro, saida, ctx);
        }
        destino.empurrar(arg);
    }
    if(!variadica) return;

    int extras = argumentos.tam - fixos;
    int slot = ctx.variaveisLocais.proximoSlot++;
    reservarNoFrame(extras * 8, slot, saida); // 8 bytes por extra, como nos arrays declarados

    ArgumentoIR pacote = argumentoSlotLargura(slot, 8); // ponteiro pro array de longo: serve de base das escritas e de último argumento da chamada
    pacote.larguraElemento = 8;
    pacote.elementoSinalizado = true;

    for(int i = 0; i < extras; i++) {
        ArgumentoIR valor = resolverExpressao(argumentos[fixos + i], saida, ctx);
        if(valor.ehFlutuante) valor = converterParaTipo(valor, true, 8, saida, ctx); // como em C: flu nos extras vira dobro
        if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) valor.larguraBytes = 8; // monta o imediato direto em 64 bits
        empurrarEscritaIndexada(saida, copiarArgumento(pacote), imediatoInt(i), valor);
    }
    destino.empurrar(pacote);
}

// monta a chamada de uma função por endereço: "nome" é uma variável local de 8 bytes que guarda o endereço da função(ex: "nulo* f = @(endereco); f();").
// Devolve false se "nome" não é variável. Os argumentos vão em x0..x5, como no "bl"; não há assinatura pra conferir, então só o máximo de 6 é validado.
// O endereço fica em "enderecoAlvo" e a arquitetura emite "blr" em vez de "bl nome".
inline bool GeradorIR::prepararChamadaIndireta(const char* nome, const Vetor<Expressao>& argumentos, InstrucaoChamadaFuncaoUsuario& chamada, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR variavel;
    if(!ctx.variaveisLocais.buscar(nome, &variavel)) return false;
    if(variavel.larguraBytes != 8) {
        falhar("Variável '", nome, "' não pode ser chamada como função: precisa guardar um endereço de 8 bytes");
    }
    int totalInteiros = 0;
    int totalFlutuantes = 0;
    if(argumentos.tam > 16) {
        falhar("Chamada por '", nome, "' aceita no máximo 8 argumentos inteiros e 8 flutuantes");
    }
    chamada.indireta = true;
    chamada.enderecoAlvo = copiarArgumento(variavel);
    chamada.enderecoAlvo.ehPonteiro = variavel.ehPonteiro;
    for(int i = 0; i < argumentos.tam; i++) {
        ArgumentoIR arg = resolverExpressao(argumentos[i], saida, ctx);
        if(arg.ehFlutuante) totalFlutuantes++;
        else totalInteiros++;
        chamada.argumentos.empurrar(arg);
    }
    if(totalInteiros > 8 || totalFlutuantes > 8) {
        falhar("Chamada por '", nome, "' aceita no máximo 8 argumentos inteiros e 8 flutuantes");
    }
    return true;
}

// resolve "f(arg1, ...)" usada DENTRO de uma expressão(ex: "int x = f();"): exige função não-"nulo" e devolve uma referência REGISTRADOR pro slot do retorno.
inline ArgumentoIR GeradorIR::resolverChamadaFuncaoComoValor(const Expressao& expressao, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR resultado;
    resolverChamada(expressao.nomeFuncao, *expressao.argumentosFuncao, true, &resultado, saida, ctx);
    return resultado;
}