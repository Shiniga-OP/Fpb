// util/analise/analise_controle.h
#pragma once
#include "../analisador.h"

// analisa: "retorne;"(sem valor) ou "retorne expr;"(com valor). A
// checagem de qual forma bate com o tipo de retorno da função(nulo vs
// tipado) fica pro GeradorIR, que ja tem acesso ao tipo da função atual.
inline ComandoRetorne Analisador::analisarRetorne() {
    consumir(TipoToken::RETORNE, "esperado 'retorne'");
    ComandoRetorne cr;
    cr.temValor = !verificar(TipoToken::PONTO_VIRGULA);
    if(cr.temValor) cr.valor = analisarExpressaoAditiva();
    pularPontoVirgula();
    return cr;
}

// analisa: se(condicao) BLOCO [senao (se(...) BLOCO | BLOCO)]
inline ComandoSe Analisador::analisarSe() {
    consumir(TipoToken::SE, "esperado 'se'");
    consumir(TipoToken::ABRE_PARENTESE, "esperado '(' após 'se'");

    ComandoSe comandoSe;
    comandoSe.iniciar();
    comandoSe.condicao = analisarCondicao("se");
    consumir(TipoToken::FECHA_PARENTESE, "esperado ')' após condição do 'se'");

    analisarBloco(*comandoSe.entao);

    if(verificar(TipoToken::SENAO)) {
        pos++;
        comandoSe.temSenao = true;
        comandoSe.senaoCorpo = new Vetor<Comando>();
        comandoSe.senaoCorpo->iniciar();
        if(verificar(TipoToken::SE)) {
            // "senao se": encadeia como um unico Comando SE dentro do corpo do senao.
            size_t inicioAninhado = pos;
            Comando comandoAninhado;
            comandoAninhado.tipo = Comando::Tipo::SE;
            comandoAninhado.comandoSe = analisarSe();
            comandoSe.senaoCorpo->empurrar(posicionarComando(comandoAninhado, tokens, inicioAninhado, pos));
        } else {
            analisarBloco(*comandoSe.senaoCorpo);
        }
    }
    return comandoSe;
}

// analisa: enquanto(condicao) BLOCO
inline ComandoEnquanto Analisador::analisarEnquanto() {
    consumir(TipoToken::ENQUANTO, "esperado 'enquanto'");
    consumir(TipoToken::ABRE_PARENTESE, "esperado '(' apos 'enquanto'");

    ComandoEnquanto comandoEnquanto;
    comandoEnquanto.iniciar();
    comandoEnquanto.condicao = analisarCondicao("enquanto");
    consumir(TipoToken::FECHA_PARENTESE, "esperado ')' apos condicao do 'enquanto'");

    analisarBloco(*comandoEnquanto.corpo);
    return comandoEnquanto;
}

// uma parte do cabeçalho do "por", empurrada em "destino": inicialização (declaração ou
// reatribuição) quando ehInicio, ou passo (só reatribuição: "i = i + 1", "i += 1", "i++").
inline void Analisador::analisarPartePor(Vetor<Comando>& destino, bool ehInicio) {
    Comando comando;
    size_t inicio = pos;
    bool comecaComTipo = ehTokenTipoValor(atual().tipo) || (verificar(TipoToken::NULO) && tipoEm(1) == TipoToken::VEZES) || ehInicioDeclaracaoEspaco();
    if(ehInicio && comecaComTipo) {
        comando.tipo = Comando::Tipo::DECLARACAO_VARIAVEL;
        comando.declaracaoVariavel = analisarDeclaracaoVariavel();
    } else if(verificar(TipoToken::IDENTIFICADOR) && ehTokenReatribuicao(tipoEm(1))) {
        comando.tipo = Comando::Tipo::REATRIBUICAO;
        comando.reatribuicao = analisarReatribuicao();
    } else if(verificar(TipoToken::IDENTIFICADOR) && tipoEm(1) == TipoToken::PONTO) {
        comando.tipo = Comando::Tipo::ATRIBUICAO_CAMPO;
        comando.atribuicaoCampo = analisarAtribuicaoCampo();
    } else if(ehInicio) {
        erro("esperado declaração ou reatribuição na inicialização do 'por'");
    } else {
        erro("esperado reatribuição (i = i + 1, i += 1, i++) no passo do 'por'");
    }
    destino.empurrar(posicionarComando(comando, tokens, inicio, pos));
}

// analisa: por(inicio; condicao; passo) BLOCO. Inicio e passo podem ser vazios.
inline ComandoPor Analisador::analisarPor() {
    consumir(TipoToken::POR, "esperado 'por'");
    consumir(TipoToken::ABRE_PARENTESE, "esperado '(' após 'por'");

    ComandoPor comandoPor;
    comandoPor.iniciar();
    if(!verificar(TipoToken::PONTO_VIRGULA)) analisarPartePor(*comandoPor.inicio, true);
    // declaração/reatribuição já consomem o ';' sozinhas(é opcional nelas): só exige se não veio
    if(tokens[pos - 1].tipo != TipoToken::PONTO_VIRGULA) consumir(TipoToken::PONTO_VIRGULA, "esperado ';' após a inicialização do 'por'");

    comandoPor.condicao = analisarCondicao("por");
    consumir(TipoToken::PONTO_VIRGULA, "esperado ';' após a condição do 'por'");

    if(!verificar(TipoToken::FECHA_PARENTESE)) analisarPartePor(*comandoPor.passo, false);
    consumir(TipoToken::FECHA_PARENTESE, "esperado ')' após o passo do 'por'");

    analisarBloco(*comandoPor.corpo);
    return comandoPor;
}

// analisa: apagar expressao;
inline ComandoApagar Analisador::analisarApagar() {
    consumir(TipoToken::APAGAR, "esperado 'apagar'");
    ComandoApagar ca;
    ca.alvo = analisarExpressaoAditiva();
    pularPontoVirgula();
    return ca;
}

// analisa: tentar BLOCO pegar(Nome* e) BLOCO
inline ComandoTentar Analisador::analisarTentar() {
    consumir(TipoToken::TENTAR, "esperado 'tentar'");
    ComandoTentar t;
    t.iniciar();
    analisarBloco(*t.corpo);
    consumir(TipoToken::PEGAR, "esperado 'pegar' depois do bloco do 'tentar'");
    consumir(TipoToken::ABRE_PARENTESE, "esperado '(' após 'pegar'");
    t.nomeEspaco = strdup(consumir(TipoToken::IDENTIFICADOR, "esperado o tipo da exceção em 'pegar'").valor);
    consumir(TipoToken::VEZES, "esperado '*' no 'pegar': use 'pegar(Excecao* e)'");
    t.nomeVar = strdup(consumir(TipoToken::IDENTIFICADOR, "esperado nome da variável da exceção").valor);
    consumir(TipoToken::FECHA_PARENTESE, "esperado ')' após a variável do 'pegar'");
    analisarBloco(*t.pegar);
    return t;
}

// analisa: lancar expressao;
inline ComandoLancar Analisador::analisarLancar() {
    consumir(TipoToken::LANCAR, "esperado 'lancar'");
    ComandoLancar l;
    l.valor = analisarExpressaoAditiva();
    pularPontoVirgula();
    return l;
}