// util/ir/gerador_final.h
#pragma once
#include "geradorir.h"

// "final" em função: quando todos os argumentos da chamada são constantes, o corpo é executado aqui, em tempo de compilação, e a chamada vira um IMEDIATO.
// Sem argumento constante a chamada segue normal(e a função é gerada como qualquer outra).
// A execução reaproveita resolverExpressao com as variáveis da função guardadas como IMEDIATO: dobramento, largura e sinal são os mesmos do tempo de execução.

#define LIMITE_PASSOS_FINAL 1000000
#define LIMITE_PROFUNDIDADE_FINAL 200

// o que não dá pra avaliar agora: quem chamou volta pra chamada normal
struct NaoConstanteFinal {};

// laço infinito ou recursão sem fim: erro de verdade, não volta pra chamada normal
struct EstouroFinal {
    const char* motivo;
};

// trunca "valor" na largura e no sinal do tipo, como a gravação no slot faria
inline long truncarImediato(long valor, int largura, bool sinalizado, bool flutuante) {
    if(flutuante) return valor;
    if(largura == 1) return sinalizado ? (long)(signed char)valor : (valor & 0xFF);
    if(largura == 2) return sinalizado ? (long)(short)valor : (valor & 0xFFFF);
    if(largura == 4) return sinalizado ? (long)(int)valor : (valor & 0xFFFFFFFFL);
    return valor;
}

inline void GeradorIR::contarPassoFinal() {
    if(++passosFinal > LIMITE_PASSOS_FINAL) throw EstouroFinal{"passou do limite de passos (laço infinito?)"};
}

// resolve "expressao" e exige IMEDIATO sem nenhum comando emitido. Senão lança NaoConstanteFinal.
inline ArgumentoIR GeradorIR::resolverConstante(const Expressao& expressao, ContextoFuncao& ctx) {
    Vetor<ComandoIR> descarte;
    descarte.iniciar();
    ArgumentoIR valor;
    try {
        valor = resolverExpressao(expressao, descarte, ctx);
    } catch(...) {
        for(int i = 0; i < descarte.tam; i++) descarte[i].liberar();
        descarte.liberar();
        throw;
    }
    bool limpo = descarte.tam == 0;
    for(int i = 0; i < descarte.tam; i++) descarte[i].liberar();
    descarte.liberar();
    if(!limpo || valor.tipo != ArgumentoIR::Tipo::IMEDIATO || valor.ehPonteiro) {
        if(valor.tipo == ArgumentoIR::Tipo::SIMBOLO_TEXTO) valor.liberar();
        throw NaoConstanteFinal();
    }
    return valor;
}

// converterParaTipo de um IMEDIATO: não emite nada. Se emitir, não era constante.
inline ArgumentoIR GeradorIR::converterConstante(ArgumentoIR valor, bool flutuante, int largura, ContextoFuncao& ctx) {
    Vetor<ComandoIR> vazio;
    vazio.iniciar();
    ArgumentoIR convertido = converterParaTipo(valor, flutuante, largura, vazio, ctx);
    bool limpo = vazio.tam == 0;
    for(int i = 0; i < vazio.tam; i++) vazio[i].liberar();
    vazio.liberar();
    if(!limpo || convertido.tipo != ArgumentoIR::Tipo::IMEDIATO) throw NaoConstanteFinal();
    return convertido;
}

inline bool GeradorIR::avaliarCondicaoFinal(const Condicao& cond, ContextoFuncao& ctx) {
    if(cond.tipo == Condicao::Tipo::COMPARACAO) {
        ArgumentoIR esquerda = resolverConstante(cond.esquerda, ctx);
        ArgumentoIR direita = resolverConstante(cond.direita, ctx);
        bool verdade;
        if(!compararImediatos(traduzirOperadorComparacao(cond.operador), esquerda, direita, verdade)) throw NaoConstanteFinal();
        return verdade;
    }
    bool esquerda = avaliarCondicaoFinal(*cond.condEsquerda, ctx);
    if(cond.tipo == Condicao::Tipo::E && !esquerda) return false;
    if(cond.tipo == Condicao::Tipo::OU && esquerda) return true;
    return avaliarCondicaoFinal(*cond.condDireita, ctx);
}

inline FluxoFinal GeradorIR::executarBlocoFinal(const Vetor<Comando>& corpo, ContextoFuncao& ctx, ArgumentoIR& retorno) {
    int marca = ctx.variaveisLocais.abrirEscopo();
    FluxoFinal fluxo = FluxoFinal::NORMAL;
    for(int i = 0; i < corpo.tam && fluxo == FluxoFinal::NORMAL; i++) fluxo = executarComandoFinal(corpo[i], ctx, retorno);
    ctx.variaveisLocais.fecharEscopo(marca);
    return fluxo;
}

inline FluxoFinal GeradorIR::executarComandoFinal(const Comando& comando, ContextoFuncao& ctx, ArgumentoIR& retorno) {
    contarPassoFinal();
    if(comando.tipo == Comando::Tipo::DECLARACAO_VARIAVEL) {
        const DeclaracaoVariavel& decl = comando.declaracaoVariavel;
        if(decl.ehArray || decl.ehChamadaSistema || decl.temLista || decl.nomeEspaco || tipoEhPonteiro(decl.tipo)) throw NaoConstanteFinal();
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
        int indice = ctx.variaveisLocais.nomes.buscarUltimo(reat.nome);
        existente.imediato = truncarImediato(valor.imediato, existente.larguraBytes, existente.sinalizado, existente.ehFlutuante);
        ctx.variaveisLocais.valores[indice] = existente;
        return FluxoFinal::NORMAL;
    }
    if(comando.tipo == Comando::Tipo::SE) {
        if(avaliarCondicaoFinal(comando.comandoSe.condicao, ctx)) return executarBlocoFinal(*comando.comandoSe.entao, ctx, retorno);
        if(comando.comandoSe.temSenao) return executarBlocoFinal(*comando.comandoSe.senaoCorpo, ctx, retorno);
        return FluxoFinal::NORMAL;
    }
    if(comando.tipo == Comando::Tipo::ENQUANTO) {
        while(avaliarCondicaoFinal(comando.comandoEnquanto.condicao, ctx)) {
            contarPassoFinal();
            FluxoFinal fluxo = executarBlocoFinal(*comando.comandoEnquanto.corpo, ctx, retorno);
            if(fluxo == FluxoFinal::RETORNAR) return fluxo;
            if(fluxo == FluxoFinal::PARAR) break;
        }
        return FluxoFinal::NORMAL;
    }
    if(comando.tipo == Comando::Tipo::POR) {
        const ComandoPor& por = comando.comandoPor;
        int marca = ctx.variaveisLocais.abrirEscopo();
        FluxoFinal fluxo = FluxoFinal::NORMAL;
        for(int i = 0; i < por.inicio->tam; i++) executarComandoFinal((*por.inicio)[i], ctx, retorno);
        while(avaliarCondicaoFinal(por.condicao, ctx)) {
            contarPassoFinal();
            fluxo = executarBlocoFinal(*por.corpo, ctx, retorno);
            if(fluxo == FluxoFinal::RETORNAR) break;
            if(fluxo == FluxoFinal::PARAR) {
                fluxo = FluxoFinal::NORMAL;
                break;
            }
            fluxo = FluxoFinal::NORMAL; // CONTINUAR segue pro passo
            for(int i = 0; i < por.passo->tam; i++) executarComandoFinal((*por.passo)[i], ctx, retorno);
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
        for(int i = 0; i < globaisDeclarados.tam; i++) {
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
inline bool GeradorIR::tentarAvaliarFinal(const char* nome, const Vetor<ArgumentoIR>& argumentos, ArgumentoIR* resultado) {
    const DeclaracaoFuncao* funcao = nullptr;
    if(!corposFuncoesUsuario.buscar(nome, &funcao) || !funcao->ehFinal || funcao->ehExterna || funcao->ehVariadica) return false;
    if(argumentos.tam != funcao->parametros.tam) return false;
    if(funcao->tipoRetorno.ehNulo || tipoEhPonteiro(funcao->tipoRetorno.tipo)) return false;
    for(int i = 0; i < argumentos.tam; i++) {
        const Parametro& par = funcao->parametros[i];
        if(argumentos[i].tipo != ArgumentoIR::Tipo::IMEDIATO || argumentos[i].ehPonteiro || tipoEhPonteiro(par.tipo) || par.nomeEspaco) return false;
    }
    if(profundidadeFinal == 0) passosFinal = 0;
    profundidadeFinal++;
    Vetor<DadoEstaticoIR> dados;
    dados.iniciar();
    ContextoFuncao ctx(*funcao, dados);
    ctx.variaveisLocais.iniciar(0);
    bool ok = false;
    const char* estouro = nullptr;
    try {
        if(profundidadeFinal > LIMITE_PROFUNDIDADE_FINAL) throw EstouroFinal{"recursão profunda demais"};
        vincularFinaisGlobais(ctx);
        for(int i = 0; i < argumentos.tam; i++) {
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
    for(int i = 0; i < dados.tam; i++) dados[i].liberar();
    dados.liberar();
    ctx.variaveisLocais.liberar();
    ctx.liberar();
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
    if(t == Expressao::Tipo::CONVERSAO) {
        if(e.valor) return "conversão para espaço";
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
        if(strchr(e.nomeFuncao, '.')) return "chamada de método";
        const DeclaracaoFuncao* chamada = nullptr;
        if(corposFuncoesUsuario.buscar(e.nomeFuncao, &chamada) && !chamada->ehFinal) return "chamada de função que não é 'final'";
        for(int i = 0; i < e.argumentosFuncao->tam; i++) {
            const char* motivo = motivoExpressaoFinal((*e.argumentosFuncao)[i]);
            if(motivo) return motivo;
        }
        return nullptr;
    }
    return "expressão que não dá pra avaliar na compilação (texto, ponteiro, campo, #chamada_sistema, atribuição...)";
}

inline void GeradorIR::conferirBlocoFinal(const Vetor<Comando>& corpo, const DeclaracaoFuncao& funcao) {
    for(int i = 0; i < corpo.tam; i++) {
        const Comando& comando = corpo[i];
        const char* motivo = nullptr;
        if(comando.tipo == Comando::Tipo::DECLARACAO_VARIAVEL) {
            const DeclaracaoVariavel& decl = comando.declaracaoVariavel;
            if(decl.ehArray || decl.ehChamadaSistema || decl.temLista || decl.nomeEspaco || tipoEhPonteiro(decl.tipo)) motivo = "variável local só pode ser escalar (sem array, ponteiro nem espaço)";
            else motivo = motivoExpressaoFinal(decl.valorInicial);
        } else if(comando.tipo == Comando::Tipo::REATRIBUICAO) {
            motivo = motivoExpressaoFinal(comando.reatribuicao.valor);
        } else if(comando.tipo == Comando::Tipo::SE) {
            motivo = motivoCondicaoFinal(comando.comandoSe.condicao);
            conferirBlocoFinal(*comando.comandoSe.entao, funcao);
            if(comando.comandoSe.temSenao) conferirBlocoFinal(*comando.comandoSe.senaoCorpo, funcao);
        } else if(comando.tipo == Comando::Tipo::ENQUANTO) {
            motivo = motivoCondicaoFinal(comando.comandoEnquanto.condicao);
            conferirBlocoFinal(*comando.comandoEnquanto.corpo, funcao);
        } else if(comando.tipo == Comando::Tipo::POR) {
            motivo = motivoCondicaoFinal(comando.comandoPor.condicao);
            conferirBlocoFinal(*comando.comandoPor.inicio, funcao);
            conferirBlocoFinal(*comando.comandoPor.passo, funcao);
            conferirBlocoFinal(*comando.comandoPor.corpo, funcao);
        } else if(comando.tipo == Comando::Tipo::RETORNE) {
            if(comando.comandoRetorne.temValor) motivo = motivoExpressaoFinal(comando.comandoRetorne.valor);
        } else if(comando.tipo != Comando::Tipo::PARE && comando.tipo != Comando::Tipo::CONTINUE) {
            motivo = "comando não permitido (só declaração, atribuição, se, enquanto, por, pare, continue e retorne)";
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
    for(int i = 0; i < funcao.parametros.tam; i++) {
        const Parametro& par = funcao.parametros[i];
        if(par.nomeEspaco || par.ehVariadico || tipoEhPonteiro(par.tipo)) falhar("Função '", nomeStr, "' é 'final': o parâmetro '", par.nome, "' precisa ser um valor escalar");
    }
    conferirBlocoFinal(funcao.corpo, funcao);
}