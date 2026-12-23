// compilador/ir/gerador_chamadas.h
#pragma once
#include "geradorir.h"

// "nome.metodo()" com "nome" campo de "este"(e não variável local): preenche "base" com "nome" e devolve true. A chamada vira "este.nome.metodo()".
inline bool GeradorIR::receptorEhCampoDeEste(const char* nome, std::string& base, ContextoFuncao& ctx) {
    const char* ponto = strchr(nome, '.');
    if(!ponto || ponto == nome) return false;
    base.assign(nome, ponto - nome);
    ArgumentoIR local;
    ArgumentoIR este;
    return !ctx.variaveisLocais.buscar(base, &local) && ctx.variaveisLocais.buscar("este", &este) && este.idEspaco >= 0 && existeCampo(este.idEspaco, base.c_str());
}

// "metodo()" sem receptor, dentro de um método: se "metodo" não é variável local e existe na classe de "este"(ou nas bases), vira "este.metodo()".
inline bool GeradorIR::metodoImplicitoDeEste(const char* nome, ContextoFuncao& ctx) {
    if(strchr(nome, '.')) return false;
    ArgumentoIR local;
    ArgumentoIR este;
    if(ctx.variaveisLocais.buscar(nome, &local)) return false;
    if(!ctx.variaveisLocais.buscar("este", &este) || este.idEspaco < 0) return false;
    std::string nomeFuncao;
    return buscarMetodo(este.idEspaco, nome, nomeFuncao);
}

inline void GeradorIR::resolverChamada(const char* nome, const std::vector<Expressao>& argumentos, bool comoValor, ArgumentoIR* resultado, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(nome[0] == '.') {
        std::string nomeOculto = ocultarReceptor(nome, argumentos[0], saida, ctx);
        std::vector<Expressao> restantes;
        for(size_t i = 1; i < argumentos.size(); i++) restantes.push_back(argumentos[i]);
        resolverChamada(nomeOculto.c_str(), restantes, comoValor, resultado, saida, ctx);
        return;
    }
    std::string baseEste;
    if(receptorEhCampoDeEste(nome, baseEste, ctx)) {
        Expressao receptor = criarAcessoCampo("este", baseEste);
        std::vector<Expressao> reescritos;
        reescritos.push_back(receptor);
        for(size_t i = 0; i < argumentos.size(); i++) reescritos.push_back(argumentos[i]);
        resolverChamada(strchr(nome, '.'), reescritos, comoValor, resultado, saida, ctx);
        return;
    }
    if(metodoImplicitoDeEste(nome, ctx)) {
        std::string nomeComEste = juntar("este.", nome);
        resolverChamada(nomeComEste.c_str(), argumentos, comoValor, resultado, saida, ctx);
        return;
    }
    ArgumentoIR viaTabela;
    if(chamarPorInterface(nome, argumentos, comoValor, &viaTabela, saida, ctx) || chamarPorTabela(nome, argumentos, comoValor, &viaTabela, saida, ctx)) {
        if(comoValor) *resultado = viaTabela;
        return;
    }
    std::string nomeMetodo;
    std::vector<Expressao> novos;
    if(desdobrarChamadaMetodo(nome, argumentos, nomeMetodo, novos, ctx)) {
        resolverChamada(nomeMetodo.c_str(), novos, comoValor, resultado, saida, ctx);
        return;
    }
    int totalParametrosEsperado;
    if(!funcoesUsuario.buscar(nome, &totalParametrosEsperado)) {
        ComandoIR comandoIndireto;
        comandoIndireto.tipo = ComandoIR::Tipo::CHAMADA_FUNCAO_USUARIO;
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
        saida.push_back(std::move(comandoIndireto));
        return;
    }
    TipoRetorno tipoRetorno;
    funcoesUsuario.buscarTipoRetorno(nome, &tipoRetorno);
    if(comoValor && tipoRetorno.ehNulo) falhar("Função '", nome, "' é 'nulo' e não pode ser usada como valor de expressão");
    ComandoIR comandoIR = montarChamada(nome, {});
    resolverArgumentosChamada(nome, argumentos, comandoIR.chamadaFuncaoUsuario.argumentos, saida, ctx);
    if(comoValor && tentarAvaliarFinal(nome, comandoIR.chamadaFuncaoUsuario.argumentos, resultado)) {
        return;
    }
    if(retornaEspacoPorValor(tipoRetorno)) {
        ArgumentoIR retornoEspaco = reservarRetornoEspaco(tipoRetorno, saida, ctx);
        comandoIR.chamadaFuncaoUsuario.argumentos.insert(comandoIR.chamadaFuncaoUsuario.argumentos.begin(), retornoEspaco);
        saida.push_back(std::move(comandoIR));
        if(comoValor) *resultado = retornoEspaco;
        return;
    }
    if(comoValor) {
        *resultado = capturarChamada(comandoIR, tipoRetorno.tipo, saida, ctx);
        // "Nome* f()": o valor sabe de qual espaço é, para permitir f().metodo() e f().campo
        if(!tipoRetorno.nomeEspaco.empty() && resultado->idEspaco < 0) resultado->idEspaco = obterIdEspaco(tipoRetorno.nomeEspaco.c_str());
    } else saida.push_back(std::move(comandoIR));
}

inline void GeradorIR::gerarChamadaFuncao(const ChamadaFuncao& chamada, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    resolverChamada(chamada.nome.c_str(), chamada.argumentos, false, nullptr, saida, ctx);
}

inline ArgumentoIR GeradorIR::lerPosTabela(const ArgumentoIR& base, int pos, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    int slot = ctx.variaveisLocais.proximoSlot++;
    ArgumentoIR ponteiro = base;
    ponteiro.larguraElemento = 8;
    empurrarLeituraIndexada(saida, slot, ponteiro, imediatoInt(pos));
    ArgumentoIR lido = argumentoSlotLargura(slot, 8);
    lido.ehPonteiro = true;
    lido.larguraElemento = 8;
    return lido;
}

inline bool GeradorIR::chamarPorInterface(const char* nome, const std::vector<Expressao>& argumentos, bool comoValor, ArgumentoIR* resultado, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    const char* ponto = strchr(nome, '.');
    if(!ponto || ponto == nome) return false;
    std::string base(nome, ponto - nome);
    std::string metodo = ponto + 1;
    ArgumentoIR variavel;
    int id = -1;
    if(ctx.variaveisLocais.buscar(base, &variavel)) id = variavel.idEspaco;
    else id = idEspacoDaGlobal(base.c_str());
    if(id < 0 || !espacos.declaracoes[id]->ehInterface) return false;
    const DeclaracaoEspaco& espaco = *espacos.declaracoes[id];
    int pos = -1;
    for(size_t i = 0; i < espaco.metodos.size(); i++) {
        if(espaco.metodos[i].nome == metodo) {
            pos = (int)i;
            break;
        }
    }
    if(pos < 0) falhar("A interface '", espaco.nome, "' não tem o método '", metodo, "'");
    std::string nomeFuncao = juntar(espaco.nome, "_", metodo);
    TipoRetorno tipoRetorno;
    funcoesUsuario.buscarTipoRetorno(nomeFuncao, &tipoRetorno);
    if(comoValor && tipoRetorno.ehNulo) falhar("O método '", nomeFuncao, "' é 'nulo' e não pode ser usado como valor de expressão");

    if(espaco.metodos[pos].ehConsulta && argumentos.size() == 1 && argumentos[0].tipo == Expressao::Tipo::IDENTIFICADOR) {
        // "obj.obterInterface(Tipo)": o iid vem do próprio Tipo e o resultado é o ponteiro já tipado(0 se a chamada falhou)
        int idAlvo = espacos.buscar(argumentos[0].valor);
        ArgumentoIR local;
        if(idAlvo >= 0 && espacos.declaracoes[idAlvo]->temIid && !ctx.variaveisLocais.buscar(argumentos[0].valor, &local)) {
            Expressao esteConsulta = criarIdentificador(base);
            ArgumentoIR objeto = resolverExpressao(esteConsulta, saida, ctx);
            ArgumentoIR tabela = lerPosTabela(objeto, 0, saida, ctx);
            ArgumentoIR funcao = lerPosTabela(tabela, pos, saida, ctx);
            int slotBuffer = ctx.variaveisLocais.proximoSlot++;
            reservarNoFrame(8, slotBuffer, saida);
            ArgumentoIR buffer = argumentoSlotLargura(slotBuffer, 8);
            buffer.larguraElemento = 8;
            buffer.elementoSinalizado = true;
            ArgumentoIR zero = imediatoInt(0);
            zero.larguraBytes = 8;
            empurrarEscritaIndexada(saida, buffer, imediatoInt(0), zero);
            ComandoIR chamada;
            chamada.tipo = ComandoIR::Tipo::CHAMADA_FUNCAO_USUARIO;
            chamada.chamadaFuncaoUsuario.indireta = true;
            chamada.chamadaFuncaoUsuario.enderecoAlvo = funcao;
            chamada.chamadaFuncaoUsuario.argumentos.push_back(objeto);
            chamada.chamadaFuncaoUsuario.argumentos.push_back(enderecoDoIid(idAlvo, saida, ctx));
            chamada.chamadaFuncaoUsuario.argumentos.push_back(buffer);
            saida.push_back(std::move(chamada));
            ArgumentoIR lido = lerPosTabela(buffer, 0, saida, ctx);
            lido.idEspaco = idAlvo;
            if(comoValor) *resultado = lido;
            return true;
        }
    }

    return emitirChamadaTabela(base, argumentos, pos, nomeFuncao, comoValor, resultado, saida, ctx);
}

inline void GeradorIR::preencherChamadaTabela(const ArgumentoIR& objeto, int pos, InstrucaoChamadaFuncaoUsuario& chamada, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR tabela = lerPosTabela(objeto, 0, saida, ctx);
    chamada.indireta = true;
    chamada.enderecoAlvo = lerPosTabela(tabela, pos, saida, ctx);
}

inline bool GeradorIR::emitirChamadaTabela(const std::string& base, const std::vector<Expressao>& argumentos, int pos, const std::string& nomeFuncao, bool comoValor, ArgumentoIR* resultado, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    TipoRetorno tipoRetorno;
    funcoesUsuario.buscarTipoRetorno(nomeFuncao, &tipoRetorno);
    if(comoValor && tipoRetorno.ehNulo) falhar("O método '", nomeFuncao, "' é 'nulo' e não pode ser usado como valor de expressão");
    std::vector<Expressao> args;
    Expressao este = criarIdentificador(base);
    args.push_back(este);
    for(size_t i = 0; i < argumentos.size(); i++) args.push_back(argumentos[i]);

    ComandoIR comando;
    comando.tipo = ComandoIR::Tipo::CHAMADA_FUNCAO_USUARIO;
    ArgumentoIR objeto = resolverExpressao(args[0], saida, ctx);
    preencherChamadaTabela(objeto, pos, comando.chamadaFuncaoUsuario, saida, ctx);
    resolverArgumentosChamada(nomeFuncao.c_str(), args, comando.chamadaFuncaoUsuario.argumentos, saida, ctx);

    ArgumentoIR retornoEspaco;
    bool devolveEspaco = retornaEspacoPorValor(tipoRetorno);
    if(devolveEspaco) {
        retornoEspaco = reservarRetornoEspaco(tipoRetorno, saida, ctx);
        comando.chamadaFuncaoUsuario.argumentos.insert(comando.chamadaFuncaoUsuario.argumentos.begin(), retornoEspaco);
    }
    int totalInteiros = 0;
    int totalFlutuantes = 0;
    for(size_t i = 0; i < comando.chamadaFuncaoUsuario.argumentos.size(); i++) {
        if(comando.chamadaFuncaoUsuario.argumentos[i].ehFlutuante) totalFlutuantes++;
        else totalInteiros++;
    }
    if(totalInteiros > 8 || totalFlutuantes > 8) {
        falhar("Chamada por '", nomeFuncao, "' aceita no máximo 8 argumentos inteiros e 8 flutuantes");
    }
    if(devolveEspaco) {
        if(comoValor) *resultado = retornoEspaco;
        saida.push_back(std::move(comando));
    } else if(comoValor) {
        *resultado = capturarChamada(comando, tipoRetorno.tipo, saida, ctx);
        if(!tipoRetorno.nomeEspaco.empty() && resultado->idEspaco < 0) resultado->idEspaco = obterIdEspaco(tipoRetorno.nomeEspaco.c_str());
    } else saida.push_back(std::move(comando));
    return true;
}

inline bool GeradorIR::chamarPorTabela(const char* nome, const std::vector<Expressao>& argumentos, bool comoValor, ArgumentoIR* resultado, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    const char* ponto = strchr(nome, '.');
    if(!ponto || ponto == nome) return false;
    std::string base(nome, ponto - nome);
    std::string metodo = ponto + 1;
    ArgumentoIR variavel;
    int id = -1;
    if(ctx.variaveisLocais.buscar(base, &variavel)) {
        if(variavel.espacoPorValor) return false;
        id = variavel.idEspaco;
    } else {
        id = idEspacoDaGlobal(base.c_str());
    }
    if(id < 0 || espacos.declaracoes[id]->ehInterface) return false;
    if(!metodoEhSobreposto(id, metodo.c_str())) return false;
    std::string nomeFuncao;
    if(!buscarMetodo(id, metodo.c_str(), nomeFuncao)) return false;
    int pos = posicaoNaTabela(id, metodo.c_str());
    if(pos < 0) return false;
    return emitirChamadaTabela(base, argumentos, pos, nomeFuncao, comoValor, resultado, saida, ctx);
}

inline std::string GeradorIR::ocultarReceptor(const char* nome, const Expressao& receptor, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR valor = resolverExpressao(receptor, saida, ctx);
    if(valor.tipo != ArgumentoIR::Tipo::REGISTRADOR || valor.idEspaco < 0) {
        falhar("O valor à esquerda de '", nome, "' não é um espaço, não tem métodos");
    }
    std::string oculto = "$r" + std::to_string(valor.registrador);
    ctx.variaveisLocais.definirComSlot(oculto, valor, valor.registrador);
    return oculto + nome;
}

inline bool GeradorIR::desdobrarChamadaMetodo(const char* nome, const std::vector<Expressao>& argumentos, std::string& nomeFuncao, std::vector<Expressao>& novos, ContextoFuncao& ctx) {
    const char* ponto = strchr(nome, '.');
    if(!ponto) return false;
    std::string base(nome, ponto - nome);
    std::string metodo = ponto + 1;
    ArgumentoIR variavel;
    bool ehVariavel = ctx.variaveisLocais.buscar(base, &variavel);
    if(!ehVariavel) {
        int idGlobal = idEspacoDaGlobal(base.c_str());
        if(idGlobal >= 0) {
            variavel = argumentoSlotLargura(0, 8);
            variavel.idEspaco = idGlobal;
            ehVariavel = true;
        }
    }
    if(ehVariavel) {
        if(variavel.idEspaco < 0) {
            falhar("Variável '", base, "' não é um espaço, não tem métodos");
        }
        if(!buscarMetodo(variavel.idEspaco, metodo.c_str(), nomeFuncao)) {
            nomeFuncao = nomeDoEspaco(variavel.idEspaco) + "_" + metodo;
        }
        Expressao este = criarIdentificador(base);
        novos.push_back(este);
    } else {
        int idClasse = espacos.buscar(base);
        if(idClasse < 0) {
            falhar("'", base, "' não é uma variável nem uma classe");
        }
        if(!buscarMetodo(idClasse, metodo.c_str(), nomeFuncao)) nomeFuncao = base + "_" + metodo;
    }
    for(size_t i = 0; i < argumentos.size(); i++) novos.push_back(argumentos[i]);
    return true;
}

// resolve os argumentos de uma chamada de "nome". O argumento que faltar é completado com o valor padrão do parâmetro
// (Parametro::valorPadrao), avaliado aqui, no escopo de quem chama.
inline void GeradorIR::resolverArgumentosChamada(const char* nome, const std::vector<Expressao>& argumentos, std::vector<ArgumentoIR>& destino, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    int totalParametros = 0;
    funcoesUsuario.buscar(nome, &totalParametros);
    bool variadica = funcoesUsuario.ehVariadica(nome);
    int fixos = variadica ? totalParametros - 1 : totalParametros;
    const DeclaracaoFuncao* declaracao = nullptr;
    corposFuncoesUsuario.buscar(nome, &declaracao);
    int obrigatorios = fixos;
    if(declaracao) {
        while(obrigatorios > 0 && declaracao->parametros[obrigatorios - 1].temPadrao) obrigatorios--;
    }
    bool contagemOk = variadica ? ((int)argumentos.size() >= fixos) : ((int)argumentos.size() >= obrigatorios && (int)argumentos.size() <= fixos);
    if(!contagemOk) {
        if(obrigatorios != fixos) falhar("Função '", nome, "' espera de ", obrigatorios, " a ", fixos, " argumento(s), recebeu ", argumentos.size());
        falhar("Função '", nome, "' espera ", (variadica ? "pelo menos " : ""), fixos, " argumento(s), recebeu ", argumentos.size());
    }
    std::vector<Expressao> completos = argumentos;
    for(int j = (int)argumentos.size(); j < fixos; j++) completos.push_back(declaracao->parametros[j].valorPadrao);
    for(int j = 0; j < fixos; j++) {
        int idParametro = -1;
        if(declaracao && declaracao->parametros[j].tipo == TipoVariavel::ESPACO) idParametro = obterIdEspaco(declaracao->parametros[j].nomeEspaco.c_str());
        ArgumentoIR arg = resolverExpressaoDeEspaco(completos[j], idParametro, saida, ctx);
        if(declaracao) {
            arg = valorRepresentante(arg, declaracao->parametros[j].tipo, saida, ctx);
            arg = converterParaTipo(arg, tipoEhFlutuante(declaracao->parametros[j].tipo), larguraDoTipo(declaracao->parametros[j].tipo), saida, ctx);
        }
        if(idParametro >= 0) {
            bool ehDoTipo = arg.tipo == ArgumentoIR::Tipo::REGISTRADOR && arg.idEspaco == idParametro;
            if(!ehDoTipo) {
                // espaço de outro tipo continua sendo erro; qualquer outro valor(car*, texto literal, número) vira um temporário pelo construtor de 1 parâmetro, como no operador
                if(arg.tipo == ArgumentoIR::Tipo::REGISTRADOR && arg.idEspaco >= 0) {
                    falhar("Função '", nome, "': o argumento ", j + 1, " precisa ser um espaço do tipo esperado");
                }
                arg = criarTemporarioDeValor(idParametro, arg, saida, ctx);
            } else {
                arg = criarCopiaEspaco(arg, idParametro, saida, ctx);
            }
        }
        destino.push_back(arg);
    }
    if(!variadica) return;

    int extras = (int)argumentos.size() - fixos;
    int slot = ctx.variaveisLocais.proximoSlot++;
    reservarNoFrame(extras * 8, slot, saida);

    ArgumentoIR pacote = argumentoSlotLargura(slot, 8);
    pacote.larguraElemento = 8;
    pacote.elementoSinalizado = true;

    for(int i = 0; i < extras; i++) {
        ArgumentoIR valor = resolverExpressao(argumentos[fixos + i], saida, ctx);
        if(valor.ehFlutuante) valor = converterParaTipo(valor, true, 8, saida, ctx);
        if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) valor.larguraBytes = 8;
        empurrarEscritaIndexada(saida, pacote, imediatoInt(i), valor);
    }
    destino.push_back(pacote);
}

inline bool GeradorIR::prepararChamadaIndireta(const char* nome, const std::vector<Expressao>& argumentos, InstrucaoChamadaFuncaoUsuario& chamada, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR variavel;
    if(!ctx.variaveisLocais.buscar(nome, &variavel)) return false;
    if(variavel.larguraBytes != 8) {
        falhar("Variável '", nome, "' não pode ser chamada como função: precisa guardar um endereço de 8 bytes");
    }
    int totalInteiros = 0;
    int totalFlutuantes = 0;
    if(argumentos.size() > 16) {
        falhar("Chamada por '", nome, "' aceita no máximo 8 argumentos inteiros e 8 flutuantes");
    }
    chamada.indireta = true;
    chamada.enderecoAlvo = variavel;
    for(size_t i = 0; i < argumentos.size(); i++) {
        ArgumentoIR arg = resolverExpressao(argumentos[i], saida, ctx);
        if(arg.ehFlutuante) totalFlutuantes++;
        else totalInteiros++;
        chamada.argumentos.push_back(arg);
    }
    if(totalInteiros > 8 || totalFlutuantes > 8) {
        falhar("Chamada por '", nome, "' aceita no máximo 8 argumentos inteiros e 8 flutuantes");
    }
    return true;
}

// função que devolve espaço por valor: reserva o corpo do resultado no frame de quem chama, deixa-o pronto(tabela e campos internos zerados, que a cópia
// do "retorne" sobrescreve) e agenda o "liberar" dele pro fim do comando. O endereço vai como primeiro argumento da chamada.
inline ArgumentoIR GeradorIR::reservarRetornoEspaco(const TipoRetorno& tipoRetorno, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    int id = obterIdEspaco(tipoRetorno.nomeEspaco.c_str());
    int slot = ctx.variaveisLocais.proximoSlot++;
    reservarNoFrame(tamDoEspaco(id), slot, saida);
    ArgumentoIR retorno = argumentoEspaco(slot, id);
    retorno.espacoPorValor = true;
    bool zeradosAntes = iniciarInternosZerados;
    iniciarInternosZerados = true;
    emitirGravarTabela(retorno, id, saida, ctx);
    iniciarInternosZerados = zeradosAntes;
    zerarAntesDeCopiar(retorno, id, saida);
    registrarTemporario(slot, id, false, ctx);
    return retorno;
}

inline ArgumentoIR GeradorIR::resolverChamadaFuncaoComoValor(const Expressao& expressao, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR resultado;
    resolverChamada(expressao.nomeFuncao.c_str(), expressao.argumentosFuncao, true, &resultado, saida, ctx);
    return resultado;
}