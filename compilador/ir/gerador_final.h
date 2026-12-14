// compilador/ir/gerador_final.h
#pragma once
#include "geradorir.h"

#define LIMITE_PASSOS_FINAL 1000000
#define LIMITE_PROFUNDIDADE_FINAL 200

// o que não dá pra avaliar agora: quem chamou volta pra chamada normal
struct NaoConstanteFinal {};

// laço infinito ou recursão sem fim: erro de verdade, não volta pra chamada normal
struct EstouroFinal {
    const char* motivo;
};

inline void GeradorIR::contarPassoFinal() {
    if(++passosFinal > LIMITE_PASSOS_FINAL) throw EstouroFinal{"passou do limite de passos (laço infinito?)"};
}

inline Expressao literalNumeroFinal(long valor) {
    Expressao e;
    e.tipo = Expressao::Tipo::NUMERO_LITERAL;
    e.valor = std::to_string(valor);
    return e;
}

// ===== arrays globais "final": tabelas constantes lidas em tempo de compilação =====
// "estatico final T[] X = { ... };" continua sendo um array global comum(.data) pro código normal. Em tempo de compilação, "X[i]", "X[i].campo"(i constante)
// e "bytes(X)"/"bytes(X[i])" são trocados direto pelo valor, lido da própria lista de inicialização: é o que deixa uma função 'final' consultar a tabela.

inline const DeclaracaoVariavel* GeradorIR::buscarArrayFinal(const std::string& nome) {
    for(size_t i = 0; i < globaisDeclarados.size(); i++) {
        const DeclaracaoVariavel& g = *globaisDeclarados[i];
        if(g.ehFinal && g.ehArray && g.nome == nome) return &g;
    }
    return nullptr;
}

// valor do elemento "indice"(constante) do array final "g"(campo "campo" se for array de espaço, nullptr se for array escalar). false se não dá pra resolver agora.
inline bool GeradorIR::itemDeArrayFinal(const DeclaracaoVariavel& g, const Expressao& indice, const char* campo, ContextoFuncao& ctx, Expressao& resultado) {
    long i;
    try {
        i = resolverConstante(indice, ctx).imediato;
    } catch(const NaoConstanteFinal&) {
        return false;
    }
    if(i < 0 || i >= g.tamArray) {
        std::string posStr = std::to_string(i);
        std::string tamStr = std::to_string(g.tamArray);
        falhar("Índice ", posStr, " fora do array final '", g.nome, "' (tamanho ", tamStr, ")");
    }
    if(!g.nomeEspaco.empty()) {
        if(!campo) return false; // "X[i]" sozinho é o endereço do elemento, não um valor
        int id = obterIdEspaco(g.nomeEspaco.c_str());
        int total = totalCampos(id);
        int k = -1;
        for(int c = 0; c < total; c++) {
            if(campoDoIndice(id, c).nome == campo) {
                k = c;
                break;
            }
        }
        if(k < 0) return false; // o caminho normal reporta o campo que não existe
        const CampoEspaco& campoDecl = campoDoIndice(id, k);
        if(campoDecl.tipo == TipoVariavel::ESPACO) return false;
        if((size_t)i < g.listaInicial.size()) {
            const Expressao& item = g.listaInicial[i];
            if(k < (int)item.argumentosFuncao.size()) {
                resultado = item.argumentosFuncao[k];
                return true;
            }
        }
        resultado = campoDecl.temPadrao ? campoDecl.valorPadrao : literalNumeroFinal(0);
        return true;
    }
    if(campo || infoTipo(g.tipo).elemento == TipoVariavel::CAR_PONTEIRO) return false;
    if((size_t)i < g.listaInicial.size()) {
        const Expressao& item = g.listaInicial[i];
        if(item.tipo != Expressao::Tipo::NUMERO_LITERAL && item.tipo != Expressao::Tipo::DECIMAL_LITERAL) return false;
        resultado = item;
        return true;
    }
    resultado = literalNumeroFinal(0);
    return true;
}

inline Condicao GeradorIR::reescreverCondicaoFinal(const Condicao& cond, ContextoFuncao& ctx) {
    Condicao nova = cond;
    if(cond.tipo == Condicao::Tipo::COMPARACAO) {
        nova.esquerda = reescreverFinais(cond.esquerda, ctx);
        nova.direita = reescreverFinais(cond.direita, ctx);
    } else {
        nova.condEsquerda = new Condicao(reescreverCondicaoFinal(*cond.condEsquerda, ctx));
        nova.condDireita = new Condicao(reescreverCondicaoFinal(*cond.condDireita, ctx));
    }
    return nova;
}

// devolve uma cópia de "e" com as leituras de arrays finais já trocadas pelo valor. O que não é leitura de array final fica igual.
inline Expressao GeradorIR::reescreverFinais(const Expressao& e, ContextoFuncao& ctx) {
    if(e.tipo == Expressao::Tipo::BYTES && !e.bytesEhTipoLiteral) {
        const DeclaracaoVariavel* g = buscarArrayFinal(e.bytesNomeVariavel);
        if(!g) return e;
        long tam = g->nomeEspaco.empty() ? larguraElementoApontado(g->tipo) : tamDoEspaco(obterIdEspaco(g->nomeEspaco.c_str()));
        if(!e.esquerda) tam *= g->tamArray; // "bytes(X)": o array inteiro; "bytes(X[i])": um elemento
        return literalNumeroFinal(tam);
    }
    if(e.tipo == Expressao::Tipo::ACESSO_CAMPO && e.esquerda && e.esquerda->tipo == Expressao::Tipo::INDEXACAO && e.esquerda->esquerda && e.esquerda->direita && e.esquerda->esquerda->tipo == Expressao::Tipo::IDENTIFICADOR) {
        const DeclaracaoVariavel* g = buscarArrayFinal(e.esquerda->esquerda->valor);
        Expressao item;
        if(g && itemDeArrayFinal(*g, *e.esquerda->direita, e.valor.c_str(), ctx, item)) return reescreverFinais(item, ctx);
    }
    if(e.tipo == Expressao::Tipo::INDEXACAO && e.esquerda && e.direita && e.esquerda->tipo == Expressao::Tipo::IDENTIFICADOR) {
        const DeclaracaoVariavel* g = buscarArrayFinal(e.esquerda->valor);
        Expressao item;
        if(g && itemDeArrayFinal(*g, *e.direita, nullptr, ctx, item)) return reescreverFinais(item, ctx);
    }
    Expressao nova = e;
    if(e.esquerda) nova.esquerda = new Expressao(reescreverFinais(*e.esquerda, ctx));
    if(e.direita) nova.direita = new Expressao(reescreverFinais(*e.direita, ctx));
    for(size_t i = 0; i < e.argumentosFuncao.size(); i++) nova.argumentosFuncao[i] = reescreverFinais(e.argumentosFuncao[i], ctx);
    if(e.condicaoTernaria) nova.condicaoTernaria = new Condicao(reescreverCondicaoFinal(*e.condicaoTernaria, ctx));
    return nova;
}

// resolve "expressao" e exige IMEDIATO sem nenhum comando emitido. Senão lança NaoConstanteFinal.
inline ArgumentoIR GeradorIR::resolverConstante(const Expressao& expressao, ContextoFuncao& ctx) {
    std::vector<ComandoIR> descarte;
    ArgumentoIR valor;
    valor = resolverExpressao(reescreverFinais(expressao, ctx), descarte, ctx);
    bool limpo = descarte.empty();
    if(!limpo || valor.tipo != ArgumentoIR::Tipo::IMEDIATO || valor.ehPonteiro) {
        throw NaoConstanteFinal();
    }
    return valor;
}

// converterParaTipo de um IMEDIATO: não emite nada. Se emitir, não era constante.
inline ArgumentoIR GeradorIR::converterConstante(ArgumentoIR valor, bool flutuante, int largura, ContextoFuncao& ctx) {
    std::vector<ComandoIR> vazio;
    ArgumentoIR convertido = converterParaTipo(valor, flutuante, largura, vazio, ctx);
    bool limpo = vazio.empty();
    if(!limpo || convertido.tipo != ArgumentoIR::Tipo::IMEDIATO) throw NaoConstanteFinal();
    return convertido;
}

inline bool GeradorIR::avaliarCondicaoFinal(const Condicao& cond, ContextoFuncao& ctx) {
    if(cond.tipo == Condicao::Tipo::COMPARACAO) {
        ArgumentoIR esquerda = resolverConstante(cond.esquerda, ctx);
        ArgumentoIR direita = resolverConstante(cond.direita, ctx);
        bool verdade;
        if(!compararImediatos(cond.operador, esquerda, direita, verdade)) throw NaoConstanteFinal();
        return verdade;
    }
    bool esquerda = avaliarCondicaoFinal(*cond.condEsquerda, ctx);
    if(cond.tipo == Condicao::Tipo::E && !esquerda) return false;
    if(cond.tipo == Condicao::Tipo::OU && esquerda) return true;
    return avaliarCondicaoFinal(*cond.condDireita, ctx);
}

inline FluxoFinal GeradorIR::executarBlocoFinal(const std::vector<Comando>& corpo, ContextoFuncao& ctx, ArgumentoIR& retorno) {
    int marca = ctx.variaveisLocais.abrirEscopo();
    FluxoFinal fluxo = FluxoFinal::NORMAL;
    for(size_t i = 0; i < corpo.size() && fluxo == FluxoFinal::NORMAL; i++) fluxo = executarComandoFinal(corpo[i], ctx, retorno);
    ctx.variaveisLocais.fecharEscopo(marca);
    return fluxo;
}

inline FluxoFinal GeradorIR::executarComandoFinal(const Comando& comando, ContextoFuncao& ctx, ArgumentoIR& retorno) {
    contarPassoFinal();
    if(comando.tipo == Comando::Tipo::DECLARACAO_VARIAVEL) {
        const DeclaracaoVariavel& decl = comando.declaracaoVariavel;
        if(decl.ehArray || decl.ehChamadaSistema || decl.temLista || !decl.nomeEspaco.empty() || tipoEhPonteiro(decl.tipo)) throw NaoConstanteFinal();
        ArgumentoIR valor = resolverConstante(decl.valorInicial, ctx);
        valor = converterConstante(valor, tipoEhFlutuante(decl.tipo), larguraDoTipo(decl.tipo), ctx);
        ctx.variaveisLocais.definirComSlot(decl.nome, constanteDoTipo(valor.imediato, decl.tipo), ctx.variaveisLocais.proximoSlot++);
        return FluxoFinal::NORMAL;
    }
    if(comando.tipo == Comando::Tipo::REATRIBUICAO) {
        const Reatribuicao& reat = comando.reatribuicao;
        ArgumentoIR existente;
        if(!ctx.variaveisLocais.buscar(reat.nome, &existente) || existente.ehPonteiro) throw NaoConstanteFinal();
        ArgumentoIR valor = resolverConstante(reat.valor, ctx);
        valor = converterConstante(valor, existente.ehFlutuante, existente.larguraBytes, ctx);
        int indice = buscarUltimoNome(ctx.variaveisLocais.nomes, reat.nome);
        existente.imediato = truncarImediato(valor.imediato, existente.larguraBytes, existente.sinalizado, existente.ehFlutuante);
        ctx.variaveisLocais.valores[indice] = existente;
        return FluxoFinal::NORMAL;
    }
    if(comando.tipo == Comando::Tipo::SE) {
        if(avaliarCondicaoFinal(comando.comandoSe.condicao, ctx)) return executarBlocoFinal(comando.comandoSe.entao, ctx, retorno);
        if(comando.comandoSe.temSenao) return executarBlocoFinal(comando.comandoSe.senaoCorpo, ctx, retorno);
        return FluxoFinal::NORMAL;
    }
    if(comando.tipo == Comando::Tipo::ENQUANTO) {
        while(avaliarCondicaoFinal(comando.comandoEnquanto.condicao, ctx)) {
            contarPassoFinal();
            FluxoFinal fluxo = executarBlocoFinal(comando.comandoEnquanto.corpo, ctx, retorno);
            if(fluxo == FluxoFinal::RETORNAR) return fluxo;
            if(fluxo == FluxoFinal::PARAR) break;
        }
        return FluxoFinal::NORMAL;
    }
    if(comando.tipo == Comando::Tipo::POR) {
        const ComandoPor& por = comando.comandoPor;
        int marca = ctx.variaveisLocais.abrirEscopo();
        FluxoFinal fluxo = FluxoFinal::NORMAL;
        for(size_t i = 0; i < por.inicio.size(); i++) executarComandoFinal(por.inicio[i], ctx, retorno);
        while(avaliarCondicaoFinal(por.condicao, ctx)) {
            contarPassoFinal();
            fluxo = executarBlocoFinal(por.corpo, ctx, retorno);
            if(fluxo == FluxoFinal::RETORNAR) break;
            if(fluxo == FluxoFinal::PARAR) {
                fluxo = FluxoFinal::NORMAL;
                break;
            }
            fluxo = FluxoFinal::NORMAL; // CONTINUAR segue pro passo
            for(size_t i = 0; i < por.passo.size(); i++) executarComandoFinal(por.passo[i], ctx, retorno);
        }
        ctx.variaveisLocais.fecharEscopo(marca);
        return fluxo;
    }
    if(comando.tipo == Comando::Tipo::RETORNE) {
        if(!comando.comandoRetorne.temValor) throw NaoConstanteFinal();
        TipoVariavel tipoRetorno = ctx.funcao.tipoRetorno.tipo;
        ArgumentoIR valor = resolverConstante(comando.comandoRetorne.valor, ctx);
        valor = converterConstante(valor, tipoEhFlutuante(tipoRetorno), larguraDoTipo(tipoRetorno), ctx);
        retorno = constanteDoTipo(valor.imediato, tipoRetorno);
        return FluxoFinal::RETORNAR;
    }
    if(comando.tipo == Comando::Tipo::ESCOLHER) {
        const ComandoEscolher& escolher = comando.comandoEscolher;
        ArgumentoIR valor = resolverConstante(escolher.valor, ctx);
        for(size_t i = 0; i < escolher.casos.size(); i++) {
            const CasoEscolher& caso = escolher.casos[i];
            for(size_t k = 0; k < caso.valores.size(); k++) {
                bool igual;
                if(!compararImediatos(OperadorComparacao::IGUAL, valor, resolverConstante(caso.valores[k], ctx), igual)) throw NaoConstanteFinal();
                if(igual) return executarBlocoFinal(caso.corpo, ctx, retorno);
            }
        }
        if(escolher.temPadrao) return executarBlocoFinal(escolher.padrao, ctx, retorno);
        return FluxoFinal::NORMAL;
    }
    if(comando.tipo == Comando::Tipo::PARE) return FluxoFinal::PARAR;
    if(comando.tipo == Comando::Tipo::CONTINUE) return FluxoFinal::CONTINUAR;
    throw NaoConstanteFinal();
}

// liga cada global "final" escalar ao ambiente da avaliação, como vincularGlobais faz nas funções normais.
// Não entra em avaliação aninhada: "estatico final int T = f(8);" chama f, que reavaliaria T sem fim.
inline void GeradorIR::vincularFinaisGlobais(ContextoFuncao& ctx) {
    if(vinculandoFinais) return;
    vinculandoFinais = true;
    try {
        for(size_t i = 0; i < globaisDeclarados.size(); i++) {
            const DeclaracaoVariavel& g = *globaisDeclarados[i];
            if(!g.ehFinal || g.ehArray || g.ehChamadaSistema || g.tipo == TipoVariavel::ESPACO || g.tipo == TipoVariavel::ESPACO_PONTEIRO) continue;
            try {
                ArgumentoIR valor = resolverConstante(g.valorInicial, ctx);
                valor = converterConstante(valor, tipoEhFlutuante(g.tipo), larguraDoTipo(g.tipo), ctx);
                ctx.variaveisLocais.definirComSlot(g.nome, constanteDoTipo(valor.imediato, g.tipo), ctx.variaveisLocais.proximoSlot++);
            } catch(const NaoConstanteFinal&) {
            } catch(const std::runtime_error&) {
            }
        }
    } catch(...) {
        vinculandoFinais = false;
        throw;
    }
    vinculandoFinais = false;
}

// "nome(argumentos)" onde "nome" é uma função "final" e todos os argumentos já resolvidos são IMEDIATO: executa o corpo e devolve o retorno em *resultado.
// Devolve false(chamada normal) se algo não for constante. Laço sem fim e recursão sem fim viram erro.
inline bool GeradorIR::tentarAvaliarFinal(const char* nome, const std::vector<ArgumentoIR>& argumentos, ArgumentoIR* resultado) {
    const DeclaracaoFuncao* funcao = nullptr;
    if(!corposFuncoesUsuario.buscar(nome, &funcao) || !funcao->ehFinal || funcao->ehExterna || funcao->ehVariadica) return false;
    if(argumentos.size() != funcao->parametros.size()) return false;
    if(funcao->tipoRetorno.ehNulo || tipoEhPonteiro(funcao->tipoRetorno.tipo)) return false;
    for(size_t i = 0; i < argumentos.size(); i++) {
        const Parametro& par = funcao->parametros[i];
        if(argumentos[i].tipo != ArgumentoIR::Tipo::IMEDIATO || argumentos[i].ehPonteiro || tipoEhPonteiro(par.tipo) || !par.nomeEspaco.empty()) return false;
    }
    if(profundidadeFinal == 0) passosFinal = 0;
    profundidadeFinal++;
    std::vector<DadoEstaticoIR> dados;
    ContextoFuncao ctx(*funcao, dados);
    ctx.variaveisLocais.iniciar(0);
    bool ok = false;
    const char* estouro = nullptr;
    try {
        if(profundidadeFinal > LIMITE_PROFUNDIDADE_FINAL) throw EstouroFinal{"recursão profunda demais"};
        vincularFinaisGlobais(ctx);
        for(size_t i = 0; i < argumentos.size(); i++) {
            const Parametro& par = funcao->parametros[i];
            ArgumentoIR convertido = converterConstante(argumentos[i], tipoEhFlutuante(par.tipo), larguraDoTipo(par.tipo), ctx);
            ctx.variaveisLocais.definirComSlot(par.nome, constanteDoTipo(convertido.imediato, par.tipo), ctx.variaveisLocais.proximoSlot++);
        }
        ArgumentoIR retorno;
        FluxoFinal fluxo = executarBlocoFinal(funcao->corpo, ctx, retorno);
        if(fluxo == FluxoFinal::RETORNAR) {
            *resultado = retorno;
            ok = true;
        }
    } catch(const EstouroFinal& e) {
        estouro = e.motivo;
    } catch(...) {
        ok = false;
    }
    profundidadeFinal--;
    if(estouro) {
        if(profundidadeFinal > 0) throw EstouroFinal{estouro};
        std::string nomeStr = nome;
        falhar("Avaliação da função 'final' '", nomeStr, "' em tempo de compilação: ", estouro);
    }
    return ok;
}

// ===== validação na declaração: erro aponta o comando proibido, sem esperar alguém chamar a função com constantes =====

inline const char* GeradorIR::motivoCondicaoFinal(const Condicao& cond) {
    if(cond.tipo == Condicao::Tipo::COMPARACAO) {
        const char* motivo = motivoExpressaoFinal(cond.esquerda);
        return motivo ? motivo : motivoExpressaoFinal(cond.direita);
    }
    const char* motivo = motivoCondicaoFinal(*cond.condEsquerda);
    return motivo ? motivo : motivoCondicaoFinal(*cond.condDireita);
}

// nullptr se a expressão pode ser avaliada em tempo de compilação, senão o motivo.
inline const char* GeradorIR::motivoExpressaoFinal(const Expressao& e) {
    Expressao::Tipo t = e.tipo;
    if(t == Expressao::Tipo::NUMERO_LITERAL || t == Expressao::Tipo::DECIMAL_LITERAL || t == Expressao::Tipo::IDENTIFICADOR || t == Expressao::Tipo::BYTES) return nullptr;
    // leitura de array global final: "X[i]" ou "X[i].campo" com índice constante
    if(t == Expressao::Tipo::ACESSO_CAMPO && e.esquerda && e.esquerda->tipo == Expressao::Tipo::INDEXACAO && e.esquerda->esquerda && e.esquerda->direita && e.esquerda->esquerda->tipo == Expressao::Tipo::IDENTIFICADOR && buscarArrayFinal(e.esquerda->esquerda->valor)) {
        return motivoExpressaoFinal(*e.esquerda->direita);
    }
    if(t == Expressao::Tipo::INDEXACAO && e.esquerda && e.direita && e.esquerda->tipo == Expressao::Tipo::IDENTIFICADOR && buscarArrayFinal(e.esquerda->valor)) {
        return motivoExpressaoFinal(*e.direita);
    }
    if(t == Expressao::Tipo::CONVERSAO) {
        if(!e.valor.empty()) return "conversão para espaço";
        return motivoExpressaoFinal(*e.esquerda);
    }
    if(t == Expressao::Tipo::BINARIA) {
        const char* motivo = motivoExpressaoFinal(*e.esquerda);
        return motivo ? motivo : motivoExpressaoFinal(*e.direita);
    }
    if(t == Expressao::Tipo::TERNARIA) {
        const char* motivo = motivoCondicaoFinal(*e.condicaoTernaria);
        if(!motivo) motivo = motivoExpressaoFinal(*e.esquerda);
        return motivo ? motivo : motivoExpressaoFinal(*e.direita);
    }
    if(t == Expressao::Tipo::CHAMADA_FUNCAO) {
        if(e.nomeFuncao.find('.') != std::string::npos) return "chamada de método";
        const DeclaracaoFuncao* chamada = nullptr;
        if(corposFuncoesUsuario.buscar(e.nomeFuncao, &chamada) && !chamada->ehFinal) return "chamada de função que não é 'final'";
        for(size_t i = 0; i < e.argumentosFuncao.size(); i++) {
            const char* motivo = motivoExpressaoFinal(e.argumentosFuncao[i]);
            if(motivo) return motivo;
        }
        return nullptr;
    }
    return "expressão que não dá pra avaliar na compilação (texto, ponteiro, campo, #chamada_sistema, atribuição...)";
}

inline void GeradorIR::conferirBlocoFinal(const std::vector<Comando>& corpo, const DeclaracaoFuncao& funcao) {
    for(size_t i = 0; i < corpo.size(); i++) {
        const Comando& comando = corpo[i];
        const char* motivo = nullptr;
        if(comando.tipo == Comando::Tipo::DECLARACAO_VARIAVEL) {
            const DeclaracaoVariavel& decl = comando.declaracaoVariavel;
            if(decl.ehArray || decl.ehChamadaSistema || decl.temLista || !decl.nomeEspaco.empty() || tipoEhPonteiro(decl.tipo)) motivo = "variável local só pode ser escalar (sem array, ponteiro nem espaço)";
            else motivo = motivoExpressaoFinal(decl.valorInicial);
        } else if(comando.tipo == Comando::Tipo::REATRIBUICAO) {
            motivo = motivoExpressaoFinal(comando.reatribuicao.valor);
        } else if(comando.tipo == Comando::Tipo::SE) {
            motivo = motivoCondicaoFinal(comando.comandoSe.condicao);
            conferirBlocoFinal(comando.comandoSe.entao, funcao);
            if(comando.comandoSe.temSenao) conferirBlocoFinal(comando.comandoSe.senaoCorpo, funcao);
        } else if(comando.tipo == Comando::Tipo::ENQUANTO) {
            motivo = motivoCondicaoFinal(comando.comandoEnquanto.condicao);
            conferirBlocoFinal(comando.comandoEnquanto.corpo, funcao);
        } else if(comando.tipo == Comando::Tipo::POR) {
            motivo = motivoCondicaoFinal(comando.comandoPor.condicao);
            conferirBlocoFinal(comando.comandoPor.inicio, funcao);
            conferirBlocoFinal(comando.comandoPor.passo, funcao);
            conferirBlocoFinal(comando.comandoPor.corpo, funcao);
        } else if(comando.tipo == Comando::Tipo::ESCOLHER) {
            const ComandoEscolher& escolher = comando.comandoEscolher;
            motivo = motivoExpressaoFinal(escolher.valor);
            for(size_t k = 0; k < escolher.casos.size(); k++) {
                for(size_t v = 0; v < escolher.casos[k].valores.size() && !motivo; v++) motivo = motivoExpressaoFinal(escolher.casos[k].valores[v]);
                conferirBlocoFinal(escolher.casos[k].corpo, funcao);
            }
            conferirBlocoFinal(escolher.padrao, funcao);
        } else if(comando.tipo == Comando::Tipo::RETORNE) {
            if(comando.comandoRetorne.temValor) motivo = motivoExpressaoFinal(comando.comandoRetorne.valor);
        } else if(comando.tipo != Comando::Tipo::PARE && comando.tipo != Comando::Tipo::CONTINUE) {
            motivo = "comando não permitido (só declaração, atribuição, se, escolher, enquanto, por, pare, continue e retorne)";
        }
        if(motivo) registrarErroSemantico(std::runtime_error(std::string("Função 'final' '") + funcao.nome + "': " + motivo), comando.arquivo, comando.linha, comando.coluna, comando.tam);
    }
}

inline void GeradorIR::conferirFuncaoFinal(const DeclaracaoFuncao& funcao) {
    std::string nomeStr = funcao.nome;
    if(funcao.ehExterna) falhar("Função '", nomeStr, "' é 'final' e precisa de corpo");
    if(funcao.ehNua || funcao.ehExcecao || funcao.ehVariadica) falhar("Função '", nomeStr, "' é 'final': não pode ser '@nua', '@excecao' nem variádica");
    if(funcao.tipoRetorno.ehNulo || tipoEhPonteiro(funcao.tipoRetorno.tipo)) {
        falhar("Função '", nomeStr, "' é 'final': o retorno precisa ser um valor escalar (int, longo, car, bool, byte, curto, flu ou dobro)");
    }
    for(size_t i = 0; i < funcao.parametros.size(); i++) {
        const Parametro& par = funcao.parametros[i];
        if(!par.nomeEspaco.empty() || par.ehVariadico || tipoEhPonteiro(par.tipo)) falhar("Função '", nomeStr, "' é 'final': o parâmetro '", par.nome, "' precisa ser um valor escalar");
    }
    conferirBlocoFinal(funcao.corpo, funcao);
}