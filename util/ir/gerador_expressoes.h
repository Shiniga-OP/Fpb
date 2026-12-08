// util/ir/gerador_expressoes.h
#pragma once
#include "geradorir.h"
#include <limits.h>

// calcula "esq OP dir" em tempo de compilação quando os dois lados são IMEDIATO. Devolve false se não dá pra dobrar(divisão por zero, deslocamento fora da largura, ponteiro...): aí a operação segue pro tempo de execução como antes
// Usa a mesma regra de largura do resultado de resolverExpressao: a maior dos dois(a do esquerdo no deslocamento), no mínimo 4
inline bool dobrarConstantes(OperadorAritmetico op, const ArgumentoIR& esq, const ArgumentoIR& dir, ArgumentoIR& resultado) {
    if(esq.tipo != ArgumentoIR::Tipo::IMEDIATO || dir.tipo != ArgumentoIR::Tipo::IMEDIATO) return false;
    if(esq.ehPonteiro || dir.ehPonteiro) return false;
    if(esq.ehFlutuante != dir.ehFlutuante) return false;
    ArgumentoIR r;
    r.tipo = ArgumentoIR::Tipo::IMEDIATO;
    r.simbolo = nullptr;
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
        // em largura 4 a arquitetura opera em w: o imediato de 4 bytes (guardado sem sinal) vale como int. Em deslocamento a quantidade (dir) não é normalizada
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
            // mesma regra da arquitetura: esquerda com sinal faz deslocamento aritmético(asr), sem sinal(car, bool) faz lógico(lsr)
            if(esq.sinalizado) c = a >> b;
            else c = (largura == 4) ? (long)((unsigned int)a >> b) : (long)((unsigned long)a >> b);
            break;
        default: return false;
    }
    if(largura == 4) c = (long)(int)c; // trunca em 32 bits com sinal, como a operação faria em w
    r.imediato = c;
    r.larguraBytes = largura;
    resultado = r;
    return true;
}
// valor inteiro de um IMEDIATO como a arquitetura o enxerga: em largura 4 o imediato guardado sem sinal vale como int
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

// decide "esq OP dir" em tempo de compilação quando os dois lados são IMEDIATO. Devolve false se não dá(ponteiro, NaN): aí a comparação segue pro tempo de execução.
inline bool compararImediatos(OperadorComparacaoIR op, const ArgumentoIR& esq, const ArgumentoIR& dir, bool& resultado) {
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
    if(op == OperadorComparacaoIR::IGUAL) resultado = ordem == 0;
    else if(op == OperadorComparacaoIR::DIFERENTE) resultado = ordem != 0;
    else if(op == OperadorComparacaoIR::MAIOR) resultado = ordem > 0;
    else if(op == OperadorComparacaoIR::MENOR) resultado = ordem < 0;
    else if(op == OperadorComparacaoIR::MAIOR_IGUAL) resultado = ordem >= 0;
    else resultado = ordem <= 0;
    return true;
}

inline const char* nomeMetodoOperador(OperadorAritmetico op);

// resolve qualquer Expressao (literal, identificador, chamada de função, conversão, indexação, bytes ou binária) pra um
// ArgumentoIR com seu valor final. "saida" recebe as instruções auxiliares que a resolução precisar emitir ANTES do
// valor ficar pronto. É a ÚNICA rota de resolução de expressão do gerador.
inline ArgumentoIR GeradorIR::resolverExpressao(const Expressao& expressao, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(expressao.tipo == Expressao::Tipo::LISTA) {
        falhar("Lista '{ ... }' só vale na inicialização de uma variável de espaço que tenha um método '@lista'");
    }
    if(expressao.tipo == Expressao::Tipo::NOVO) {
        // "novo Nome(args)": malocar do corpo, depois "Nome_.criar(objeto, args...)". Sem construtor, zera os campos.
        // Não é temporário: quem recebe o ponteiro é o dono e libera com "apagar".
        int id = obterIdEspaco(expressao.nomeFuncao);
        if(espacos.declaracoes[id]->ehInterface) {
            falhar("'", expressao.nomeFuncao, "' é #interface: não pode ser criada com 'novo'");
        }
        int slot = ctx.variaveisLocais.proximoSlot++;
        emitirAlocar(slot, id, saida, ctx);
        ArgumentoIR objeto = argumentoEspaco(slot, id);
        if(!temConstrutor(id)) {
            if(expressao.argumentosFuncao->tam > 0) {
                falhar("Espaço '", expressao.nomeFuncao, "' não tem construtor, mas 'novo' recebeu argumentos");
            }
            zerarEspaco(objeto, id, saida);
            return objeto;
        }
        // nome interno(não escrevível no fonte) pra o "este" do construtor enxergar o slot
        std::string nomeVar = "#novo" + std::to_string(slot);
        ctx.variaveisLocais.definirComSlot(nomeVar.c_str(), copiarArgumento(objeto), slot);
        std::string nomeCriar = std::string(espacos.declaracoes[id]->nome) + "_.criar";
        Vetor<Expressao> args;
        args.iniciar();
        Expressao este = criarIdentificador(nomeVar.c_str());
        args.empurrar(este);
        for(int i = 0; i < expressao.argumentosFuncao->tam; i++) args.empurrar((*expressao.argumentosFuncao)[i]);
        ComandoIR comando = montarChamada(nomeCriar.c_str(), {});
        resolverArgumentosChamada(nomeCriar.c_str(), args, comando.chamadaFuncaoUsuario.argumentos, saida, ctx);
        saida.empurrar(comando);
        free(este.valor);
        args.liberar();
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
        char* simbolo = gerarNomeSimbolo(expressao.valor);

        DadoEstaticoIR dado;
        dado.simbolo = strdup(simbolo);
        dado.valor = strdup(expressao.valor);
        dado.tamanho = (int)strlen(expressao.valor);
        ctx.dados.empurrar(dado);

        ArgumentoIR arg;
        arg.tipo = ArgumentoIR::Tipo::SIMBOLO_TEXTO;
        arg.simbolo = simbolo; // transfere posse pro ArgumentoIR
        arg.imediato = 0;
        return arg;
    }
    if(expressao.tipo == Expressao::Tipo::NUMERO_LITERAL) {
        ArgumentoIR arg;
        arg.tipo = ArgumentoIR::Tipo::IMEDIATO;
        arg.simbolo = nullptr;
        arg.imediato = atol(expressao.valor);
        // literal numerico solto(ex: "10" em "quociente * 10") e' tratado como "int"(32 bits) por padrao, o tipo "natural" da linguagem: se combinado com um "longo"(64 bits) numa operacao, a regra de promocao em resolverExpressao(BINARIA) ja expande o resultado pra 64 bits. Excecoes: com sufixo "L", ou se o valor nao cabe em 32 bits com sinal, vira 8 bytes, senao o arm64 truncaria o imediato pra 32 bits ao montar com movz/movk em w
        arg.larguraBytes = (!strchr(expressao.valor, 'L') && arg.imediato >= -2147483648L && arg.imediato <= 2147483647L) ? 4 : 8;
        return arg;
    }
    if(expressao.tipo == Expressao::Tipo::DECIMAL_LITERAL) {
        // sem sufixo e dobro(64 bits); com "f" no fim e flu(32 bits). O imediato guarda o padrao de bits.
        const char* texto = expressao.valor;
        bool ehFlu = texto[strlen(texto) - 1] == 'f';
        ArgumentoIR arg;
        arg.tipo = ArgumentoIR::Tipo::IMEDIATO;
        arg.simbolo = nullptr;
        arg.ehFlutuante = true;
        if(ehFlu) {
            float f = strtof(texto, nullptr);
            unsigned int bits;
            memcpy(&bits, &f, 4);
            arg.imediato = (long)bits;
            arg.larguraBytes = 4;
        } else {
            double d = strtod(texto, nullptr);
            memcpy(&arg.imediato, &d, 8);
            arg.larguraBytes = 8;
        }
        return arg;
    }
    if(expressao.tipo == Expressao::Tipo::IDENTIFICADOR) {
        // identificador: variável local, campo de "este" ou global escalar.
        ArgumentoIR encontrado;
        if(!ctx.variaveisLocais.buscar(expressao.valor, &encontrado)) {
            // nome solto dentro de um método: campo de instância ou estatico da classe de "este"
            ArgumentoIR este;
            if(ctx.variaveisLocais.buscar("este", &este) && este.idEspaco >= 0) {
                if(existeCampo(este.idEspaco, expressao.valor)) return lerCampoDeBase(este, expressao.valor, saida, ctx);
                std::string simbolo;
                const CampoEstatico* estatico = buscarEstatico(este.idEspaco, expressao.valor, simbolo);
                if(estatico) return resolverAcessoEstatico(simbolo, *estatico, saida, ctx);
            }
            // global escalar: lida da memória a cada uso
            CampoEstatico global;
            std::string simboloGlobalStr;
            if(buscarGlobalEscalar(expressao.valor, global, simboloGlobalStr)) {
                ArgumentoIR leitura = resolverAcessoEstatico(simboloGlobalStr, global, saida, ctx);
                leitura.idEspaco = idEspacoDaGlobal(expressao.valor);
                return leitura;
            }
            falhar("Variável '", expressao.valor, "' não foi declarada");
        }
        // cópia independente: quem chamou resolverExpressao e dono do resultado.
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
            // "ptr + n" e "ptr - n" num ponteiro de espaço sem o método do operador: anda n corpos, ou seja n * tamanho do espaço bytes
            long tamanho = tamDoEspaco(esquerda.idEspaco);
            ArgumentoIR pos;
            if(direita.tipo == ArgumentoIR::Tipo::IMEDIATO) {
                pos = direita;
                pos.imediato = inteiroDoImediato(direita) * tamanho;
                pos.larguraBytes = 8;
            } else {
                if(direita.larguraBytes < 8) {
                    // alarga antes de multiplicar: a arquitetura estende o sinal conforme a largura de origem
                    int slotLargo = ctx.variaveisLocais.proximoSlot++;
                    empurrarReatribuicao(saida, slotLargo, direita, 8);
                    direita.registrador = slotLargo;
                    direita.larguraBytes = 8;
                }
                pos = direita;
                if(tamanho != 1) {
                    ArgumentoIR passo;
                    passo.tipo = ArgumentoIR::Tipo::IMEDIATO;
                    passo.simbolo = nullptr;
                    passo.imediato = tamanho;
                    passo.larguraBytes = 8;
                    int slotPos = ctx.variaveisLocais.proximoSlot++;
                    ComandoIR multiplicacao;
                    multiplicacao.tipo = ComandoIR::Tipo::OPERACAO_ARITMETICA;
                    multiplicacao.instrucaoOperacaoAritmetica.slotDestino = slotPos;
                    multiplicacao.instrucaoOperacaoAritmetica.esquerda = direita;
                    multiplicacao.instrucaoOperacaoAritmetica.operador = traduzirOperadorAritmetico(OperadorAritmetico::MULTIPLICACAO);
                    multiplicacao.instrucaoOperacaoAritmetica.direita = passo;
                    saida.empurrar(multiplicacao);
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
            saida.empurrar(operacao);
            ArgumentoIR resultado = argumentoSlotLargura(slotPonteiro, 8);
            resultado.ehPonteiro = esquerda.ehPonteiro;
            resultado.larguraElemento = esquerda.larguraElemento;
            resultado.elementoSinalizado = esquerda.elementoSinalizado;
            resultado.elementoFlutuante = esquerda.elementoFlutuante;
            resultado.idEspaco = esquerda.idEspaco;
            return resultado;
        }
        // operando esquerdo é um espaço(ou ponteiro pra um): "a + b" vira "Nome_somar(a, b)", e assim por diante.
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
    saida.empurrar(comandoIR);

    // o resultado de uma operação aritmética usa a MAIOR largura entre
    // os dois operandos(regra de promoção): car(1)+int(4)
    // vira int(4), int(4)+longo(8) vira longo(8), evitando truncar um
    // calculo por engano quando um dos lados e mais largo que o outro.
        int larguraResultado = (esquerda.larguraBytes > direita.larguraBytes) ? esquerda.larguraBytes : direita.larguraBytes;
    // deslocamento: a largura do resultado e a do operando da esquerda(a quantidade deslocada nao promove nada). Tem que bater com a regra de emitirOperacaoAritmetica.
    if(expressao.operadorAritmetico == OperadorAritmetico::DESL_ESQ || expressao.operadorAritmetico == OperadorAritmetico::DESL_DIR) larguraResultado = esquerda.larguraBytes;
    if(larguraResultado < 4) larguraResultado = 4; // promoção pra int, como em Java: byte/curto/car/bool operados viram int
    return argumentoSlotLargura(slot, larguraResultado, ehFlutuante);
}

// converte "valor" pro tipo numerico do destino(flutuante ou inteiro, na largura dada). Imediato converte em tempo de compilacao;
// registrador emite CONVERSAO_NUMERICA(scvtf, fcvtzs, fcvt) num slot novo. Inteiro pra inteiro nao faz nada aqui(a gravacao ja trunca).
inline ArgumentoIR GeradorIR::converterParaTipo(ArgumentoIR valor, bool destinoFlutuante, int larguraDestino, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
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
    saida.empurrar(comando);
    return argumentoSlotLargura(slot, larguraDestino, destinoFlutuante);
}

// se um dos lados e flutuante, converte os dois pro mesmo tipo: dobro se algum for dobro, senao flu.
inline void GeradorIR::promoverFlutuantes(ArgumentoIR& esq, ArgumentoIR& dir, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(!esq.ehFlutuante && !dir.ehFlutuante) return;
    bool dobro = (esq.ehFlutuante && esq.larguraBytes == 8) || (dir.ehFlutuante && dir.larguraBytes == 8);
    int largura = dobro ? 8 : 4;
    esq = converterParaTipo(esq, true, largura, saida, ctx);
    dir = converterParaTipo(dir, true, largura, saida, ctx);
}

// nome do método que implementa cada operador num espaço/classe: "a + b" chama "Nome_somar(a, b)".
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

// "esquerda OP direita" quando esquerda é um espaço: emite a chamada de "Nome_operador(esquerda, direita)"(o método tem "este" + 1 parâmetro).
// Se o método devolve "Nome*", o resultado carrega o idEspaco, então "x = a + b" copia campo a campo e "Nome x = a + b;" também.
inline ArgumentoIR GeradorIR::resolverOperadorEspaco(OperadorAritmetico op, ArgumentoIR esquerda, ArgumentoIR direita, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    int idEspaco = esquerda.idEspaco;
    std::string nomeEspacoStr = espacos.declaracoes[idEspaco]->nome;
    std::string nomeFuncao;
    if(!buscarMetodo(idEspaco, nomeMetodoOperador(op), nomeFuncao)) {
        falhar("Espaço '", nomeEspacoStr, "' não tem o método '", nomeEspacoStr, "_", nomeMetodoOperador(op), "' (necessário pra esse operador)");
    }
    int totalParametros;
    funcoesUsuario.buscar(nomeFuncao.c_str(), &totalParametros);
    if(totalParametros != 2) {
        falhar("O método '", nomeFuncao, "' precisa ter exatamente 1 parâmetro além de 'este'");
    }
    TipoRetorno tipoRetorno;
    funcoesUsuario.buscarTipoRetorno(nomeFuncao.c_str(), &tipoRetorno);
    if(tipoRetorno.ehNulo) {
        falhar("O método '", nomeFuncao, "' é 'nulo' e não pode ser usado como operador");
    }
    const DeclaracaoFuncao* declaracao = nullptr;
    corposFuncoesUsuario.buscar(nomeFuncao.c_str(), &declaracao);
    if(declaracao && declaracao->parametros[1].nomeEspaco) {
        int idParametro = obterIdEspaco(declaracao->parametros[1].nomeEspaco);
        bool ehDoTipo = direita.tipo == ArgumentoIR::Tipo::REGISTRADOR && ehSubespaco(direita.idEspaco, idParametro);
        if(!ehDoTipo) {
            if(direita.tipo == ArgumentoIR::Tipo::REGISTRADOR && direita.idEspaco >= 0) {
                falhar("O operando direito de '", nomeFuncao, "' é de outro espaço");
            }
            direita = criarTemporarioDeValor(idParametro, direita, saida, ctx); // texto + "literal"
        } else if(declaracao->parametros[1].tipo == TipoVariavel::ESPACO) {
            direita = criarCopiaEspaco(direita, idParametro, saida, ctx);
        }
    }
    // operador sobreposto por alguma subclasse: despacho pela tabela do objeto da esquerda(espaço por valor tem tipo exato, fica direto)
    int posTabela = -1;
    if(!esquerda.espacoPorValor && !espacos.declaracoes[idEspaco]->ehInterface && metodoEhSobreposto(idEspaco, nomeMetodoOperador(op))) {
        posTabela = posicaoNaTabela(idEspaco, nomeMetodoOperador(op));
    }
    ArgumentoIR referenciaSlot;
    if(posTabela >= 0) {
        ComandoIR comandoTabela;
        comandoTabela.tipo = ComandoIR::Tipo::CHAMADA_FUNCAO_USUARIO;
        comandoTabela.chamadaFuncaoUsuario.iniciar();
        preencherChamadaTabela(esquerda, posTabela, comandoTabela.chamadaFuncaoUsuario, saida, ctx);
        comandoTabela.chamadaFuncaoUsuario.argumentos.empurrar(esquerda);
        comandoTabela.chamadaFuncaoUsuario.argumentos.empurrar(direita);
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

// resolve "bytes(tipo)" ou "bytes(variavel)" pro tamanho em bytes,
// conhecido em tempo de compilação. Usa larguraDoTipo() como fonte
// unica de verdade sobre tamanho de tipo(ver comentario da funcao).
// vira sempre um IMEDIATO, igual um literal numerico escrito a mão.
inline ArgumentoIR GeradorIR::resolverBytes(const Expressao& expressao, TabelaVariaveisLocais& variaveisLocais) {
    long tamanho;
    if(expressao.bytesEhTipoLiteral) {
        tamanho = larguraDoTipo(expressao.bytesTipoLiteral);
    } else {
        ArgumentoIR encontrado;
        CampoEstatico global;
        std::string simboloGlobalStr;
        if(variaveisLocais.buscar(expressao.bytesNomeVariavel, &encontrado, nullptr)) {
            // espaço por valor: o tamanho do corpo, não os 8 bytes do slot que guarda o endereço
            if(encontrado.espacoPorValor && encontrado.idEspaco >= 0) tamanho = tamDoEspaco(encontrado.idEspaco);
            else tamanho = encontrado.larguraBytes;
        } else if(buscarGlobalEscalar(expressao.bytesNomeVariavel, global, simboloGlobalStr)) {
            tamanho = larguraDoTipo(global.tipo);
        } else {
            // nome de espaço/classe: "bytes(Texto)"
            int idEspaco = espacos.buscar(expressao.bytesNomeVariavel);
            if(idEspaco < 0) {
                falhar("'", expressao.bytesNomeVariavel, "' não é uma variável nem um espaço (usado em 'bytes(...)')");
            }
            tamanho = tamDoEspaco(idEspaco);
        }
    }
    ArgumentoIR arg;
    arg.tipo = ArgumentoIR::Tipo::IMEDIATO;
    arg.simbolo = nullptr;
    arg.imediato = tamanho;
    return arg;
}

// resolve uma conversão de tipo(conversão): (car)expr ou (int)expr. Resolve a
// subexpressao normalmente e devolve uma copia com "ehCar" ajustado pro
// tipo alvo da conversão; a truncagem de fato pra 1 byte acontece na
// arquitetura na hora de materializar/gravar esse valor(usa w/strb em
// vez de x/str quando ehCar == true), então aqui so remarcamos o tipo.
inline ArgumentoIR GeradorIR::resolverConversao(const Expressao& expressao, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR valor = resolverExpressao(*expressao.esquerda, saida, ctx);
    if(valor.tipo == ArgumentoIR::Tipo::SIMBOLO_TEXTO) {
        falhar("Erro: nao e possivel converter um texto literal para outro tipo");
    }
    if(expressao.tipoConversao == TipoVariavel::BOOL) {
        // (bool)x normaliza pra 0 ou 1(x != 0). Imediato resolve em tempo de compilação; o resto vira "slot = 0; se(x != 0) { slot = 1; }".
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
        comandoSe.instrucaoSe.iniciar();
        comandoSe.instrucaoSe.esquerda = valor;
        comandoSe.instrucaoSe.operador = OperadorComparacaoIR::DIFERENTE;
        comandoSe.instrucaoSe.direita = zero;
        atribuirMarcacao(slot, 1, *comandoSe.instrucaoSe.entao);
        saida.empurrar(comandoSe);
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
        // alargar: relabelar so a largura leria bytes que nunca foram gravados no slot de origem. Copia pra um slot novo(a arquitetura carrega com a largura e o sinal de origem, estendendo certo, e grava na largura nova).
        int slot = ctx.variaveisLocais.proximoSlot++;
        empurrarReatribuicao(saida, slot, valor, larguraNova);
        valor.registrador = slot;
    }
    valor.larguraBytes = larguraNova;
    valor.sinalizado = sinalNovo;
    valor.elementoSinalizado = elementoEhSinalizado(expressao.tipoConversao);
    valor.larguraElemento = larguraElementoApontado(expressao.tipoConversao); // a conversão muda o tipo do ponteiro: "nome[indice]" após a conversão precisa usar o passo do tipo NOVO, nao do tipo antigo(ex: (int*)baseCar precisa indexar de 4 em 4, mesmo que baseCar fosse car*)
    valor.elementoFlutuante = elementoEhFlutuante(expressao.tipoConversao);
    if(expressao.valor && valor.tipo == ArgumentoIR::Tipo::REGISTRADOR) {
        // "(Nome*)expr": o resultado passa a ser um Nome*
        valor.idEspaco = obterIdEspaco(expressao.valor);
        valor.espacoPorValor = false;
    } else if(valor.tipo == ArgumentoIR::Tipo::REGISTRADOR) {
        // qualquer outra conversão deixa de ser um espaço: senão "(longo)p + n" andaria n corpos em vez de n bytes
        valor.idEspaco = -1;
        valor.espacoPorValor = false;
        if(!tipoEhPonteiro(expressao.tipoConversao)) valor.ehPonteiro = false;
    }
    if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) {
        // trunca em tempo de compilação, estendendo o sinal quando o tipo é com sinal(ex: (byte)200 vale -56).
        if(valor.larguraBytes == 1) valor.imediato = sinalNovo ? (long)(signed char)valor.imediato : (valor.imediato & 0xFF);
        else if(valor.larguraBytes == 2) valor.imediato = sinalNovo ? (long)(short)valor.imediato : (valor.imediato & 0xFFFF);
        else if(valor.larguraBytes == 4) valor.imediato = valor.imediato & 0xFFFFFFFFL;
    }
    return valor;
}

// resolve "#chamada_sistema id, ..." usada DENTRO de uma expressão (ex: "retorne #chamada_sistema ...;"), diferente de
// gerarChamadaSistemaCrua (comando de topo). Captura x0 num slot temporário novo e devolve REGISTRADOR (8 bytes).
inline ArgumentoIR GeradorIR::resolverChamadaSistemaComoValor(const Expressao& expressao, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    const ChamadaSistemaCrua& chamada = *expressao.chamadaSistema;
    if(chamada.identificadores.tam == 0) {
        falhar("#chamada_sistema precisa de ao menos o número da chamada de sistema");
    }
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::CHAMADA_SISTEMA_CRUA;
    comandoIR.chamadaSistemaCrua.iniciar();
    for(int i = 0; i < chamada.identificadores.tam; i++) {
        comandoIR.chamadaSistemaCrua.argumentos.empurrar(resolverExpressao(chamada.identificadores[i], saida, ctx));
    }
    int slot = ctx.variaveisLocais.proximoSlot++;
    comandoIR.chamadaSistemaCrua.capturaResultado = true;
    comandoIR.chamadaSistemaCrua.slotDestino = slot;
    saida.empurrar(comandoIR);

    return argumentoSlotLargura(slot, 8); // retorno de chamada de sistema(ex: ponteiro do mmap, ou codigo de retorno) e sempre tratado como valor de 8 bytes
}

// resolve "cond ? a : b": emite um SE cujos dois blocos gravam o valor escolhido no mesmo slot temporario novo. Os dois lados vão pro mesmo tipo(flutuante se algum for, senao a MAIOR largura, no minimo 4 como nas operacoes aritmeticas). A conversao de cada lado é emitida dentro do bloco dele, então só o lado escolhido executa.
inline ArgumentoIR GeradorIR::resolverTernaria(const Expressao& expressao, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    ComandoIR comandoSe;
    comandoSe.tipo = ComandoIR::Tipo::SE;
    comandoSe.instrucaoSe.iniciar();
    resolverCondicao(*expressao.condicaoTernaria, saida, ctx, comandoSe.instrucaoSe.esquerda, comandoSe.instrucaoSe.operador, comandoSe.instrucaoSe.direita);
    comandoSe.instrucaoSe.temSenao = true;
    comandoSe.instrucaoSe.senaoCorpo = new Vetor<ComandoIR>();
    comandoSe.instrucaoSe.senaoCorpo->iniciar();
    Vetor<ComandoIR>& blocoEntao = *comandoSe.instrucaoSe.entao;
    Vetor<ComandoIR>& blocoSenao = *comandoSe.instrucaoSe.senaoCorpo;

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
    // imediato monta direto na largura do resultado; registrador mantém largura e sinal de origem pra ser estendido certo
    if(valorEntao.tipo == ArgumentoIR::Tipo::IMEDIATO) valorEntao.larguraBytes = largura;
    if(valorSenao.tipo == ArgumentoIR::Tipo::IMEDIATO) valorSenao.larguraBytes = largura;

    // condição e os dois lados constantes: o resultado é o lado escolhido, sem SE nem slot(o tipo já foi unificado acima)
    bool verdade;
    if(blocoEntao.tam == 0 && blocoSenao.tam == 0 && valorEntao.tipo == ArgumentoIR::Tipo::IMEDIATO && valorSenao.tipo == ArgumentoIR::Tipo::IMEDIATO && compararImediatos(comandoSe.instrucaoSe.operador, comandoSe.instrucaoSe.esquerda, comandoSe.instrucaoSe.direita, verdade)) {
        ArgumentoIR escolhido = verdade ? valorEntao : valorSenao;
        comandoSe.liberar();
        return escolhido;
    }

    int slot = ctx.variaveisLocais.proximoSlot++;
    empurrarReatribuicao(blocoEntao, slot, valorEntao, largura);
    empurrarReatribuicao(blocoSenao, slot, valorSenao, largura);
    saida.empurrar(comandoSe);

    ArgumentoIR referenciaSlot = argumentoSlotLargura(slot, largura, flutuante);
    // se algum lado é ponteiro/espaço, o resultado herda o passo de indexação e o espaço dele
    const ArgumentoIR& modelo = (valorEntao.ehPonteiro || valorEntao.idEspaco >= 0) ? valorEntao : valorSenao;
    referenciaSlot.ehPonteiro = modelo.ehPonteiro;
    referenciaSlot.larguraElemento = modelo.larguraElemento;
    referenciaSlot.elementoSinalizado = modelo.elementoSinalizado;
    referenciaSlot.elementoFlutuante = modelo.elementoFlutuante;
    referenciaSlot.idEspaco = modelo.idEspaco;
    return referenciaSlot;
}
// copia um valor que mora em slot de variável pra um slot novo, senão "(a = b) + (b = 5)" leria o b já alterado.
// Temporário já é slot exclusivo, não precisa copiar.
inline ArgumentoIR GeradorIR::congelarValor(ArgumentoIR valor, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(valor.tipo != ArgumentoIR::Tipo::REGISTRADOR || valor.ehTemporario) return valor;
    int slot = ctx.variaveisLocais.proximoSlot++;
    empurrarReatribuicao(saida, slot, valor, valor.larguraBytes);
    valor.registrador = slot;
    return valor;
}

// resolve "destino = expr" usada como valor: avalia expr UMA vez, grava no destino e devolve o valor gravado.
inline ArgumentoIR GeradorIR::resolverAtribuicao(const Expressao& expressao, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    const Expressao& destino = *expressao.esquerda;
    if(destino.tipo == Expressao::Tipo::INDEXACAO) {
        // mesma ordem do comando: ponteiro, índice, valor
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
        return gravarEmVariavel(destino.valor, valor, saida, ctx);
    }
    if(destino.esquerda->tipo != Expressao::Tipo::IDENTIFICADOR) {
        ArgumentoIR baseComposta = resolverExpressao(*destino.esquerda, saida, ctx);
        ArgumentoIR valorComposto = congelarValor(resolverExpressao(*expressao.direita, saida, ctx), saida, ctx);
        return gravarEmCampoBase(baseComposta, destino.valor, valorComposto, saida, ctx);
    }
    // ACESSO_CAMPO("nome.campo" ou "Classe.estatico")
    ArgumentoIR valor = congelarValor(resolverExpressao(*expressao.direita, saida, ctx), saida, ctx);
    return gravarEmCampo(destino.esquerda->valor, destino.valor, valor, saida, ctx);
}

// resolve "#ler_reg<NOME>"(devolve um slot de 8 bytes com o valor) e "#escrever_reg<NOME, valor>"(grava o valor de 64 bits no registrador e devolve 0).
inline ArgumentoIR GeradorIR::resolverRegistradorSistema(const Expressao& expressao, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    RegistradorSistemaId registrador;
    if(!obterRegistradorSistemaId(expressao.valor, &registrador)) {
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
        saida.empurrar(comandoIR);
        return imediatoInt(0);
    }
    int slot = ctx.variaveisLocais.proximoSlot++;
    comandoIR.instrucaoRegistradorSistema.escrever = false;
    comandoIR.instrucaoRegistradorSistema.slotDestino = slot;
    saida.empurrar(comandoIR);
    return argumentoSlotLargura(slot, 8);
}