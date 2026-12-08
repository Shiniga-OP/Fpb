// compilador/ir/gerador_globais.h
#pragma once
#include "geradorir.h"

inline std::string simboloGlobal(const char* nome) {
    return std::string("_global_") + nome;
}

inline CampoEstatico campoDoPonteiroGlobal() {
    CampoEstatico c;
    c.tipo = TipoVariavel::NULO_PONTEIRO;
    // c.nome fica vazio
    c.valorInicial = 0;
    c.ehFinal = false;
    return c;
}

// "@nome" sem '.' nem '(': endereço de uma função, aceito como valor de um array global de 8 bytes(vira ".quad nome")
inline bool ehEnderecoDeFuncao(const Expressao& e) {
    return e.tipo == Expressao::Tipo::ENDERECO && !e.enderecoDeValor && e.esquerda && e.esquerda->tipo == Expressao::Tipo::IDENTIFICADOR;
}

// global escalar(int, car, flu, car*...): nem espaço nem final. Mora no .data e é lida/gravada direto na memória a cada uso, sem cache em slot.
inline bool ehGlobalEscalar(const DeclaracaoVariavel& g) {
    return !g.ehArray && g.tipo != TipoVariavel::ESPACO && !g.ehFinal;
}

inline void GeradorIR::registrarGlobaisDeclaradas(const Programa& programa) {
    for(size_t i = 0; i < programa.variaveisGlobais.size(); i++) {
        const DeclaracaoVariavel& decl = programa.variaveisGlobais[i];
        const std::string& nomeStr = decl.nome;
        if(decl.alinhamento > 0 && !decl.ehArray) throw std::runtime_error("Variável global '" + nomeStr + "': '@alinhado' só vale para array");
        if(decl.ehArray) {
            if(decl.tamArray <= 0) throw std::runtime_error("Variável global '" + nomeStr + "': array precisa ter tamanho maior que zero");
            for(size_t j = 0; j < decl.listaInicial.size(); j++) {
                const Expressao& item = decl.listaInicial[j];
                if(!decl.nomeEspaco.empty()) {
                    if(item.tipo != Expressao::Tipo::LISTA) throw std::runtime_error("Variável global '" + nomeStr + "': cada item do array de espaço precisa ser uma lista '{ ... }'");
                    continue;
                }
                if(ehEnderecoDeFuncao(item)) {
                    if(larguraElementoApontado(decl.tipo) != 8) throw std::runtime_error("Variável global '" + nomeStr + "': '@funcao' só cabe num array de 8 bytes(longo[])");
                    const DeclaracaoFuncao* declarada = nullptr;
                    if(!corposFuncoesUsuario.buscar(item.esquerda->valor, &declarada)) throw std::runtime_error("Variável global '" + nomeStr + "': a função '" + item.esquerda->valor + "' não foi declarada");
                    continue;
                }
                if(decl.tipo == TipoVariavel::CAR_PONTEIRO2 && item.tipo == Expressao::Tipo::TEXTO_LITERAL) continue; // array de textos: o endereço é gravado em _iniciar_globais
                if(item.tipo != Expressao::Tipo::NUMERO_LITERAL && item.tipo != Expressao::Tipo::DECIMAL_LITERAL) {
                    throw std::runtime_error("Variável global '" + nomeStr + "': os valores da lista de um array global precisam ser números constantes ou '@funcao'");
                }
            }
        }
        if(decl.tipo == TipoVariavel::ESPACO_PONTEIRO && !decl.ehArray) {
            bool zero = !decl.temLista && !decl.ehChamadaSistema && decl.valorInicial.tipo == Expressao::Tipo::NUMERO_LITERAL && atol(decl.valorInicial.valor.c_str()) == 0;
            bool novo = !decl.temLista && !decl.ehChamadaSistema && decl.valorInicial.tipo == Expressao::Tipo::NOVO;
            if(!zero && !novo) throw std::runtime_error("Variável global '" + nomeStr + "': 'estatico Nome* x' só começa nulo ('estatico Nome* x;' ou '= nulo;') ou com 'novo Nome(...)'");
        }
        if(ehGlobalEscalar(decl)) {
            bool numero = !decl.ehChamadaSistema && (decl.valorInicial.tipo == Expressao::Tipo::NUMERO_LITERAL || decl.valorInicial.tipo == Expressao::Tipo::DECIMAL_LITERAL);
            bool texto = !decl.ehChamadaSistema && decl.valorInicial.tipo == Expressao::Tipo::TEXTO_LITERAL;
            bool novo = !decl.ehChamadaSistema && decl.valorInicial.tipo == Expressao::Tipo::NOVO;
            if(texto && !tipoEhPonteiro(decl.tipo)) throw std::runtime_error("Variável global '" + nomeStr + "': texto só pode inicializar um ponteiro(car*)");
            if(novo && decl.tipo != TipoVariavel::ESPACO_PONTEIRO) throw std::runtime_error("Variável global '" + nomeStr + "': 'novo' só pode inicializar um ponteiro de espaço(Nome*)");
            if(!numero && !texto && !novo) throw std::runtime_error("Variável global '" + nomeStr + "': o valor inicial precisa ser um número, um texto constante ou 'novo Nome(...)'");
        }
        for(size_t k = 0; k < globaisDeclarados.size(); k++) {
            if(nomeStr == globaisDeclarados[k]->nome) throw std::runtime_error("Variável global '" + nomeStr + "' definida mais de uma vez");
        }
        globaisDeclarados.push_back(&decl);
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
    for(size_t i = 0; i < globais.size(); i++) {
        if(simbolo == globais[i].simbolo) return;
    }
    TipoVariavel tipoElemento = infoTipo(g.tipo).elemento;
    VariavelGlobalIR global;
    global.simbolo = simbolo;
    global.largura = larguraElementoApontado(g.tipo);
    global.valorInicial = 0;
    global.ehArray = true;
    global.quantidade = g.tamArray;
    global.alinhamento = g.alinhamento;
    int totalValores = g.tipo == TipoVariavel::CAR_PONTEIRO2 ? 0 : (int)g.listaInicial.size(); // array de textos começa zerado(.bss): os endereços entram em _iniciar_globais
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

// global escalar "nome" vista como campo estatico: leitura e escrita reaproveitam resolverAcessoEstatico/enderecoDeGlobal. "simbolo" recebe o nome no .data.
inline bool GeradorIR::buscarGlobalEscalar(const char* nome, CampoEstatico& campo, std::string& simbolo) {
    for(size_t i = 0; i < globaisDeclarados.size(); i++) {
        const DeclaracaoVariavel& g = *globaisDeclarados[i];
        if(!ehGlobalEscalar(g) || g.nome != nome) continue;
        campo.tipo = g.tipo;
        campo.nome = g.nome;
        campo.valorInicial = valorInicialGlobal(g);
        campo.ehFinal = false;
        simbolo = simboloGlobal(g.nome.c_str());
        return true;
    }
    return false;
}

// no começo de cada função: liga cada global de espaço(ou final) a um slot local com o mesmo nome. Escalar fica de fora: é buscada por buscarGlobalEscalar a cada uso.
inline void GeradorIR::vincularGlobais(ContextoFuncao& ctx, std::vector<ComandoIR>& saida) {
    for(size_t i = 0; i < globaisDeclarados.size(); i++) {
        const DeclaracaoVariavel& g = *globaisDeclarados[i];
        if(ehGlobalEscalar(g)) continue;
        ArgumentoIR jaExiste;
        if(ctx.variaveisLocais.buscar(g.nome, &jaExiste)) continue; // parâmetro sombreia a global
        if(g.ehArray) {
            // array global: o corpo mora no .data/.bss. O endereço dele(que enderecoDeGlobal já deixa num slot) vira o slot do nome, igual a um array local
            std::string simbolo = simboloGlobal(g.nome.c_str());
            if(!g.nomeEspaco.empty()) registrarArrayEspacoGlobal(g, simbolo, ctx);
            else registrarArrayGlobal(g, simbolo);
            CampoEstatico campoArray = campoDoPonteiroGlobal();
            campoArray.tipo = g.tipo;
            ArgumentoIR endereco = enderecoDeGlobal(simbolo, campoArray, saida, ctx);
            ArgumentoIR argArray = argumentoSlot(endereco.registrador, g.tipo);
            if(!g.nomeEspaco.empty()) argArray.idEspaco = obterIdEspaco(g.nomeEspaco.c_str());
            ctx.variaveisLocais.definirComSlot(g.nome, argArray, endereco.registrador);
            continue;
        }
        int slot = ctx.variaveisLocais.proximoSlot++;
        if(g.ehFinal) {
            ArgumentoIR valor = resolverExpressao(g.valorInicial, saida, ctx);
            valor = converterParaTipo(valor, tipoEhFlutuante(g.tipo), larguraDoTipo(g.tipo), saida, ctx);
            if(valor.tipo != ArgumentoIR::Tipo::IMEDIATO) {
                throw std::runtime_error("'final' exige um valor constante em tempo de compilação (global '" + g.nome + "')");
            }
            ctx.variaveisLocais.definirComSlot(g.nome, constanteDoTipo(valor.imediato, g.tipo), slot);
            continue;
        }
        int id = obterIdEspaco(g.nomeEspaco.c_str());
        CampoEstatico campo = campoDoPonteiroGlobal();
        ArgumentoIR endereco = enderecoDeGlobal(simboloGlobal(g.nome.c_str()), campo, saida, ctx);
        ComandoIR leitura;
        leitura.tipo = ComandoIR::Tipo::LEITURA_INDEXADA;
        leitura.instrucaoLeituraIndexada.slotDestino = slot;
        leitura.instrucaoLeituraIndexada.ponteiro = endereco;
        leitura.instrucaoLeituraIndexada.indice = imediatoInt(0);
        saida.push_back(std::move(leitura));
        ctx.variaveisLocais.definirComSlot(g.nome, argumentoEspaco(slot, id), slot);
    }
}

// função sintética: aloca e constrói cada objeto global e guarda o ponteiro na variável global, grava o endereço dos textos nas globais car* e
// constrói os "estatico Nome* x = novo Nome(...)". Final e escalar numérica não passam por aqui.
inline FuncaoIR GeradorIR::gerarIniciarGlobais(std::vector<DadoEstaticoIR>& dados) {
    DeclaracaoFuncao decl;
    decl.nome = "_iniciar_globais";
    FuncaoIR f;
    bytesArraysAtual = 0;
    f.nome = decl.nome;
    ContextoFuncao ctx(decl, dados);
    contextoAtual = &ctx;
    ctx.variaveisLocais.iniciar(0);
    for(size_t i = 0; i < globaisDeclarados.size(); i++) {
        const DeclaracaoVariavel& g = *globaisDeclarados[i];
        if(ehGlobalEscalar(g) && g.valorInicial.tipo == Expressao::Tipo::TEXTO_LITERAL) {
            // "estatico car* x = "texto";": o endereço do texto não é constante no .data(PIE), então é gravado aqui
            CampoEstatico global;
            std::string simbolo;
            buscarGlobalEscalar(g.nome.c_str(), global, simbolo);
            ArgumentoIR endereco = enderecoDeGlobal(simbolo, global, f.instrucoes, ctx);
            ArgumentoIR texto = resolverExpressao(g.valorInicial, f.instrucoes, ctx);
            emitirEscritaCampo(endereco, 0, g.tipo, texto, f.instrucoes);
            continue;
        }
        if(ehGlobalEscalar(g) && g.valorInicial.tipo == Expressao::Tipo::NOVO) {
            // "estatico Nome* x = novo Nome(args);": aloca e constrói aqui e grava o ponteiro na global(o .data começa com 0)
            int marcaTemp = (int)ctx.tempSlot.size();
            ArgumentoIR objeto = resolverExpressao(g.valorInicial, f.instrucoes, ctx);
            gravarEmGlobalEscalar(g.nome.c_str(), objeto, f.instrucoes, ctx);
            emitirLiberacaoTemporarios(marcaTemp, true, f.instrucoes, ctx);
            continue;
        }
        if(g.ehArray && g.tipo == TipoVariavel::CAR_PONTEIRO2) {
            // "estatico car*[] nomes = { "a", "b" };": o endereço de cada texto não é constante no .data(PIE), então é gravado aqui. Item que não é texto fica zero
            std::string simbolo = simboloGlobal(g.nome.c_str());
            registrarArrayGlobal(g, simbolo);
            CampoEstatico campoArray = campoDoPonteiroGlobal();
            campoArray.tipo = g.tipo;
            ArgumentoIR enderecoArray = enderecoDeGlobal(simbolo, campoArray, f.instrucoes, ctx);
            for(size_t k = 0; k < g.listaInicial.size(); k++) {
                if(g.listaInicial[k].tipo != Expressao::Tipo::TEXTO_LITERAL) continue;
                ArgumentoIR texto = resolverExpressao(g.listaInicial[k], f.instrucoes, ctx);
                emitirEscritaCampo(enderecoArray, (int)k * 8, TipoVariavel::CAR_PONTEIRO, texto, f.instrucoes);
            }
            continue;
        }
        if(g.ehArray && !g.nomeEspaco.empty()) {
            // "estatico Nome[] x = { {...}, ... };": os campos numéricos já estão no .data, aqui entram os endereços de texto e de função
            std::string simbolo = simboloGlobal(g.nome.c_str());
            registrarArrayEspacoGlobal(g, simbolo, ctx);
            iniciarArrayEspacoGlobal(g, simbolo, f.instrucoes, ctx);
            continue;
        }
        if(g.tipo != TipoVariavel::ESPACO) continue;
        if(g.temLista) throw std::runtime_error("Variável global '" + g.nome + "': lista de inicialização ainda não é suportada, use 'estatico Nome x = expr;'");
        int marcaTemp = (int)ctx.tempSlot.size();
        int id = obterIdEspaco(g.nomeEspaco.c_str());
        ArgumentoIR ref;
        bool novoDireto = g.listaInicial.size() == 1 && g.listaInicial[0].tipo == Expressao::Tipo::NOVO && obterIdEspaco(g.listaInicial[0].nomeFuncao.c_str()) == id;
        if(novoDireto) {
            // "estatico Nome x = novo Nome(args);": o próprio "novo" aloca e constrói, sem cópia nem casca vazada
            ref = resolverExpressao(g.listaInicial[0], f.instrucoes, ctx);
        } else {
            int slot = ctx.variaveisLocais.proximoSlot++;
            ref = argumentoEspaco(slot, id);
            emitirAlocar(slot, id, f.instrucoes, ctx);
            if(g.listaInicial.size() == 1) {
                ArgumentoIR valor = resolverExpressao(g.listaInicial[0], f.instrucoes, ctx);
                if(valor.tipo == ArgumentoIR::Tipo::REGISTRADOR && valor.idEspaco == id) {
                    if(valor.ehTemporario) moverEspaco(valor, ref, id, f.instrucoes, ctx);
                    else copiarObjeto(valor, ref, id, f.instrucoes, ctx);
                } else {
                    emitirCriar(ref, valor, id, f.instrucoes);
                }
            } else {
                zerarEspaco(ref, id, f.instrucoes);
            }
        }
        CampoEstatico campo = campoDoPonteiroGlobal();
        ArgumentoIR endereco = enderecoDeGlobal(simboloGlobal(g.nome.c_str()), campo, f.instrucoes, ctx);
        emitirEscritaCampo(endereco, 0, TipoVariavel::NULO_PONTEIRO, copiarArgumento(ref), f.instrucoes);
        emitirLiberacaoTemporarios(marcaTemp, true, f.instrucoes, ctx);
    }
    f.totalSlots = ctx.variaveisLocais.proximoSlot;
    f.bytesArrays = bytesArraysAtual;
    contextoAtual = nullptr;
    alocarRegistradores(f);
    return f;
}

// id do espaço apontado pela global "Nome* nome"(ou -1 se "nome" não é global desse tipo).
inline int GeradorIR::idEspacoDaGlobal(const char* nome) {
    for(size_t i = 0; i < globaisDeclarados.size(); i++) {
        const DeclaracaoVariavel& g = *globaisDeclarados[i];
        if(g.tipo != TipoVariavel::ESPACO_PONTEIRO || g.nomeEspaco.empty() || g.nome != nome) continue;
        return obterIdEspaco(g.nomeEspaco.c_str());
    }
    return -1;
}

// "nome" é uma global "Nome* nome": lê o ponteiro da memória e devolve em "base" já com o idEspaco, pra "nome.campo", "nome.metodo()" e "nome[i]".
inline bool GeradorIR::baseGlobalDeEspaco(const char* nome, ArgumentoIR& base, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    CampoEstatico global;
    std::string simbolo;
    if(!buscarGlobalEscalar(nome, global, simbolo)) return false;
    int id = idEspacoDaGlobal(nome);
    if(id < 0) return false;
    base = resolverAcessoEstatico(simbolo, global, saida, ctx);
    base.idEspaco = id;
    return true;
}