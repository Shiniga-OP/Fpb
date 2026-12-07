// util/ir/gerador_funcoes.h
#pragma once
#include "geradorir.h"

inline void coletarFuncaoReferenciada(const ArgumentoIR& arg, VetorStr& saida) {
    if(arg.tipo == ArgumentoIR::Tipo::SIMBOLO_TEXTO && arg.ehFuncao) saida.empurrar(arg.simbolo);
}

// varre um bloco de ComandoIR ja gerado(incluindo recursivamente dentro
// de "se"/"enquanto") coletando o nome de toda funcao de usuario chamada
// via CHAMADA_FUNCAO_USUARIO. Usado pela eliminação sob demanda em gerarFuncaoAlcancavel.
inline void coletarChamadasUsuario(const Vetor<ComandoIR>& bloco, VetorStr& saida) {
    for(int i = 0; i < bloco.tam; i++) {
        const ComandoIR& c = bloco[i];
        if(c.tipo == ComandoIR::Tipo::CHAMADA_FUNCAO_USUARIO) {
            if(!c.chamadaFuncaoUsuario.indireta) saida.empurrar(c.chamadaFuncaoUsuario.nome);
            for(int j = 0; j < c.chamadaFuncaoUsuario.argumentos.tam; j++) coletarFuncaoReferenciada(c.chamadaFuncaoUsuario.argumentos[j], saida);
        } else if(c.tipo == ComandoIR::Tipo::REATRIBUICAO) {
            coletarFuncaoReferenciada(c.instrucaoReatribuicao.valor, saida);
        } else if(c.tipo == ComandoIR::Tipo::ESCRITA_INDEXADA) {
            coletarFuncaoReferenciada(c.instrucaoEscritaIndexada.valor, saida);
        }
        paraCadaFilho(c, coletarChamadasUsuario, saida);
    }
}

inline ProgramaIR GeradorIR::gerar(const Programa& programa) {
    // 1. registra a assinatura + corpo de cada função do programa principal.
    registrarFuncoes(programa);
    registrarEspacos(programa);
    registrarLigacoes(programa);
    registrarGlobaisDeclaradas(programa);
    // 2. o carregador resolve cada "#incluir"(dedupe por caminho absoluto) e
    //    devolve a AST de cada biblioteca; aqui registramos assinatura + corpo de cada função delas.
    for(int i = 0; i < programa.inclusoes.tam; i++) {
        carregador.carregar(programa.inclusoes[i].caminho, diretorioBase, &programa.inclusoes[i]);
    }
    for(int i = 0; i < carregador.programas.tam; i++) {
        registrarFuncoes(*carregador.programas[i], carregador.origem(i));
        registrarEspacos(*carregador.programas[i], carregador.origem(i));
        registrarLigacoes(*carregador.programas[i]);
        registrarGlobaisDeclaradas(*carregador.programas[i]);
    }
    validarHeranca();
    // 3. gera FuncaoIR só pras funções alcançáveis a partir das raízes
    //    ("inicio" ou "@exportar", no principal ou nos incluídos).
    ProgramaIR ir;
    ir.iniciar();
    VetorStr jaGeradas;
    jaGeradas.iniciar();
    if(globaisDeclarados.tam > 0) {
        jaGeradas.empurrar("_iniciar_globais");
    }
    for(int i = 0; i < programa.funcoes.tam; i++) {
        const DeclaracaoFuncao& f = programa.funcoes[i];
        if(f.ehExportada || f.ehExcecao || strcmp(f.nome, "inicio") == 0) gerarFuncaoAlcancavel(f.nome, ir, jaGeradas);
    }
    for(int i = 0; i < carregador.programas.tam; i++) {
        for(int j = 0; j < carregador.programas[i]->funcoes.tam; j++) {
            const DeclaracaoFuncao& f = carregador.programas[i]->funcoes[j];
            if(f.ehExportada || f.ehExcecao || strcmp(f.nome, "inicio") == 0) gerarFuncaoAlcancavel(f.nome, ir, jaGeradas);
        }
    }
    if(globaisDeclarados.tam > 0) {
        try {
            FuncaoIR ini = gerarIniciarGlobais(ir.dados);
            VetorStr chamadasIni;
            chamadasIni.iniciar();
            coletarChamadasUsuario(ini.instrucoes, chamadasIni);
            ir.funcoes.empurrar(ini);
            
            for(int i = 0; i < chamadasIni.tam; i++) {
                int tamChamada;
                const char* nomeChamada = chamadasIni.obter(i, &tamChamada);
                std::string nomeChamadaStr(nomeChamada, tamChamada);
                gerarFuncaoAlcancavel(nomeChamadaStr.c_str(), ir, jaGeradas);
            }
            chamadasIni.liberar();
        } catch(const ErroCompilacao& e) {
            registrarDiagnostico(e);
        } catch(const std::runtime_error& e) {
            // a inicialização das globais não tem Comando nem função com posição: o erro sai sem posição(no -diag, na linha 0)
            registrarErroSemantico(e, -1, 0, 0, 0);
        }
    }
    // 3b. fecho das tabelas de métodos: o símbolo da tabela não é "ehFuncao", então coletarChamadasUsuario não enxerga os métodos que ela guarda.
    //     Pra cada tabela registrada, gera cada método(com o que ele chama). Gerar um método pode registrar tabelas novas(ele cria outro objeto)
    //     e gerar tabela nova traz métodos novos: repete até não surgir mais nada(ponto fixo).
    {
        int jaGeradasAntes = -1;
        int globaisAntes = -1;
        while(jaGeradasAntes != jaGeradas.tam || globaisAntes != globais.tam) {
            jaGeradasAntes = jaGeradas.tam;
            globaisAntes = globais.tam;
            // por índice e com cópia do nome: gerarFuncaoAlcancavel pode empurrar em "globais" e realocar o vetor
            for(int i = 0; i < globais.tam; i++) {
                if(!globais[i].ehTabela) continue;
                for(int k = 0; k < globais[i].totalValores; k++) {
                    if(!globais[i].simbolosValores[k]) continue;
                    std::string nomeMetodo = globais[i].simbolosValores[k];
                    gerarFuncaoAlcancavel(nomeMetodo.c_str(), ir, jaGeradas);
                }
            }
        }
    }
    // 4. valida as funções do arquivo principal que não foram alcançadas: gera e descarta,
    //    só pra acusar erro (tipo não declarado, função inexistente...). Roda depois da
    //    geração real pra não mexer nos dados estáticos do resultado.
    // a validação também registra globais(inclusive tabelas de métodos que apontariam pra funções não geradas: símbolo indefinido no link).
    // O que ela registrar é descartado no fim, pois a geração real já terminou.
    int globaisAntesValidacao = globais.tam;
    for(int i = 0; i < programa.funcoes.tam; i++) {
        const DeclaracaoFuncao& f = programa.funcoes[i];
        if(f.ehExterna) continue;
        if(jaGeradas.buscar(f.nome) >= 0) continue;
        Vetor<DadoEstaticoIR> descarte;
        descarte.iniciar();
        try {
            FuncaoIR teste = gerarFuncao(f, descarte);
            teste.liberar();
        } catch(const ErroCompilacao& e) {
            registrarDiagnostico(e);
        } catch(const std::runtime_error& e) {
            registrarErroSemantico(e, f.arquivo, f.linha, f.coluna, f.tam);
        }
        for(int k = 0; k < descarte.tam; k++) descarte[k].liberar();
        descarte.liberar();
    }
    for(int i = globaisAntesValidacao; i < globais.tam; i++) globais[i].liberar();
    globais.tam = globaisAntesValidacao;
    jaGeradas.liberar();
    for(int i = 0; i < globais.tam; i++) ir.globais.empurrar(globais[i]);
    globais.liberar(); // só o array: os símbolos agora são do ProgramaIR
    // 5. sem "inicio" (no principal ou nos incluídos) o resultado é uma biblioteca.
    ir.ehBibli = true;
    for(int i = 0; i < programa.funcoes.tam; i++) {
        if(strcmp(programa.funcoes[i].nome, "inicio") == 0) ir.ehBibli = false;
    }
    for(int i = 0; i < carregador.programas.tam; i++) {
        for(int j = 0; j < carregador.programas[i]->funcoes.tam; j++) {
            if(strcmp(carregador.programas[i]->funcoes[j].nome, "inicio") == 0) ir.ehBibli = false;
        }
    }
    // 6. biblioteca não tem "inicio" pra chamar o _iniciar_globais: ele vai pra .init_array e o carregador dinâmico chama ao carregar a .so.
    if(ir.ehBibli) {
        for(int i = 0; i < ir.funcoes.tam; i++) {
            if(strcmp(ir.funcoes[i].nome, "_iniciar_globais") == 0) ir.funcoes[i].ehIniciador = true;
        }
    }
    // com diagnóstico, a raiz pode ter sumido só porque falhou: aí o erro dela já basta
    if(ir.funcoes.tam == 0 && diagnosticos().empty()) {
        throw std::runtime_error("Nenhuma função raiz: o programa precisa de 'inicio' ou de uma função '@exportar'");
    }
    return ir;
}

// registra assinatura(nome/parâmetros/retorno) e corpo(AST) de cada
// funcao de "programa" nas tabelas globais, checando nome duplicado
// contra qualquer função já registrada(programa principal ou biblioteca
// anterior). "origem" e usada so na mensagem de erro.
inline void GeradorIR::registrarFuncoes(const Programa& programa, const std::string& origem) {
    for(int i = 0; i < programa.funcoes.tam; i++) {
        const DeclaracaoFuncao& funcao = programa.funcoes[i];
        int totalParametrosIgnorado;
        if(funcoesUsuario.buscar(funcao.nome, &totalParametrosIgnorado)) {
            std::string nomeStr = funcao.nome;
            throw std::runtime_error("Função '" + nomeStr + "' definida mais de uma vez (conflito ao incluir '" + origem + "')");
        }
        funcoesUsuario.definir(funcao.nome, funcao.parametros.tam, funcao.tipoRetorno, funcao.ehVariadica);
        corposFuncoesUsuario.definir(funcao.nome, &funcao);
    }
}

// gera(se ainda não foi gerada) a FuncaoIR de "nome" e, recursivamente,
// de toda função de usuario chamada(direta ou indiretamente) a partir
// dela. "jaGeradas" evita reprocessar a mesma função mais de uma vez
// (tanto por seguranca contra recursão infinita quanto por eficiência).
// Ponto de recuperação por função: o erro da função vira diagnóstico na posição dela e as outras seguem.
inline void GeradorIR::gerarFuncaoAlcancavel(const char* nome, ProgramaIR& ir, VetorStr& jaGeradas) {
    if(jaGeradas.buscar(nome) >= 0) return; // ja gerada
    jaGeradas.empurrar(nome);

    const DeclaracaoFuncao* corpo;
    if(!corposFuncoesUsuario.buscar(nome, &corpo)) {
        std::string nomeStr = nome;
        throw std::runtime_error("Função '" + nomeStr + "' não foi declarada (faltou #incluir a biblioteca correta?)");
    }
    if(corpo->ehExterna) return;
    FuncaoIR funcaoIR;
    try {
        funcaoIR = gerarFuncao(*corpo, ir.dados);
    } catch(const ErroCompilacao& e) {
        registrarDiagnostico(e);
        return;
    } catch(const std::runtime_error& e) {
        registrarErroSemantico(e, corpo->arquivo, corpo->linha, corpo->coluna, corpo->tam);
        return;
    }
    VetorStr chamadasEncontradas;
    chamadasEncontradas.iniciar();
    coletarChamadasUsuario(funcaoIR.instrucoes, chamadasEncontradas);
    ir.funcoes.empurrar(funcaoIR);
    for(int i = 0; i < chamadasEncontradas.tam; i++) {
        int tamChamada;
        const char* nomeChamada = chamadasEncontradas.obter(i, &tamChamada);
        std::string nomeChamadaStr(nomeChamada, tamChamada);
        gerarFuncaoAlcancavel(nomeChamadaStr.c_str(), ir, jaGeradas);
    }
    chamadasEncontradas.liberar();
}

inline FuncaoIR GeradorIR::gerarFuncao(const DeclaracaoFuncao& funcao, Vetor<DadoEstaticoIR>& dados) {
    size_t errosAntes = diagnosticos().size();
    if(funcao.ehNua && funcao.ehExcecao) falhar("Função '", funcao.nome, "' não pode ser '@nua' e '@excecao' ao mesmo tempo");
    if((funcao.ehNua || funcao.ehExcecao) && (funcao.parametros.tam > 0 || !funcao.tipoRetorno.ehNulo)) falhar("Função '", funcao.nome, "' com '@nua' ou '@excecao' não pode ter parâmetros nem retorno");
    if(strcmp(funcao.nome, "inicio") == 0) {
        int total = funcao.parametros.tam;
        if(total != 0 && total != 2 && total != 3) falhar("Função 'inicio' deve ter 0 parâmetros, 2 ('int argc, car** argv') ou 3 ('int argc, car** argv, car** env')");
        if(funcao.ehVariadica) falhar("Função 'inicio' não pode ser variádica");
    }
    if(funcao.ehFinal) conferirFuncaoFinal(funcao);
    FuncaoIR funcaoIR;
    funcaoIR.iniciar();
    bytesArraysAtual = 0;
    usaTentarAtual = false;
    usaExcecaoAtual = false;
    funcaoIR.nome = strdup(funcao.nome);
    funcaoIR.ehExportada = funcao.ehExportada;
    funcaoIR.totalParametros = funcao.parametros.tam;
    funcaoIR.ehInicio = (strcmp(funcao.nome, "inicio") == 0);
    funcaoIR.ehNua = funcao.ehNua;
    funcaoIR.ehExcecao = funcao.ehExcecao;
    funcaoIR.temRetornoTipado = !funcao.tipoRetorno.ehNulo;

    // tabela de variaveis locais: vale so durante a geracao desta funcao.
    // parametros ja chegam prontos em x0..x5(convencao AAPCS64), entao
    // são pre-registrados aqui como REGISTRADOR, sem copia nenhuma. Novas
    // variáveis declaradas no corpo continuam alocando slots a partir daqui.
    ContextoFuncao ctx(funcao, dados);
    ContextoFuncao* contextoAnterior = contextoAtual;
    contextoAtual = &ctx;
    iniciarInternosZerados = false;
    ctx.variaveisLocais.iniciar(funcao.parametros.tam);
    for(int i = 0; i < funcao.parametros.tam; i++) {
        ArgumentoIR arg = argumentoSlot(i, funcao.parametros[i].tipo);
        if(funcao.parametros[i].nomeEspaco) arg.idEspaco = obterIdEspaco(funcao.parametros[i].nomeEspaco);
        if(funcao.parametros[i].tipo == TipoVariavel::ESPACO) arg.espacoPorValor = true; // "Nome x" por valor: o chamador passa o endereço de uma cópia, então "x = y" aqui copia campo a campo
        ctx.variaveisLocais.definirComSlot(funcao.parametros[i].nome, arg, i);
        if(funcao.parametros[i].tipo == TipoVariavel::ESPACO) registrarLiberacaoAutomatica(i, arg.idEspaco, ctx);
        funcaoIR.parametrosLargura.empurrar(arg.larguraBytes);
        funcaoIR.parametrosFlutuante.empurrar(arg.ehFlutuante);
    }
    // "inicio" @nua não chama _iniciar_globais: ele usa a pilha, que o corpo ainda nem configurou
    if(funcaoIR.ehInicio && !funcaoIR.ehNua && globaisDeclarados.tam > 0) {
        emitirChamada("_iniciar_globais", {}, funcaoIR.instrucoes);
    }
    vincularGlobais(ctx, funcaoIR.instrucoes);
    emitirConstrutorBase(funcao, funcaoIR.instrucoes);
    funcaoIR.retornoFlutuante = !funcao.tipoRetorno.ehNulo && tipoEhFlutuante(funcao.tipoRetorno.tipo);
    funcaoIR.retornoLargura = funcao.tipoRetorno.ehNulo ? 8 : larguraDoTipo(funcao.tipoRetorno.tipo);
    gerarBlocoComandos(funcao.corpo, funcaoIR.instrucoes, ctx);
    const Comando* ultimo = funcao.corpo.tam > 0 ? &funcao.corpo[funcao.corpo.tam - 1] : nullptr;
    bool terminaComRetorne = ultimo && (ultimo->tipo == Comando::Tipo::RETORNE || ultimo->tipo == Comando::Tipo::LANCAR);
    // o ultimo ComandoIR emitido por uma chamada de sistema e a propria chamada(os auxiliares vem antes)
    bool terminaComSair = ultimo && ultimo->tipo == Comando::Tipo::CHAMADA_SISTEMA_CRUA && funcaoIR.instrucoes.tam > 0 && comandoCrahamadaTerminaProcesso(funcaoIR.instrucoes[funcaoIR.instrucoes.tam - 1]);
    if(!terminaComRetorne && !terminaComSair) emitirLiberacoesDeEscopo(0, false, funcaoIR.instrucoes, ctx);
    // pode emitir "ret". Se o programador não terminou com SAIR
    // explícito, força um sair(0) implícito pra não cair em lixo.
    if(funcaoIR.ehInicio && !funcaoIR.ehNua && !terminaComSair) {
        funcaoIR.instrucoes.empurrar(gerarSairImplicito());
    }
    // funcao tipada(int/car/car*) precisa terminar com "retorne": sem
    // isso o corpo cairia direto no epilogo com um valor indefinido em
    // x0. "retorne" no meio do corpo(dentro de "se"/"enquanto") e
    // permitido e não passa por essa checagem, mas o ÚLTIMO comando do
    // corpo precisa ser "retorne" explicito.
    if(funcaoIR.temRetornoTipado && !terminaComRetorne) {
        std::string nomeStr = funcao.nome;
        throw std::runtime_error("Função '" + nomeStr + "' precisa terminar com 'retorne <valor>;'");
    }
    funcaoIR.usaTentar = usaTentarAtual;
    funcaoIR.usaExcecao = usaExcecaoAtual;
    funcaoIR.bytesArrays = bytesArraysAtual;
    // total de slots de 16 bytes que o frame precisa: parâmetros +
    // variáveis declaradas(variaveisLocais.proximoSlot já contabiliza os dois).
    funcaoIR.totalSlots = ctx.variaveisLocais.proximoSlot;
    ctx.variaveisLocais.liberar();
    contextoAtual = contextoAnterior;
    ctx.liberar();

    // comando com erro foi descartado do IR(ver gerarBlocoComandos): IR incompleto não passa pelo alocador, e o resultado nem vai ser montado
    if(diagnosticos().size() == errosAntes) alocarRegistradores(funcaoIR);
    return funcaoIR;
}

// detecta se um ComandoIR de #chamada_sistema crua e a chamada SAIR,
// usada pra saber se "inicio" já termina o processo por conta propria.
inline bool GeradorIR::comandoCrahamadaTerminaProcesso(const ComandoIR& comandoIR) {
    if(comandoIR.tipo != ComandoIR::Tipo::CHAMADA_SISTEMA_CRUA) return false;
    if(comandoIR.chamadaSistemaCrua.argumentos.tam == 0) return false;
    const ArgumentoIR& idAbstrato = comandoIR.chamadaSistemaCrua.argumentos[0];
    if(idAbstrato.tipo != ArgumentoIR::Tipo::IMEDIATO) return false;
    return static_cast<ChamadaSistemaId>(idAbstrato.imediato) == ChamadaSistemaId::SAIR;
}

// monta "#chamada_sistema SAIR, 0" cru, usado como saída implícita de "inicio".
inline ComandoIR GeradorIR::gerarSairImplicito() {
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::CHAMADA_SISTEMA_CRUA;
    comandoIR.chamadaSistemaCrua.iniciar();

    ArgumentoIR idSair;
    idSair.tipo = ArgumentoIR::Tipo::IMEDIATO;
    idSair.simbolo = nullptr;
    idSair.imediato = static_cast<long>(ChamadaSistemaId::SAIR_GRUPO);
    comandoIR.chamadaSistemaCrua.argumentos.empurrar(idSair);

    ArgumentoIR codigo;
    codigo.tipo = ArgumentoIR::Tipo::IMEDIATO;
    codigo.simbolo = nullptr;
    codigo.imediato = 0;
    comandoIR.chamadaSistemaCrua.argumentos.empurrar(codigo);

    return comandoIR;
}

inline void GeradorIR::registrarLigacoes(const Programa& programa) {
    for(int i = 0; i < programa.ligacoes.tam; i++) {
        const char* nome = programa.ligacoes[i].caminho;
        if(ligacoes.buscar(nome) < 0) ligacoes.empurrar(nome);
    }
}
// "Nome_criar" de uma classe que herda: chama o "criar" da base(a mais próxima que tiver) antes do corpo, passando o próprio "este"(Nome* serve como Base*).
// É automático, então esse "criar" da base só pode ter o parâmetro "este". Classe sem "criar" próprio não chama o da base.
inline void GeradorIR::emitirConstrutorBase(const DeclaracaoFuncao& funcao, Vetor<ComandoIR>& saida) {
    if(funcao.parametros.tam == 0 || !funcao.parametros[0].nomeEspaco) return;
    if(strcmp(funcao.parametros[0].nome, "este") != 0) return;
    std::string nomeEspacoStr = funcao.parametros[0].nomeEspaco;
    if(nomeEspacoStr + "_.criar" != funcao.nome) return;
    int id = espacos.buscar(nomeEspacoStr.c_str());
    if(id < 0) return;
    int idBase = baseDoEspaco(id);
    if(idBase < 0) return;
    std::string nomeCriar;
    if(!buscarMetodo(idBase, ".criar", nomeCriar)) return;
    int totalParametros;
    funcoesUsuario.buscar(nomeCriar.c_str(), &totalParametros);
    if(totalParametros != 1) {
        throw std::runtime_error("O construtor '" + nomeCriar + "' da base de '" + nomeEspacoStr + "' tem parâmetros, mas o construtor da base é chamado automático e só pode ter 'este'");
    }
    emitirChamada(nomeCriar.c_str(), {argumentoEspaco(0, idBase)}, saida);
}