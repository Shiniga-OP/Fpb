// compilador/ir/gerador_funcoes.h
#pragma once
#include "geradorir.h"

inline void coletarFuncaoReferenciada(const ArgumentoIR& arg, std::vector<std::string>& saida) {
    if(arg.tipo == ArgumentoIR::Tipo::SIMBOLO_TEXTO && arg.ehFuncao) saida.push_back(arg.simbolo);
}

// varre um bloco de ComandoIR ja gerado(incluindo recursivamente dentro
// de "se"/"enquanto") coletando o nome de toda funcao de usuario chamada
// via CHAMADA_FUNCAO_USUARIO. Usado pela eliminação sob demanda em gerarFuncaoAlcancavel.
inline void coletarChamadasUsuario(const std::vector<ComandoIR>& bloco, std::vector<std::string>& saida) {
    for(size_t i = 0; i < bloco.size(); i++) {
        const ComandoIR& c = bloco[i];
        if(c.tipo == ComandoIR::Tipo::CHAMADA_FUNCAO_USUARIO) {
            if(!c.chamadaFuncaoUsuario.indireta) saida.push_back(c.chamadaFuncaoUsuario.nome);
            for(size_t j = 0; j < c.chamadaFuncaoUsuario.argumentos.size(); j++) coletarFuncaoReferenciada(c.chamadaFuncaoUsuario.argumentos[j], saida);
        } else if(c.tipo == ComandoIR::Tipo::REATRIBUICAO) {
            coletarFuncaoReferenciada(c.instrucaoReatribuicao.valor, saida);
        } else if(c.tipo == ComandoIR::Tipo::ESCRITA_INDEXADA) {
            coletarFuncaoReferenciada(c.instrucaoEscritaIndexada.valor, saida);
        }
        paraCadaFilho(c, [&saida](const std::vector<ComandoIR>& filho) { coletarChamadasUsuario(filho, saida); });
    }
}

inline ProgramaIR GeradorIR::gerar(const Programa& programa) {
    // 1. registra a assinatura + corpo de cada função do programa principal.
    registrarFuncoes(programa);
    registrarEspacos(programa);
    registrarLigacoes(programa);
    registrarGlobaisDeclaradas(programa);
    // 2. o carregador já leu cada "#incluir"(dedupe por caminho absoluto) em prepararPrincipal;
    //    aqui registramos assinatura + corpo de cada função das bibliotecas.
    for(size_t i = 0; i < carregador.programas.size(); i++) {
        registrarFuncoes(*carregador.programas[i], carregador.origem((int)i));
        registrarEspacos(*carregador.programas[i], carregador.origem((int)i));
        registrarLigacoes(*carregador.programas[i]);
        registrarGlobaisDeclaradas(*carregador.programas[i]);
    }
    validarHeranca();
    // 3. gera FuncaoIR só pras funções alcançáveis a partir das raízes
    //    ("inicio" ou "@exportar", no principal ou nos incluídos).
    ProgramaIR ir;
    std::vector<std::string> jaGeradas;
    if(!globaisDeclarados.empty()) {
        jaGeradas.push_back("_iniciar_globais");
    }
    for(size_t i = 0; i < programa.funcoes.size(); i++) {
        const DeclaracaoFuncao& f = programa.funcoes[i];
        if(f.ehExportada || f.ehExcecao || f.nome == "inicio") gerarFuncaoAlcancavel(f.nome.c_str(), ir, jaGeradas);
    }
    for(size_t i = 0; i < carregador.programas.size(); i++) {
        for(size_t j = 0; j < carregador.programas[i]->funcoes.size(); j++) {
            const DeclaracaoFuncao& f = carregador.programas[i]->funcoes[j];
            if(f.ehExportada || f.ehExcecao || f.nome == "inicio") gerarFuncaoAlcancavel(f.nome.c_str(), ir, jaGeradas);
        }
    }
    if(!globaisDeclarados.empty()) {
        try {
            FuncaoIR ini = gerarIniciarGlobais(ir.dados);
            std::vector<std::string> chamadasIni;
            coletarChamadasUsuario(ini.instrucoes, chamadasIni);
            ir.funcoes.push_back(std::move(ini));

            for(size_t i = 0; i < chamadasIni.size(); i++) {
                gerarFuncaoAlcancavel(chamadasIni[i].c_str(), ir, jaGeradas);
            }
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
        size_t jaGeradasAntes = std::string::npos;
        size_t globaisAntes = std::string::npos;
        while(jaGeradasAntes != jaGeradas.size() || globaisAntes != globais.size()) {
            jaGeradasAntes = jaGeradas.size();
            globaisAntes = globais.size();
            // por índice e com cópia dos símbolos: gerarFuncaoAlcancavel pode empurrar em "globais" e realocar o vetor
            for(size_t i = 0; i < globais.size(); i++) {
                if(!globais[i].ehTabela) continue;
                std::vector<std::string> simbolos = globais[i].simbolosValores;  // cópia estável
                for(size_t k = 0; k < simbolos.size(); k++) {
                    if(simbolos[k].empty()) continue;
                    gerarFuncaoAlcancavel(simbolos[k].c_str(), ir, jaGeradas);
                }
            }
        }
    }
    // 4. valida as funções do arquivo principal que não foram alcançadas: gera e descarta,
    //    só pra acusar erro (tipo não declarado, função inexistente...). Roda depois da
    //    geração real pra não mexer nos dados estáticos do resultado.
    // a validação também registra globais(inclusive tabelas de métodos que apontariam pra funções não geradas: símbolo indefinido no link).
    // O que ela registrar é descartado no fim, pois a geração real já terminou.
    size_t globaisAntesValidacao = globais.size();
    for(size_t i = 0; i < programa.funcoes.size(); i++) {
        const DeclaracaoFuncao& f = programa.funcoes[i];
        if(f.ehExterna) continue;
        if(buscarNome(jaGeradas, f.nome) >= 0) continue;
        std::vector<DadoEstaticoIR> descarte;
        try {
            FuncaoIR teste = gerarFuncao(f, descarte);
            (void)teste;   // só validamos: descartado no fim do escopo
        } catch(const ErroCompilacao& e) {
            registrarDiagnostico(e);
        } catch(const std::runtime_error& e) {
            registrarErroSemantico(e, f.arquivo, f.linha, f.coluna, f.tam);
        }
    }
    globais.resize(globaisAntesValidacao);   // destrói o que a validação registrou
    for(size_t i = 0; i < globais.size(); i++) ir.globais.push_back(std::move(globais[i]));
    globais.clear(); // só o array: os símbolos agora são do ProgramaIR
    // 5. sem "inicio" (no principal ou nos incluídos) o resultado é uma biblioteca.
    ir.ehBibli = true;
    for(size_t i = 0; i < programa.funcoes.size(); i++) {
        if(programa.funcoes[i].nome == "inicio") ir.ehBibli = false;
    }
    for(size_t i = 0; i < carregador.programas.size(); i++) {
        for(size_t j = 0; j < carregador.programas[i]->funcoes.size(); j++) {
            if(carregador.programas[i]->funcoes[j].nome == "inicio") ir.ehBibli = false;
        }
    }
    // 6. biblioteca não tem "inicio" pra chamar o _iniciar_globais: ele vai pra .init_array e o carregador dinâmico chama ao carregar a .so.
    if(ir.ehBibli) {
        for(size_t i = 0; i < ir.funcoes.size(); i++) {
            if(ir.funcoes[i].nome == "_iniciar_globais") ir.funcoes[i].ehIniciador = true;
        }
    }
    // com diagnóstico, a raiz pode ter sumido só porque falhou: aí o erro dela já basta
    if(ir.funcoes.empty() && diagnosticos().empty()) {
        throw std::runtime_error("Nenhuma função raiz: o programa precisa de 'inicio' ou de uma função '@exportar'");
    }
    return ir;
}

// true se as duas funções têm os mesmos parâmetros e o mesmo retorno: a declaração de um método na classe(sem corpo) e a definição dele têm que bater.
// Os dois lados precisam concordar em quais parâmetros têm valor padrão. O valor que vale é o da definição.
inline bool mesmaAssinatura(const DeclaracaoFuncao& a, const DeclaracaoFuncao& b) {
    if(a.parametros.size() != b.parametros.size() || a.ehVariadica != b.ehVariadica) return false;
    if(a.tipoRetorno.ehNulo != b.tipoRetorno.ehNulo || a.tipoRetorno.tipo != b.tipoRetorno.tipo || a.tipoRetorno.nomeEspaco != b.tipoRetorno.nomeEspaco) return false;
    for(size_t i = 0; i < a.parametros.size(); i++) {
        if(a.parametros[i].tipo != b.parametros[i].tipo || a.parametros[i].nomeEspaco != b.parametros[i].nomeEspaco) return false;
        if(a.parametros[i].temPadrao != b.parametros[i].temPadrao) return false;
    }
    return true;
}

// registra assinatura(nome/parâmetros/retorno) e corpo(AST) de cada
// funcao de "programa" nas tabelas globais, checando nome duplicado
// contra qualquer função já registrada(programa principal ou biblioteca
// anterior). "origem" e usada so na mensagem de erro.
inline void GeradorIR::registrarFuncoes(const Programa& programa, const std::string& origem) {
    for(size_t i = 0; i < programa.funcoes.size(); i++) {
        const DeclaracaoFuncao& funcao = programa.funcoes[i];
        int totalParametrosIgnorado;
        if(funcoesUsuario.buscar(funcao.nome, &totalParametrosIgnorado)) {
            // uma declaração sem corpo(método declarado na classe, ou função externa) e uma definição com corpo de mesmo nome valem como uma função só, em qualquer ordem.
            // Vale a definição. Duas declarações, ou duas definições, continuam sendo nome repetido.
            const DeclaracaoFuncao* anterior = nullptr;
            if(!corposFuncoesUsuario.buscar(funcao.nome, &anterior) || anterior->ehExterna == funcao.ehExterna) {
                throw std::runtime_error("Função '" + funcao.nome + "' definida mais de uma vez (conflito ao incluir '" + origem + "')");
            }
            if(!mesmaAssinatura(*anterior, funcao)) {
                throw std::runtime_error("A definição de '" + funcao.nome + "' não bate com a declaração: parâmetros, valores padrão ou retorno diferentes (conflito ao incluir '" + origem + "')");
            }
            if(funcao.ehExterna) continue;
            if(anterior->ehExportada && !funcao.ehExportada) {
                throw std::runtime_error("A definição de '" + funcao.nome + "' precisa de '@exportar', como a declaração dela (conflito ao incluir '" + origem + "')");
            }
            funcoesUsuario.substituir(funcao.nome, (int)funcao.parametros.size(), funcao.tipoRetorno, funcao.ehVariadica);
            corposFuncoesUsuario.substituir(funcao.nome, &funcao);
            cacheTotalFuncoes = (size_t)-1; // os caches da hierarquia leem o corpo registrado(classeExportada): recalcular
            continue;
        }
        funcoesUsuario.definir(funcao.nome, (int)funcao.parametros.size(), funcao.tipoRetorno, funcao.ehVariadica);
        corposFuncoesUsuario.definir(funcao.nome, &funcao);
    }
}

// gera(se ainda não foi gerada) a FuncaoIR de "nome" e, recursivamente,
// de toda função de usuario chamada(direta ou indiretamente) a partir
// dela. "jaGeradas" evita reprocessar a mesma função mais de uma vez
// (tanto por seguranca contra recursão infinita quanto por eficiência).
// Ponto de recuperação por função: o erro da função vira diagnóstico na posição dela e as outras seguem.
inline void GeradorIR::gerarFuncaoAlcancavel(const char* nome, ProgramaIR& ir, std::vector<std::string>& jaGeradas) {
    if(buscarNome(jaGeradas, std::string(nome)) >= 0) return; // ja gerada
    jaGeradas.push_back(nome);

    const DeclaracaoFuncao* corpo = nullptr;
    if(!corposFuncoesUsuario.buscar(nome, &corpo)) {
        throw std::runtime_error("Função '" + std::string(nome) + "' não foi declarada (faltou #incluir a biblioteca correta?)");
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
    std::vector<std::string> chamadasEncontradas;
    coletarChamadasUsuario(funcaoIR.instrucoes, chamadasEncontradas);
    ir.funcoes.push_back(std::move(funcaoIR));
    for(size_t i = 0; i < chamadasEncontradas.size(); i++) {
        gerarFuncaoAlcancavel(chamadasEncontradas[i].c_str(), ir, jaGeradas);
    }
}

inline FuncaoIR GeradorIR::gerarFuncao(const DeclaracaoFuncao& funcao, std::vector<DadoEstaticoIR>& dados) {
    size_t errosAntes = diagnosticos().size();
    if(funcao.ehNua && funcao.ehExcecao) falhar("Função '", funcao.nome, "' não pode ser '@nua' e '@excecao' ao mesmo tempo");
    if((funcao.ehNua || funcao.ehExcecao) && (!funcao.parametros.empty() || !funcao.tipoRetorno.ehNulo)) falhar("Função '", funcao.nome, "' com '@nua' ou '@excecao' não pode ter parâmetros nem retorno");
    if(funcao.nome == "inicio") {
        size_t total = funcao.parametros.size();
        if(total != 0 && total != 2 && total != 3) falhar("Função 'inicio' deve ter 0 parâmetros, 2 ('int argc, car** argv') ou 3 ('int argc, car** argv, car** env')");
        if(funcao.ehVariadica) falhar("Função 'inicio' não pode ser variádica");
    }
    bool devolveEspaco = retornaEspacoPorValor(funcao.tipoRetorno);
    int deslocamento = devolveEspaco ? 1 : 0; // o endereço do resultado ocupa o slot 0: os parâmetros declarados começam no 1
    if(devolveEspaco && funcao.nome == "inicio") falhar("Função 'inicio' não pode devolver espaço");
    if(devolveEspaco && funcao.ehFinal) falhar("Função 'final' '", funcao.nome, "' não pode devolver espaço por valor");
    if(funcao.ehFinal) conferirFuncaoFinal(funcao);
    FuncaoIR funcaoIR;
    bytesArraysAtual = 0;
    usaTentarAtual = false;
    usaExcecaoAtual = false;
    funcaoIR.nome = funcao.nome;
    funcaoIR.ehExportada = funcao.ehExportada;
    funcaoIR.totalParametros = (int)funcao.parametros.size() + deslocamento;
    funcaoIR.ehInicio = (funcao.nome == "inicio");
    funcaoIR.ehNua = funcao.ehNua;
    funcaoIR.ehExcecao = funcao.ehExcecao;
    funcaoIR.temRetornoTipado = !funcao.tipoRetorno.ehNulo && !devolveEspaco; // com espaço por valor não sobra nada em x0: o resultado já foi copiado pro endereço oculto

    // tabela de variaveis locais: vale so durante a geracao desta funcao.
    // parametros ja chegam prontos em x0..x5(convencao AAPCS64), entao
    // são pre-registrados aqui como REGISTRADOR, sem copia nenhuma. Novas
    // variáveis declaradas no corpo continuam alocando slots a partir daqui.
    ContextoFuncao ctx(funcao, dados);
    ContextoFuncao* contextoAnterior = contextoAtual;
    contextoAtual = &ctx;
    iniciarInternosZerados = false;
    ctx.variaveisLocais.iniciar((int)funcao.parametros.size() + deslocamento);
    if(devolveEspaco) {
        funcaoIR.parametrosLargura.push_back(8);
        funcaoIR.parametrosFlutuante.push_back(false);
    }
    for(size_t i = 0; i < funcao.parametros.size(); i++) {
        int slotParametro = (int)i + deslocamento;
        ArgumentoIR arg = argumentoSlot(slotParametro, funcao.parametros[i].tipo);
        if(!funcao.parametros[i].nomeEspaco.empty()) arg.idEspaco = obterIdEspaco(funcao.parametros[i].nomeEspaco.c_str());
        if(funcao.parametros[i].tipo == TipoVariavel::ESPACO) arg.espacoPorValor = true; // "Nome x" por valor: o chamador passa o endereço de uma cópia, então "x = y" aqui copia campo a campo
        ctx.variaveisLocais.definirComSlot(funcao.parametros[i].nome, arg, slotParametro);
        if(funcao.parametros[i].tipo == TipoVariavel::ESPACO) registrarLiberacaoAutomatica(slotParametro, arg.idEspaco, ctx);
        funcaoIR.parametrosLargura.push_back(arg.larguraBytes);
        funcaoIR.parametrosFlutuante.push_back(arg.ehFlutuante);
    }
    // "inicio" @nua não chama _iniciar_globais: ele usa a pilha, que o corpo ainda nem configurou
    if(funcaoIR.ehInicio && !funcaoIR.ehNua && !globaisDeclarados.empty()) {
        emitirChamada("_iniciar_globais", {}, funcaoIR.instrucoes);
    }
    vincularGlobais(ctx, funcaoIR.instrucoes);
    emitirConstrutorBase(funcao, funcaoIR.instrucoes);
    funcaoIR.retornoFlutuante = !funcao.tipoRetorno.ehNulo && tipoEhFlutuante(funcao.tipoRetorno.tipo);
    funcaoIR.retornoLargura = funcao.tipoRetorno.ehNulo ? 8 : larguraDoTipo(funcao.tipoRetorno.tipo);
    gerarBlocoComandos(funcao.corpo, funcaoIR.instrucoes, ctx);
    const Comando* ultimo = !funcao.corpo.empty() ? &funcao.corpo.back() : nullptr;
    bool terminaComRetorne = ultimo && (ultimo->tipo == Comando::Tipo::RETORNE || ultimo->tipo == Comando::Tipo::LANCAR);
    // o ultimo ComandoIR emitido por uma chamada de sistema e a propria chamada(os auxiliares vem antes)
    bool terminaComSair = ultimo && ultimo->tipo == Comando::Tipo::CHAMADA_SISTEMA_CRUA && !funcaoIR.instrucoes.empty() && comandoCrahamadaTerminaProcesso(funcaoIR.instrucoes.back());
    if(!terminaComRetorne && !terminaComSair) emitirLiberacoesDeEscopo(0, false, funcaoIR.instrucoes, ctx);
    // pode emitir "ret". Se o programador não terminou com SAIR
    // explícito, força um sair(0) implícito pra não cair em lixo.
    if(funcaoIR.ehInicio && !funcaoIR.ehNua && !terminaComSair) {
        funcaoIR.instrucoes.push_back(gerarSairImplicito());
    }
    // funcao tipada(int/car/car*) precisa terminar com "retorne": sem
    // isso o corpo cairia direto no epilogo com um valor indefinido em
    // x0. "retorne" no meio do corpo(dentro de "se"/"enquanto") e
    // permitido e não passa por essa checagem, mas o ÚLTIMO comando do
    // corpo precisa ser "retorne" explicito.
    if(!funcao.tipoRetorno.ehNulo && !terminaComRetorne) {
        throw std::runtime_error("Função '" + funcao.nome + "' precisa terminar com 'retorne <valor>;'");
    }
    funcaoIR.usaTentar = usaTentarAtual;
    funcaoIR.usaExcecao = usaExcecaoAtual;
    funcaoIR.bytesArrays = bytesArraysAtual;
    // total de slots de 16 bytes que o frame precisa: parâmetros +
    // variáveis declaradas(variaveisLocais.proximoSlot já contabiliza os dois).
    funcaoIR.totalSlots = ctx.variaveisLocais.proximoSlot;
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
    if(comandoIR.chamadaSistemaCrua.argumentos.empty()) return false;
    const ArgumentoIR& idAbstrato = comandoIR.chamadaSistemaCrua.argumentos[0];
    if(idAbstrato.tipo != ArgumentoIR::Tipo::IMEDIATO) return false;
    return static_cast<ChamadaSistemaId>(idAbstrato.imediato) == ChamadaSistemaId::SAIR;
}

// monta "#chamada_sistema SAIR, 0" cru, usado como saída implícita de "inicio".
inline ComandoIR GeradorIR::gerarSairImplicito() {
    ComandoIR comandoIR;
    comandoIR.tipo = ComandoIR::Tipo::CHAMADA_SISTEMA_CRUA;

    ArgumentoIR idSair;
    idSair.tipo = ArgumentoIR::Tipo::IMEDIATO;
    idSair.imediato = static_cast<long>(ChamadaSistemaId::SAIR_GRUPO);
    comandoIR.chamadaSistemaCrua.argumentos.push_back(idSair);

    ArgumentoIR codigo;
    codigo.tipo = ArgumentoIR::Tipo::IMEDIATO;
    codigo.imediato = 0;
    comandoIR.chamadaSistemaCrua.argumentos.push_back(codigo);

    return comandoIR;
}

inline void GeradorIR::registrarLigacoes(const Programa& programa) {
    for(size_t i = 0; i < programa.ligacoes.size(); i++) {
        const std::string& nome = programa.ligacoes[i].caminho;
        if(buscarNome(ligacoes, nome) < 0) ligacoes.push_back(nome);
    }
}

// "Nome_criar" de uma classe que herda: chama o "criar" da base(a mais próxima que tiver) antes do corpo, passando o próprio "este"(Nome* serve como Base*).
// É automático, então esse "criar" da base só pode ter o parâmetro "este". Classe sem "criar" próprio não chama o da base.
inline void GeradorIR::emitirConstrutorBase(const DeclaracaoFuncao& funcao, std::vector<ComandoIR>& saida) {
    if(funcao.parametros.empty() || funcao.parametros[0].nomeEspaco.empty()) return;
    if(funcao.parametros[0].nome != "este") return;
    std::string nomeEspacoStr = funcao.parametros[0].nomeEspaco;
    if(nomeEspacoStr + "_.criar" != funcao.nome) return;
    int id = espacos.buscar(nomeEspacoStr);
    if(id < 0) return;
    int idBase = baseDoEspaco(id);
    if(idBase < 0) return;
    std::string nomeCriar;
    if(!buscarMetodo(idBase, ".criar", nomeCriar)) return;
    int totalParametros;
    funcoesUsuario.buscar(nomeCriar, &totalParametros);
    if(totalParametros != 1) {
        throw std::runtime_error("O construtor '" + nomeCriar + "' da base de '" + nomeEspacoStr + "' tem parâmetros, mas o construtor da base é chamado automático e só pode ter 'este'");
    }
    emitirChamada(nomeCriar.c_str(), {argumentoEspaco(0, idBase)}, saida);
}