// compilador/ir/gerador_expressoes.h
#pragma once
#include "geradorir.h"
#include <limits.h>

// calcula "esq OP dir" em tempo de compilação quando os dois lados são IMEDIATO...
inline bool dobrarConstantes(OperadorAritmetico op, const ArgumentoIR& esq, const ArgumentoIR& dir, ArgumentoIR& resultado) {
    if(esq.tipo != ArgumentoIR::Tipo::IMEDIATO || dir.tipo != ArgumentoIR::Tipo::IMEDIATO) return false;
    if(esq.ehPonteiro || dir.ehPonteiro) return false;
    if(esq.ehFlutuante != dir.ehFlutuante) return false;
    ArgumentoIR r;
    r.tipo = ArgumentoIR::Tipo::IMEDIATO;
    if(esq.ehFlutuante) {
        if(esq.larguraBytes != dir.larguraBytes) return false;
        double a, b;
        if(esq.larguraBytes == 4) {
            unsigned int bitsA = (unsigned int)esq.imediato;
            unsigned int bitsB = (unsigned int)dir.imediato;
            float fa, fb;
            memcpy(&fa, &bitsA, 4);
            memcpy(&fb, &bitsB, 4);
            a = fa;
            b = fb;
        } else {
            memcpy(&a, &esq.imediato, 8);
            memcpy(&b, &dir.imediato, 8);
        }
        double c;
        if(op == OperadorAritmetico::SOMA) c = a + b;
        else if(op == OperadorAritmetico::SUBTRACAO) c = a - b;
        else if(op == OperadorAritmetico::MULTIPLICACAO) c = a * b;
        else if(op == OperadorAritmetico::DIVISAO) c = a / b;
        else return false;
        if(esq.larguraBytes == 4) {
            float f = (float)c;
            unsigned int bits;
            memcpy(&bits, &f, 4);
            r.imediato = (long)bits;
        } else {
            memcpy(&r.imediato, &c, 8);
        }
        r.larguraBytes = esq.larguraBytes;
        r.ehFlutuante = true;
        resultado = r;
        return true;
    }
    long a = esq.imediato;
    long b = dir.imediato;
    bool deslocamento = op == OperadorAritmetico::DESL_ESQ || op == OperadorAritmetico::DESL_DIR;
    int largura = deslocamento ? esq.larguraBytes : (esq.larguraBytes > dir.larguraBytes ? esq.larguraBytes : dir.larguraBytes);
    if(largura < 4) largura = 4;
    if(largura == 4) {
        a = (long)(int)a;
        if(!deslocamento) b = (long)(int)b;
    }
    long c;
    switch(op) {
        case OperadorAritmetico::SOMA: c = (long)((unsigned long)a + (unsigned long)b); break;
        case OperadorAritmetico::SUBTRACAO: c = (long)((unsigned long)a - (unsigned long)b); break;
        case OperadorAritmetico::MULTIPLICACAO: c = (long)((unsigned long)a * (unsigned long)b); break;
        case OperadorAritmetico::DIVISAO:
            if(b == 0 || (b == -1 && a == LONG_MIN)) return false;
            c = a / b;
            break;
        case OperadorAritmetico::MODULO:
            if(b == 0 || (b == -1 && a == LONG_MIN)) return false;
            c = a % b;
            break;
        case OperadorAritmetico::E_BIT: c = a & b; break;
        case OperadorAritmetico::OU_BIT: c = a | b; break;
        case OperadorAritmetico::XOU: c = a ^ b; break;
        case OperadorAritmetico::DESL_ESQ:
            if(b < 0 || b >= largura * 8) return false;
            c = (long)((unsigned long)a << b);
            break;
        case OperadorAritmetico::DESL_DIR:
            if(b < 0 || b >= largura * 8) return false;
            if(esq.sinalizado) c = a >> b;
            else c = (largura == 4) ? (long)((unsigned int)a >> b) : (long)((unsigned long)a >> b);
            break;
        default: return false;
    }
    if(largura == 4) c = (long)(int)c;
    r.imediato = c;
    r.larguraBytes = largura;
    resultado = r;
    return true;
}

inline long inteiroDoImediato(const ArgumentoIR& a) {
    return a.larguraBytes == 4 ? (long)(int)a.imediato : a.imediato;
}

inline double realDoImediato(const ArgumentoIR& a) {
    if(!a.ehFlutuante) return (double)inteiroDoImediato(a);
    if(a.larguraBytes == 4) {
        unsigned int bits = (unsigned int)a.imediato;
        float f;
        memcpy(&f, &bits, 4);
        return f;
    }
    double d;
    memcpy(&d, &a.imediato, 8);
    return d;
}

inline bool compararImediatos(OperadorComparacao op, const ArgumentoIR& esq, const ArgumentoIR& dir, bool& resultado) {
    if(esq.tipo != ArgumentoIR::Tipo::IMEDIATO || dir.tipo != ArgumentoIR::Tipo::IMEDIATO) return false;
    if(esq.ehPonteiro || dir.ehPonteiro) return false;
    int ordem;
    if(esq.ehFlutuante || dir.ehFlutuante) {
        double a = realDoImediato(esq);
        double b = realDoImediato(dir);
        if(a != a || b != b) return false;
        ordem = a < b ? -1 : (a > b ? 1 : 0);
    } else {
        long a = inteiroDoImediato(esq);
        long b = inteiroDoImediato(dir);
        ordem = a < b ? -1 : (a > b ? 1 : 0);
    }
    if(op == OperadorComparacao::IGUAL) resultado = ordem == 0;
    else if(op == OperadorComparacao::DIFERENTE) resultado = ordem != 0;
    else if(op == OperadorComparacao::MAIOR) resultado = ordem > 0;
    else if(op == OperadorComparacao::MENOR) resultado = ordem < 0;
    else if(op == OperadorComparacao::MAIOR_IGUAL) resultado = ordem >= 0;
    else resultado = ordem <= 0;
    return true;
}

inline const char* nomeMetodoOperador(OperadorAritmetico op);

inline ArgumentoIR GeradorIR::resolverExpressao(const Expressao& expressao, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(expressao.tipo == Expressao::Tipo::LISTA) {
        falhar("Lista '{ ... }' só vale na inicialização de uma variável de espaço que tenha um método '@lista'");
    }
    if(expressao.tipo == Expressao::Tipo::NOVO) {
        // "novo Nome(args)": malocar do corpo, depois "Nome_.criar(objeto, args...)". Sem construtor, zera os campos.
        int id = obterIdEspaco(expressao.nomeFuncao.c_str());
        if(espacos.declaracoes[id]->ehInterface) {
            falhar("'", expressao.nomeFuncao, "' é #interface: não pode ser criada com 'novo'");
        }
        int slot = ctx.variaveisLocais.proximoSlot++;
        emitirAlocar(slot, id, saida, ctx);
        ArgumentoIR objeto = argumentoEspaco(slot, id);
        if(!temConstrutor(id)) {
            if(!expressao.argumentosFuncao.empty()) {
                falhar("Espaço '", expressao.nomeFuncao, "' não tem construtor, mas 'novo' recebeu argumentos");
            }
            zerarEspaco(objeto, id, saida);
            return objeto;
        }
        std::string nomeVar = "#novo" + std::to_string(slot);
        ctx.variaveisLocais.definirComSlot(nomeVar, copiarArgumento(objeto), slot);
        std::string nomeCriar = espacos.declaracoes[id]->nome + "_.criar";
        std::vector<Expressao> args;
        Expressao este = criarIdentificador(nomeVar);
        args.push_back(este);
        for(size_t i = 0; i < expressao.argumentosFuncao.size(); i++) args.push_back(expressao.argumentosFuncao[i]);
        ComandoIR comando = montarChamada(nomeCriar.c_str(), {});
        resolverArgumentosChamada(nomeCriar.c_str(), args, comando.chamadaFuncaoUsuario.argumentos, saida, ctx);
        saida.push_back(std::move(comando));
        return objeto;
    }
    if(expressao.tipo == Expressao::Tipo::TERNARIA) {
        return resolverTernaria(expressao, saida, ctx);
    }
    if(expressao.tipo == Expressao::Tipo::CONVERSAO) {
        return resolverConversao(expressao, saida, ctx);
    }
    if(expressao.tipo == Expressao::Tipo::CHAMADA_FUNCAO) return resolverChamadaFuncaoComoValor(expressao, saida, ctx);
    if(expressao.tipo == Expressao::Tipo::CHAMADA_SISTEMA) {
        return resolverChamadaSistemaComoValor(expressao, saida, ctx);
    }
    if(expressao.tipo == Expressao::Tipo::REGISTRADOR_SISTEMA) {
        return resolverRegistradorSistema(expressao, saida, ctx);
    }
    if(expressao.tipo == Expressao::Tipo::BYTES) {
        return resolverBytes(expressao, ctx.variaveisLocais);
    }
    if(expressao.tipo == Expressao::Tipo::TEXTO_LITERAL) {
        std::string simbolo = gerarNomeSimbolo(expressao.valor);

        DadoEstaticoIR dado;
        dado.simbolo = simbolo;
        dado.valor = expressao.valor;
        ctx.dados.push_back(std::move(dado));

        ArgumentoIR arg;
        arg.tipo = ArgumentoIR::Tipo::SIMBOLO_TEXTO;
        arg.simbolo = std::move(simbolo);
        arg.imediato = 0;
        return arg;
    }
    if(expressao.tipo == Expressao::Tipo::NUMERO_LITERAL) {
        ArgumentoIR arg;
        arg.tipo = ArgumentoIR::Tipo::IMEDIATO;
        arg.imediato = atol(expressao.valor.c_str());
        arg.larguraBytes = (expressao.valor.find('L') == std::string::npos &&
                            arg.imediato >= -2147483648L && arg.imediato <= 2147483647L) ? 4 : 8;
        return arg;
    }
    if(expressao.tipo == Expressao::Tipo::DECIMAL_LITERAL) {
        const std::string& texto = expressao.valor;
        bool ehFlu = !texto.empty() && texto.back() == 'f';
        ArgumentoIR arg;
        arg.tipo = ArgumentoIR::Tipo::IMEDIATO;
        arg.ehFlutuante = true;
        if(ehFlu) {
            float f = strtof(texto.c_str(), nullptr);
            unsigned int bits;
            memcpy(&bits, &f, 4);
            arg.imediato = (long)bits;
            arg.larguraBytes = 4;
        } else {
            double d = strtod(texto.c_str(), nullptr);
            memcpy(&arg.imediato, &d, 8);
            arg.larguraBytes = 8;
        }
        return arg;
    }
    if(expressao.tipo == Expressao::Tipo::IDENTIFICADOR) {
        ArgumentoIR encontrado;
        if(!ctx.variaveisLocais.buscar(expressao.valor, &encontrado)) {
            ArgumentoIR este;
            if(ctx.variaveisLocais.buscar("este", &este) && este.idEspaco >= 0) {
                if(existeCampo(este.idEspaco, expressao.valor.c_str())) return lerCampoDeBase(este, expressao.valor.c_str(), saida, ctx);
                std::string simbolo;
                const CampoEstatico* estatico = buscarEstatico(este.idEspaco, expressao.valor.c_str(), simbolo);
                if(estatico) return resolverAcessoEstatico(simbolo, *estatico, saida, ctx);
            }
            CampoEstatico global;
            std::string simboloGlobalStr;
            if(buscarGlobalEscalar(expressao.valor.c_str(), global, simboloGlobalStr)) {
                ArgumentoIR leitura = resolverAcessoEstatico(simboloGlobalStr, global, saida, ctx);
                leitura.idEspaco = idEspacoDaGlobal(expressao.valor.c_str());
                return leitura;
            }
            falhar("Variável '", expressao.valor, "' não foi declarada");
        }
        return copiarArgumento(encontrado);
    }
    if(expressao.tipo == Expressao::Tipo::ACESSO_CAMPO) {
        return resolverAcessoCampo(expressao, saida, ctx);
    }
    if(expressao.tipo == Expressao::Tipo::ENDERECO) {
        return resolverEndereco(expressao, saida, ctx);
    }
    if(expressao.tipo == Expressao::Tipo::INDEXACAO) {
        return resolverIndexacao(expressao, saida, ctx);
    }
    if(expressao.tipo == Expressao::Tipo::ATRIBUICAO) {
        return resolverAtribuicao(expressao, saida, ctx);
    }
    // so sobra BINARIA daqui pra baixo.
    ArgumentoIR esquerda = resolverExpressao(*expressao.esquerda, saida, ctx);
    ArgumentoIR direita = resolverExpressao(*expressao.direita, saida, ctx);
    if(esquerda.tipo == ArgumentoIR::Tipo::REGISTRADOR && esquerda.idEspaco >= 0) {
        OperadorAritmetico op = expressao.operadorAritmetico;
        bool ehSomaOuSubtracao = op == OperadorAritmetico::SOMA || op == OperadorAritmetico::SUBTRACAO;
        bool inteiroNaDireita = direita.tipo == ArgumentoIR::Tipo::IMEDIATO || (direita.tipo == ArgumentoIR::Tipo::REGISTRADOR && direita.idEspaco < 0 && !direita.ehPonteiro);
        std::string nomeOperador;
        if(ehSomaOuSubtracao && !esquerda.espacoPorValor && inteiroNaDireita && !direita.ehFlutuante && !buscarMetodo(esquerda.idEspaco, nomeMetodoOperador(op), nomeOperador)) {
            long tamanho = tamDoEspaco(esquerda.idEspaco);
            ArgumentoIR pos;
            if(direita.tipo == ArgumentoIR::Tipo::IMEDIATO) {
                pos = direita;
                pos.imediato = inteiroDoImediato(direita) * tamanho;
                pos.larguraBytes = 8;
            } else {
                if(direita.larguraBytes < 8) {
                    int slotLargo = ctx.variaveisLocais.proximoSlot++;
                    empurrarReatribuicao(saida, slotLargo, direita, 8);
                    direita.registrador = slotLargo;
                    direita.larguraBytes = 8;
                }
                pos = direita;
                if(tamanho != 1) {
                    ArgumentoIR passo;
                    passo.tipo = ArgumentoIR::Tipo::IMEDIATO;
                    passo.imediato = tamanho;
                    passo.larguraBytes = 8;
                    int slotPos = ctx.variaveisLocais.proximoSlot++;
                    ComandoIR multiplicacao;
                    multiplicacao.tipo = ComandoIR::Tipo::OPERACAO_ARITMETICA;
                    multiplicacao.instrucaoOperacaoAritmetica.slotDestino = slotPos;
                    multiplicacao.instrucaoOperacaoAritmetica.esquerda = direita;
                    multiplicacao.instrucaoOperacaoAritmetica.operador = traduzirOperadorAritmetico(OperadorAritmetico::MULTIPLICACAO);
                    multiplicacao.instrucaoOperacaoAritmetica.direita = passo;
                    saida.push_back(std::move(multiplicacao));
                    pos = argumentoSlotLargura(slotPos, 8);
                }
            }
            int slotPonteiro = ctx.variaveisLocais.proximoSlot++;
            ComandoIR operacao;
            operacao.tipo = ComandoIR::Tipo::OPERACAO_ARITMETICA;
            operacao.instrucaoOperacaoAritmetica.slotDestino = slotPonteiro;
            operacao.instrucaoOperacaoAritmetica.esquerda = esquerda;
            operacao.instrucaoOperacaoAritmetica.operador = traduzirOperadorAritmetico(op);
            operacao.instrucaoOperacaoAritmetica.direita = pos;
            saida.push_back(std::move(operacao));
            ArgumentoIR resultado = argumentoSlotLargura(slotPonteiro, 8);
            resultado.ehPonteiro = esquerda.ehPonteiro;
            resultado.larguraElemento = esquerda.larguraElemento;
            resultado.elementoSinalizado = esquerda.elementoSinalizado;
            resultado.elementoFlutuante = esquerda.elementoFlutuante;
            resultado.idEspaco = esquerda.idEspaco;
            return resultado;
        }
        return resolverOperadorEspaco(op, esquerda, direita, saida, ctx);
    }
    promoverFlutuantes(esquerda, direita, saida, ctx);
    bool ehFlutuante = esquerda.ehFlutuante;
    if(ehFlutuante) {
        OperadorAritmetico opFlu = expressao.operadorAritmetico;
        if(!(opFlu == OperadorAritmetico::SOMA || opFlu == OperadorAritmetico::SUBTRACAO || opFlu == OperadorAritmetico::MULTIPLICACAO || opFlu == OperadorAritmetico::DIVISAO)) {
            falhar("Operador não suportado para flu/dobro (só +, -, * e /)");
        }
    }
    ArgumentoIR dobrado;
    if(dobrarConstantes(expressao.operadorAritmetico, esquerda, direita, dobrado)) return dobrado;

    int slot = ctx.variaveisLocais.proximoSlot++;
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::OPERACAO_ARITMETICA;
    comandoIR.instrucaoOperacaoAritmetica.slotDestino = slot;
    comandoIR.instrucaoOperacaoAritmetica.esquerda = esquerda;
    comandoIR.instrucaoOperacaoAritmetica.operador = traduzirOperadorAritmetico(expressao.operadorAritmetico);
    comandoIR.instrucaoOperacaoAritmetica.direita = direita;
    saida.push_back(std::move(comandoIR));

    int larguraResultado = (esquerda.larguraBytes > direita.larguraBytes) ? esquerda.larguraBytes : direita.larguraBytes;
    if(expressao.operadorAritmetico == OperadorAritmetico::DESL_ESQ || expressao.operadorAritmetico == OperadorAritmetico::DESL_DIR) larguraResultado = esquerda.larguraBytes;
    if(larguraResultado < 4) larguraResultado = 4;
    return argumentoSlotLargura(slot, larguraResultado, ehFlutuante);
}

inline ArgumentoIR GeradorIR::converterParaTipo(ArgumentoIR valor, bool destinoFlutuante, int larguraDestino, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(valor.tipo == ArgumentoIR::Tipo::SIMBOLO_TEXTO) return valor;
    if(!destinoFlutuante && !valor.ehFlutuante) return valor;
    if(destinoFlutuante && valor.ehFlutuante && valor.larguraBytes == larguraDestino) return valor;
    if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) {
        double d;
        if(!valor.ehFlutuante) d = (double)valor.imediato;
        else if(valor.larguraBytes == 4) {
            unsigned int bitsOrigem = (unsigned int)valor.imediato;
            float f;
            memcpy(&f, &bitsOrigem, 4);
            d = f;
        } else memcpy(&d, &valor.imediato, 8);
        if(destinoFlutuante && larguraDestino == 4) {
            float f = (float)d;
            unsigned int bits;
            memcpy(&bits, &f, 4);
            valor.imediato = (long)bits;
        } else if(destinoFlutuante) {
            memcpy(&valor.imediato, &d, 8);
        } else {
            valor.imediato = (long)d;
        }
        valor.ehFlutuante = destinoFlutuante;
        valor.larguraBytes = larguraDestino;
        return valor;
    }
    int slot = ctx.variaveisLocais.proximoSlot++;
    ComandoIR comando;
    comando.tipo = ComandoIR::Tipo::CONVERSAO_NUMERICA;
    comando.instrucaoConversaoNumerica.slotDestino = slot;
    comando.instrucaoConversaoNumerica.origem = valor;
    comando.instrucaoConversaoNumerica.larguraDestino = larguraDestino;
    comando.instrucaoConversaoNumerica.destinoFlutuante = destinoFlutuante;
    saida.push_back(std::move(comando));
    return argumentoSlotLargura(slot, larguraDestino, destinoFlutuante);
}

inline void GeradorIR::promoverFlutuantes(ArgumentoIR& esq, ArgumentoIR& dir, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(!esq.ehFlutuante && !dir.ehFlutuante) return;
    bool dobro = (esq.ehFlutuante && esq.larguraBytes == 8) || (dir.ehFlutuante && dir.larguraBytes == 8);
    int largura = dobro ? 8 : 4;
    esq = converterParaTipo(esq, true, largura, saida, ctx);
    dir = converterParaTipo(dir, true, largura, saida, ctx);
}

inline const char* nomeMetodoOperador(OperadorAritmetico op) {
    if(op == OperadorAritmetico::SOMA) return "somar";
    if(op == OperadorAritmetico::SUBTRACAO) return "subtrair";
    if(op == OperadorAritmetico::MULTIPLICACAO) return "multiplicar";
    if(op == OperadorAritmetico::DIVISAO) return "dividir";
    if(op == OperadorAritmetico::MODULO) return "modulo";
    if(op == OperadorAritmetico::E_BIT) return "e_bit";
    if(op == OperadorAritmetico::OU_BIT) return "ou_bit";
    if(op == OperadorAritmetico::XOU) return "xou";
    if(op == OperadorAritmetico::DESL_ESQ) return "desl_esq";
    return "desl_dir";
}

inline ArgumentoIR GeradorIR::resolverOperadorEspaco(OperadorAritmetico op, ArgumentoIR esquerda, ArgumentoIR direita, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    int idEspaco = esquerda.idEspaco;
    std::string nomeEspacoStr = espacos.declaracoes[idEspaco]->nome;
    std::string nomeFuncao;
    if(!buscarMetodo(idEspaco, nomeMetodoOperador(op), nomeFuncao)) {
        falhar("Espaço '", nomeEspacoStr, "' não tem o método '", nomeEspacoStr, "_", nomeMetodoOperador(op), "' (necessário pra esse operador)");
    }
    int totalParametros;
    funcoesUsuario.buscar(nomeFuncao, &totalParametros);
    if(totalParametros != 2) {
        falhar("O método '", nomeFuncao, "' precisa ter exatamente 1 parâmetro além de 'este'");
    }
    TipoRetorno tipoRetorno;
    funcoesUsuario.buscarTipoRetorno(nomeFuncao, &tipoRetorno);
    if(tipoRetorno.ehNulo) {
        falhar("O método '", nomeFuncao, "' é 'nulo' e não pode ser usado como operador");
    }
    const DeclaracaoFuncao* declaracao = nullptr;
    corposFuncoesUsuario.buscar(nomeFuncao, &declaracao);
    if(declaracao && !declaracao->parametros[1].nomeEspaco.empty()) {
        int idParametro = obterIdEspaco(declaracao->parametros[1].nomeEspaco.c_str());
        bool ehDoTipo = direita.tipo == ArgumentoIR::Tipo::REGISTRADOR && ehSubespaco(direita.idEspaco, idParametro);
        if(!ehDoTipo) {
            if(direita.tipo == ArgumentoIR::Tipo::REGISTRADOR && direita.idEspaco >= 0) {
                falhar("O operando direito de '", nomeFuncao, "' é de outro espaço");
            }
            direita = criarTemporarioDeValor(idParametro, direita, saida, ctx);
        } else if(declaracao->parametros[1].tipo == TipoVariavel::ESPACO) {
            direita = criarCopiaEspaco(direita, idParametro, saida, ctx);
        }
    }
    int posTabela = -1;
    if(!esquerda.espacoPorValor && !espacos.declaracoes[idEspaco]->ehInterface && metodoEhSobreposto(idEspaco, nomeMetodoOperador(op))) {
        posTabela = posicaoNaTabela(idEspaco, nomeMetodoOperador(op));
    }
    ArgumentoIR referenciaSlot;
    if(posTabela >= 0) {
        ComandoIR comandoTabela;
        comandoTabela.tipo = ComandoIR::Tipo::CHAMADA_FUNCAO_USUARIO;
        preencherChamadaTabela(esquerda, posTabela, comandoTabela.chamadaFuncaoUsuario, saida, ctx);
        comandoTabela.chamadaFuncaoUsuario.argumentos.push_back(esquerda);
        comandoTabela.chamadaFuncaoUsuario.argumentos.push_back(direita);
        referenciaSlot = capturarChamada(comandoTabela, tipoRetorno.tipo, saida, ctx);
    } else {
        ComandoIR comandoIR = montarChamada(nomeFuncao.c_str(), {esquerda, direita});
        referenciaSlot = capturarChamada(comandoIR, tipoRetorno.tipo, saida, ctx);
    }
    if(tipoRetorno.tipo == TipoVariavel::ESPACO_PONTEIRO) {
        referenciaSlot.idEspaco = idEspaco;
        referenciaSlot.ehTemporario = true;
        registrarTemporario(referenciaSlot.registrador, idEspaco, true, ctx);
    }
    return referenciaSlot;
}

inline ArgumentoIR GeradorIR::resolverBytes(const Expressao& expressao, TabelaVariaveisLocais& variaveisLocais) {
    long tamanho;
    if(expressao.bytesEhTipoLiteral) {
        tamanho = larguraDoTipo(expressao.bytesTipoLiteral);
    } else {
        ArgumentoIR encontrado;
        CampoEstatico global;
        std::string simboloGlobalStr;
        if(variaveisLocais.buscar(expressao.bytesNomeVariavel, &encontrado, nullptr)) {
            if(encontrado.espacoPorValor && encontrado.idEspaco >= 0) tamanho = tamDoEspaco(encontrado.idEspaco);
            else tamanho = encontrado.larguraBytes;
        } else if(buscarGlobalEscalar(expressao.bytesNomeVariavel.c_str(), global, simboloGlobalStr)) {
            tamanho = larguraDoTipo(global.tipo);
        } else {
            int idEspaco = espacos.buscar(expressao.bytesNomeVariavel);
            if(idEspaco < 0) {
                falhar("'", expressao.bytesNomeVariavel, "' não é uma variável nem um espaço (usado em 'bytes(...)')");
            }
            tamanho = tamDoEspaco(idEspaco);
        }
    }
    ArgumentoIR arg;
    arg.tipo = ArgumentoIR::Tipo::IMEDIATO;
    arg.imediato = tamanho;
    return arg;
}

inline ArgumentoIR GeradorIR::resolverConversao(const Expressao& expressao, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR valor = resolverExpressao(*expressao.esquerda, saida, ctx);
    if(valor.tipo == ArgumentoIR::Tipo::SIMBOLO_TEXTO) {
        falhar("Erro: nao e possivel converter um texto literal para outro tipo");
    }
    if(expressao.tipoConversao == TipoVariavel::BOOL) {
        if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) {
            if(valor.ehFlutuante) {
                ArgumentoIR comoDobro = converterParaTipo(valor, true, 8, saida, ctx);
                double d;
                memcpy(&d, &comoDobro.imediato, 8);
                valor.imediato = (d != 0.0) ? 1 : 0;
                valor.ehFlutuante = false;
            } else {
                valor.imediato = (valor.imediato != 0) ? 1 : 0;
            }
            valor.larguraBytes = 1;
            return valor;
        }
        ArgumentoIR zero = imediatoInt(0);
        promoverFlutuantes(valor, zero, saida, ctx);
        int slot = ctx.variaveisLocais.proximoSlot++;
        atribuirMarcacao(slot, 0, saida);
        ComandoIR comandoSe;
        comandoSe.tipo = ComandoIR::Tipo::SE;
        comandoSe.instrucaoSe.esquerda = valor;
        comandoSe.instrucaoSe.operador = OperadorComparacao::DIFERENTE;
        comandoSe.instrucaoSe.direita = zero;
        atribuirMarcacao(slot, 1, comandoSe.instrucaoSe.entao);
        saida.push_back(std::move(comandoSe));
        return argumentoSlotLargura(slot, 1);
    }
    bool destinoFlutuante = tipoEhFlutuante(expressao.tipoConversao);
    if(destinoFlutuante || valor.ehFlutuante) {
        ArgumentoIR convertido = converterParaTipo(valor, destinoFlutuante, larguraDoTipo(expressao.tipoConversao), saida, ctx);
        convertido.sinalizado = tipoEhSinalizado(expressao.tipoConversao);
        convertido.elementoSinalizado = elementoEhSinalizado(expressao.tipoConversao);
        convertido.larguraElemento = larguraElementoApontado(expressao.tipoConversao);
        convertido.elementoFlutuante = elementoEhFlutuante(expressao.tipoConversao);
        return convertido;
    }
    int larguraNova = larguraDoTipo(expressao.tipoConversao);
    bool sinalNovo = tipoEhSinalizado(expressao.tipoConversao);
    if(valor.tipo == ArgumentoIR::Tipo::REGISTRADOR && larguraNova > valor.larguraBytes) {
        int slot = ctx.variaveisLocais.proximoSlot++;
        empurrarReatribuicao(saida, slot, valor, larguraNova);
        valor.registrador = slot;
    }
    valor.larguraBytes = larguraNova;
    valor.sinalizado = sinalNovo;
    valor.elementoSinalizado = elementoEhSinalizado(expressao.tipoConversao);
    valor.larguraElemento = larguraElementoApontado(expressao.tipoConversao);
    valor.elementoFlutuante = elementoEhFlutuante(expressao.tipoConversao);
    if(!expressao.valor.empty() && valor.tipo == ArgumentoIR::Tipo::REGISTRADOR) {
        valor.idEspaco = obterIdEspaco(expressao.valor.c_str());
        valor.espacoPorValor = false;
    } else if(valor.tipo == ArgumentoIR::Tipo::REGISTRADOR) {
        valor.idEspaco = -1;
        valor.espacoPorValor = false;
        if(!tipoEhPonteiro(expressao.tipoConversao)) valor.ehPonteiro = false;
    }
    if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) {
        if(valor.larguraBytes == 1) valor.imediato = sinalNovo ? (long)(signed char)valor.imediato : (valor.imediato & 0xFF);
        else if(valor.larguraBytes == 2) valor.imediato = sinalNovo ? (long)(short)valor.imediato : (valor.imediato & 0xFFFF);
        else if(valor.larguraBytes == 4) valor.imediato = valor.imediato & 0xFFFFFFFFL;
    }
    return valor;
}

inline ArgumentoIR GeradorIR::resolverChamadaSistemaComoValor(const Expressao& expressao, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    const ChamadaSistemaCrua& chamada = *expressao.chamadaSistema;
    if(chamada.identificadores.empty()) {
        falhar("#chamada_sistema precisa de ao menos o número da chamada de sistema");
    }
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::CHAMADA_SISTEMA_CRUA;
    for(size_t i = 0; i < chamada.identificadores.size(); i++) {
        comandoIR.chamadaSistemaCrua.argumentos.push_back(resolverExpressao(chamada.identificadores[i], saida, ctx));
    }
    int slot = ctx.variaveisLocais.proximoSlot++;
    comandoIR.chamadaSistemaCrua.capturaResultado = true;
    comandoIR.chamadaSistemaCrua.slotDestino = slot;
    saida.push_back(std::move(comandoIR));

    return argumentoSlotLargura(slot, 8);
}

inline ArgumentoIR GeradorIR::resolverTernaria(const Expressao& expressao, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    ComandoIR comandoSe;
    comandoSe.tipo = ComandoIR::Tipo::SE;
    resolverCondicao(*expressao.condicaoTernaria, saida, ctx, comandoSe.instrucaoSe.esquerda, comandoSe.instrucaoSe.operador, comandoSe.instrucaoSe.direita);
    comandoSe.instrucaoSe.temSenao = true;
    std::vector<ComandoIR>& blocoEntao = comandoSe.instrucaoSe.entao;
    std::vector<ComandoIR>& blocoSenao = comandoSe.instrucaoSe.senaoCorpo;

    ArgumentoIR valorEntao = resolverExpressao(*expressao.esquerda, blocoEntao, ctx);
    ArgumentoIR valorSenao = resolverExpressao(*expressao.direita, blocoSenao, ctx);
    bool flutuante = valorEntao.ehFlutuante || valorSenao.ehFlutuante;
    int largura;
    if(flutuante) {
        bool dobro = (valorEntao.ehFlutuante && valorEntao.larguraBytes == 8) || (valorSenao.ehFlutuante && valorSenao.larguraBytes == 8);
        largura = dobro ? 8 : 4;
        valorEntao = converterParaTipo(valorEntao, true, largura, blocoEntao, ctx);
        valorSenao = converterParaTipo(valorSenao, true, largura, blocoSenao, ctx);
    } else {
        largura = (valorEntao.larguraBytes > valorSenao.larguraBytes) ? valorEntao.larguraBytes : valorSenao.larguraBytes;
        if(largura < 4) largura = 4;
    }
    if(valorEntao.tipo == ArgumentoIR::Tipo::IMEDIATO) valorEntao.larguraBytes = largura;
    if(valorSenao.tipo == ArgumentoIR::Tipo::IMEDIATO) valorSenao.larguraBytes = largura;

    bool verdade;
    if(blocoEntao.empty() && blocoSenao.empty()
       && valorEntao.tipo == ArgumentoIR::Tipo::IMEDIATO && valorSenao.tipo == ArgumentoIR::Tipo::IMEDIATO
       && compararImediatos(comandoSe.instrucaoSe.operador, comandoSe.instrucaoSe.esquerda, comandoSe.instrucaoSe.direita, verdade)) {
        return verdade ? valorEntao : valorSenao;
    }

    int slot = ctx.variaveisLocais.proximoSlot++;
    empurrarReatribuicao(blocoEntao, slot, valorEntao, largura);
    empurrarReatribuicao(blocoSenao, slot, valorSenao, largura);
    saida.push_back(std::move(comandoSe));

    ArgumentoIR referenciaSlot = argumentoSlotLargura(slot, largura, flutuante);
    const ArgumentoIR& modelo = (valorEntao.ehPonteiro || valorEntao.idEspaco >= 0) ? valorEntao : valorSenao;
    referenciaSlot.ehPonteiro = modelo.ehPonteiro;
    referenciaSlot.larguraElemento = modelo.larguraElemento;
    referenciaSlot.elementoSinalizado = modelo.elementoSinalizado;
    referenciaSlot.elementoFlutuante = modelo.elementoFlutuante;
    referenciaSlot.idEspaco = modelo.idEspaco;
    return referenciaSlot;
}

inline ArgumentoIR GeradorIR::congelarValor(ArgumentoIR valor, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(valor.tipo != ArgumentoIR::Tipo::REGISTRADOR || valor.ehTemporario) return valor;
    int slot = ctx.variaveisLocais.proximoSlot++;
    empurrarReatribuicao(saida, slot, valor, valor.larguraBytes);
    valor.registrador = slot;
    return valor;
}

inline ArgumentoIR GeradorIR::resolverAtribuicao(const Expressao& expressao, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    const Expressao& destino = *expressao.esquerda;
    if(destino.tipo == Expressao::Tipo::INDEXACAO) {
        ArgumentoIR ponteiro = resolverPonteiroDaExpressao(*destino.esquerda, saida, ctx);
        ArgumentoIR indice = resolverExpressao(*destino.direita, saida, ctx);
        ArgumentoIR valor = congelarValor(resolverExpressao(*expressao.direita, saida, ctx), saida, ctx);
        return gravarEmIndexacao(ponteiro, indice, valor, saida, ctx);
    }
    if(destino.tipo == Expressao::Tipo::IDENTIFICADOR) {
        ArgumentoIR existente;
        if(ctx.variaveisLocais.buscar(destino.valor, &existente) && existente.espacoPorValor) {
            falhar("Atribuição de espaço por valor só vale como comando(não como valor de expressão)");
        }
        ArgumentoIR valor = congelarValor(resolverExpressao(*expressao.direita, saida, ctx), saida, ctx);
        return gravarEmVariavel(destino.valor.c_str(), valor, saida, ctx);
    }
    if(destino.esquerda->tipo != Expressao::Tipo::IDENTIFICADOR) {
        ArgumentoIR baseComposta = resolverExpressao(*destino.esquerda, saida, ctx);
        ArgumentoIR valorComposto = congelarValor(resolverExpressao(*expressao.direita, saida, ctx), saida, ctx);
        return gravarEmCampoBase(baseComposta, destino.valor.c_str(), valorComposto, saida, ctx);
    }
    ArgumentoIR valor = congelarValor(resolverExpressao(*expressao.direita, saida, ctx), saida, ctx);
    return gravarEmCampo(destino.esquerda->valor.c_str(), destino.valor.c_str(), valor, saida, ctx);
}

inline ArgumentoIR GeradorIR::resolverRegistradorSistema(const Expressao& expressao, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    RegistradorSistemaId registrador;
    if(!obterRegistradorSistemaId(expressao.valor.c_str(), &registrador)) {
        falhar("Registrador de sistema '", expressao.valor, "' desconhecido");
    }
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::REGISTRADOR_SISTEMA;
    comandoIR.instrucaoRegistradorSistema.registrador = registrador;
    comandoIR.instrucaoRegistradorSistema.slotDestino = -1;
    if(expressao.esquerda) {
        ArgumentoIR valor = resolverExpressao(*expressao.esquerda, saida, ctx);
        valor = converterParaTipo(valor, false, 8, saida, ctx);
        if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) valor.larguraBytes = 8;
        comandoIR.instrucaoRegistradorSistema.escrever = true;
        comandoIR.instrucaoRegistradorSistema.valor = valor;
        saida.push_back(std::move(comandoIR));
        return imediatoInt(0);
    }
    int slot = ctx.variaveisLocais.proximoSlot++;
    comandoIR.instrucaoRegistradorSistema.escrever = false;
    comandoIR.instrucaoRegistradorSistema.slotDestino = slot;
    saida.push_back(std::move(comandoIR));
    return argumentoSlotLargura(slot, 8);
}