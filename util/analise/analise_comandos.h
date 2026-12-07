// util/analise/analise_comandos.h
#pragma once
#include "../analisador.h"

// analisa um comando dentro do corpo de uma função e marca nele a posição no fonte.
inline Comando Analisador::analisarComando() {
    size_t inicio = pos;
    Comando comando = analisarComandoSemPosicao();
    return posicionarComando(comando, tokens, inicio, pos);
}

// "#instrucao<NOME>;": o lexer já entrega o nome no valor do token.
inline ComandoInstrucao Analisador::analisarInstrucao() {
    ComandoInstrucao instrucao;
    instrucao.texto = strdup(consumir(TipoToken::INSTRUCAO, "esperado #instrucao").valor);
    pularPontoVirgula();
    return instrucao;
}

// declaração de variável(int/car*/nulo*), chamada de sistema crua(#chamada_sistema), controle, atribuição ou chamada de função normal(nome(...)).
inline Comando Analisador::analisarComandoSemPosicao() {
    Comando comando;
    bool inicioDeclaracaoNuloPonteiro = verificar(TipoToken::NULO) && tipoEm(1) == TipoToken::VEZES;
    if(verificar(TipoToken::FINAL) || ehTokenTipoValor(atual().tipo) || inicioDeclaracaoNuloPonteiro || ehInicioDeclaracaoEspaco()) {
        comando.tipo = Comando::Tipo::DECLARACAO_VARIAVEL;
        comando.declaracaoVariavel = analisarDeclaracaoVariavel();
        return comando;
    }
    if(verificar(TipoToken::CHAMADA_SISTEMA)) {
        comando.tipo = Comando::Tipo::CHAMADA_SISTEMA_CRUA;
        comando.chamadaSistemaCrua = analisarChamadaSistemaCrua();
        return comando;
    }
    if(verificar(TipoToken::INSTRUCAO)) {
        comando.tipo = Comando::Tipo::INSTRUCAO_CRUA;
        comando.instrucaoCrua = analisarInstrucao();
        return comando;
    }
    if(verificar(TipoToken::SE)) {
        comando.tipo = Comando::Tipo::SE;
        comando.comandoSe = analisarSe();
        return comando;
    }
    if(verificar(TipoToken::ENQUANTO)) {
        comando.tipo = Comando::Tipo::ENQUANTO;
        comando.comandoEnquanto = analisarEnquanto();
        return comando;
    }
    if(verificar(TipoToken::POR)) {
        comando.tipo = Comando::Tipo::POR;
        comando.comandoPor = analisarPor();
        return comando;
    }
    if(verificar(TipoToken::APAGAR)) {
        comando.tipo = Comando::Tipo::APAGAR;
        comando.comandoApagar = analisarApagar();
        return comando;
    }
    if(verificar(TipoToken::ESCREVER_REG)) {
        comando.tipo = Comando::Tipo::EXPRESSAO;
        comando.expressao = analisarPrimariaSemPosfixo();
        pularPontoVirgula();
        return comando;
    }
    if(verificar(TipoToken::PARE)) {
        comando.tipo = Comando::Tipo::PARE;
        pos++;
        pularPontoVirgula();
        return comando;
    }
    if(verificar(TipoToken::CONTINUE)) {
        comando.tipo = Comando::Tipo::CONTINUE;
        pos++;
        pularPontoVirgula();
        return comando;
    }
    if(verificar(TipoToken::TENTAR)) {
        comando.tipo = Comando::Tipo::TENTAR;
        comando.comandoTentar = analisarTentar();
        return comando;
    }
    if(verificar(TipoToken::LANCAR)) {
        comando.tipo = Comando::Tipo::LANCAR;
        comando.comandoLancar = analisarLancar();
        return comando;
    }
    if(verificar(TipoToken::RETORNE)) {
        comando.tipo = Comando::Tipo::RETORNE;
        comando.comandoRetorne = analisarRetorne();
        return comando;
    }
    if(verificar(TipoToken::IDENTIFICADOR) && tipoEm(1) == TipoToken::IGUAL && tipoEm(2) == TipoToken::CHAMADA_SISTEMA) {
        comando.tipo = Comando::Tipo::CHAMADA_SISTEMA_CRUA;
        comando.chamadaSistemaCrua = analisarChamadaSistemaComDestino();
        return comando;
    }
    if(verificar(TipoToken::IDENTIFICADOR) && ehTokenReatribuicao(tipoEm(1))) {
        comando.tipo = Comando::Tipo::REATRIBUICAO;
        comando.reatribuicao = analisarReatribuicao();
        return comando;
    }
    if(verificar(TipoToken::IDENTIFICADOR) && tipoEm(1) == TipoToken::PONTO && tipoEm(2) == TipoToken::IDENTIFICADOR && tipoEm(3) == TipoToken::PONTO) {
        return analisarComandoCadeia();
    }
    if(ehChamadaMetodo()) {
        comando.tipo = Comando::Tipo::CHAMADA_FUNCAO;
        comando.chamadaFuncao = analisarChamadaMetodo();
        return comando;
    }
    if(ehIndexacaoSeguidaDePonto()) {
        return analisarComandoCadeia();
    }
    if(verificar(TipoToken::IDENTIFICADOR) && tipoEm(1) == TipoToken::PONTO && tipoEm(2) == TipoToken::IDENTIFICADOR && tipoEm(3) == TipoToken::ABRE_COLCHETE) {
        comando.tipo = Comando::Tipo::ATRIBUICAO_INDEXADA;
        comando.atribuicaoIndexada = analisarAtribuicaoIndexada();
        return comando;
    }
    if(verificar(TipoToken::IDENTIFICADOR) && tipoEm(1) == TipoToken::PONTO) {
        comando.tipo = Comando::Tipo::ATRIBUICAO_CAMPO;
        comando.atribuicaoCampo = analisarAtribuicaoCampo();
        return comando;
    }
    if(verificar(TipoToken::IDENTIFICADOR) && tipoEm(1) == TipoToken::ABRE_COLCHETE) {
        comando.tipo = Comando::Tipo::ATRIBUICAO_INDEXADA;
        comando.atribuicaoIndexada = analisarAtribuicaoIndexada();
        return comando;
    }
    comando.tipo = Comando::Tipo::CHAMADA_FUNCAO;
    comando.chamadaFuncao = analisarChamadaFuncao();
    return comando;
}

// analisa um comando com cadeia de '.' (a.b.c = e; a.b.c += e; a.b.c++; a.b.metodo(...);)
inline Comando Analisador::analisarComandoCadeia() {
    Comando comando;
    Expressao alvo = analisarPrimariaSemPosfixo();
    TipoToken op = atual().tipo;
    if(alvo.tipo == Expressao::Tipo::CHAMADA_FUNCAO) {
        ChamadaFuncao chamada;
        chamada.iniciar();
        chamada.nome = alvo.nomeFuncao;
        for(int i = 0; i < alvo.argumentosFuncao->tam; i++) chamada.argumentos.empurrar((*alvo.argumentosFuncao)[i]);
        alvo.argumentosFuncao->liberar();
        delete alvo.argumentosFuncao;
        comando.tipo = Comando::Tipo::CHAMADA_FUNCAO;
        comando.chamadaFuncao = chamada;
        pularPontoVirgula();
        return comando;
    }
    if(!ehTokenReatribuicao(op) || !ehDestinoAtribuicao(alvo)) erro("esperado '=', operador composto, '++', '--' ou chamada de método");
    comando.tipo = Comando::Tipo::EXPRESSAO;
    if(op == TipoToken::IGUAL) {
        pos++;
        comando.expressao = montarAtribuicao(alvo, analisarExpressaoAditiva());
    } else if(op == TipoToken::MAIS_MAIS || op == TipoToken::MENOS_MENOS) {
        pos++;
        comando.expressao = montarIncremento(alvo, op == TipoToken::MAIS_MAIS ? OperadorAritmetico::SOMA : OperadorAritmetico::SUBTRACAO);
    } else {
        if(!ehExpressaoPura(alvo)) erro("operador composto exige destino sem efeito colateral");
        pos++;
        comando.expressao = montarAtribuicao(alvo, montarOperacaoComposta(op, clonarExpressaoPura(alvo)));
    }
    pularPontoVirgula();
    return comando;
}

// true se o comando atual é "nome[i]" ou "nome.campo[i]" seguido de '.': "a.b[i].metodo();" e "a[i].campo = e;". Isso não é atribuição indexada(que só aceita
// '=' ou operador composto depois do ']'): vai pela cadeia.
inline bool Analisador::ehIndexacaoSeguidaDePonto() {
    size_t i = pos;
    if(tokens[i].tipo != TipoToken::IDENTIFICADOR) return false;
    i++;
    if(i < (size_t)tokens.tam && tokens[i].tipo == TipoToken::PONTO) i += 2;
    if(i >= (size_t)tokens.tam || tokens[i].tipo != TipoToken::ABRE_COLCHETE) return false;
    int profundidade = 0;
    for(; i < (size_t)tokens.tam; i++) {
        if(tokens[i].tipo == TipoToken::ABRE_COLCHETE) profundidade++;
        else if(tokens[i].tipo == TipoToken::FECHA_COLCHETE && --profundidade == 0) break;
    }
    return i + 1 < (size_t)tokens.tam && (tokens[i + 1].tipo == TipoToken::PONTO || tokens[i + 1].tipo == TipoToken::ABRE_COLCHETE);
}

inline void Analisador::analisarBloco(Vetor<Comando>& corpo) {
    if(verificar(TipoToken::ABRE_CHAVE)) {
        pos++;
        while(!verificar(TipoToken::FECHA_CHAVE) && !verificar(TipoToken::FIM_ARQUIVO)) {
            analisarComandoSeguro(corpo);
        }
        consumir(TipoToken::FECHA_CHAVE, "esperado '}' para fechar bloco");
    } else {
        corpo.empurrar(analisarComando());
    }
}