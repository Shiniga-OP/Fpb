// util/analise/analise_comandos.h
#pragma once
#include "../analisador.h"

// analisa um comando dentro do corpo de uma função: declaração de
// variável(int/car*/nulo*), chamada de sistema crua(#chamada_sistema)
// ou chamada de função normal(nome(...)).
inline Comando Analisador::analisarComando() {
    Comando comando;
    size_t inicio = pos;
    bool inicioDeclaracaoNuloPonteiro = verificar(TipoToken::NULO) && tokens[pos + 1].tipo == TipoToken::VEZES;
    if(verificar(TipoToken::FINAL) || ehTokenTipoValor(atual().tipo) || inicioDeclaracaoNuloPonteiro || ehInicioDeclaracaoEspaco()) {
        comando.tipo = Comando::Tipo::DECLARACAO_VARIAVEL;
        comando.declaracaoVariavel = analisarDeclaracaoVariavel();
        return posicionarComando(comando, tokens, inicio, pos);
    }
    if(verificar(TipoToken::CHAMADA_SISTEMA)) {
        comando.tipo = Comando::Tipo::CHAMADA_SISTEMA_CRUA;
        comando.chamadaSistemaCrua = analisarChamadaSistemaCrua();
        return posicionarComando(comando, tokens, inicio, pos);
    }
    if(verificar(TipoToken::SE)) {
        comando.tipo = Comando::Tipo::SE;
        comando.comandoSe = analisarSe();
        return posicionarComando(comando, tokens, inicio, pos);
    }
    if(verificar(TipoToken::ENQUANTO)) {
        comando.tipo = Comando::Tipo::ENQUANTO;
        comando.comandoEnquanto = analisarEnquanto();
        return posicionarComando(comando, tokens, inicio, pos);
    }
    if(verificar(TipoToken::POR)) {
        comando.tipo = Comando::Tipo::POR;
        comando.comandoPor = analisarPor();
        return posicionarComando(comando, tokens, inicio, pos);
    }
    if(verificar(TipoToken::APAGAR)) {
        comando.tipo = Comando::Tipo::APAGAR;
        comando.comandoApagar = analisarApagar();
        return posicionarComando(comando, tokens, inicio, pos);
    }
    if(verificar(TipoToken::ESCREVER_REG)) {
        comando.tipo = Comando::Tipo::EXPRESSAO;
        comando.expressao = analisarPrimariaSemPosfixo();
        if(verificar(TipoToken::PONTO_VIRGULA)) pos++;
        return posicionarComando(comando, tokens, inicio, pos);
    }
    if(verificar(TipoToken::RETORNE)) {
        comando.tipo = Comando::Tipo::RETORNE;
        comando.comandoRetorne = analisarRetorne();
        return posicionarComando(comando, tokens, inicio, pos);
    }
    if(verificar(TipoToken::IDENTIFICADOR) && tokens[pos + 1].tipo == TipoToken::IGUAL && tokens[pos + 2].tipo == TipoToken::CHAMADA_SISTEMA) {
        comando.tipo = Comando::Tipo::CHAMADA_SISTEMA_CRUA;
        comando.chamadaSistemaCrua = analisarChamadaSistemaComDestino();
        return posicionarComando(comando, tokens, inicio, pos);
    }
    if(verificar(TipoToken::IDENTIFICADOR) && ehTokenReatribuicao(tokens[pos + 1].tipo)) {
        comando.tipo = Comando::Tipo::REATRIBUICAO;
        comando.reatribuicao = analisarReatribuicao();
        return posicionarComando(comando, tokens, inicio, pos);
    }
    if(pos + 3 < (size_t)tokens.tam && verificar(TipoToken::IDENTIFICADOR) && tokens[pos + 1].tipo == TipoToken::PONTO && tokens[pos + 2].tipo == TipoToken::IDENTIFICADOR && tokens[pos + 3].tipo == TipoToken::PONTO) {
        comando = analisarComandoCadeia();
        return posicionarComando(comando, tokens, inicio, pos);
    }
    if(ehChamadaMetodo()) {
        comando.tipo = Comando::Tipo::CHAMADA_FUNCAO;
        comando.chamadaFuncao = analisarChamadaMetodo();
        return posicionarComando(comando, tokens, inicio, pos);
    }
    if(ehIndexacaoSeguidaDePonto()) {
        comando = analisarComandoCadeia();
        return posicionarComando(comando, tokens, inicio, pos);
    }
    if(pos + 3 < (size_t)tokens.tam && verificar(TipoToken::IDENTIFICADOR) && tokens[pos + 1].tipo == TipoToken::PONTO && tokens[pos + 2].tipo == TipoToken::IDENTIFICADOR && tokens[pos + 3].tipo == TipoToken::ABRE_COLCHETE) {
        comando.tipo = Comando::Tipo::ATRIBUICAO_INDEXADA;
        comando.atribuicaoIndexada = analisarAtribuicaoIndexada();
        return posicionarComando(comando, tokens, inicio, pos);
    }
    if(verificar(TipoToken::IDENTIFICADOR) && tokens[pos + 1].tipo == TipoToken::PONTO) {
        comando.tipo = Comando::Tipo::ATRIBUICAO_CAMPO;
        comando.atribuicaoCampo = analisarAtribuicaoCampo();
        return posicionarComando(comando, tokens, inicio, pos);
    }
    if(verificar(TipoToken::IDENTIFICADOR) && tokens[pos + 1].tipo == TipoToken::ABRE_COLCHETE) {
        comando.tipo = Comando::Tipo::ATRIBUICAO_INDEXADA;
        comando.atribuicaoIndexada = analisarAtribuicaoIndexada();
        return posicionarComando(comando, tokens, inicio, pos);
    }
    comando.tipo = Comando::Tipo::CHAMADA_FUNCAO;
    comando.chamadaFuncao = analisarChamadaFuncao();
    return posicionarComando(comando, tokens, inicio, pos);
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
        if(verificar(TipoToken::PONTO_VIRGULA)) consumir(TipoToken::PONTO_VIRGULA, "esperado ';' após chamada de método");
        return comando;
    }
    if(!ehTokenReatribuicao(op) || !ehDestinoAtribuicao(alvo)) erro("esperado '=', operador composto, '++', '--' ou chamada de método");
    comando.tipo = Comando::Tipo::EXPRESSAO;
    if(op == TipoToken::IGUAL) {
        pos++;
        Expressao e;
        e.tipo = Expressao::Tipo::ATRIBUICAO;
        e.valor = nullptr;
        e.esquerda = new Expressao(alvo);
        e.direita = new Expressao(analisarExpressaoAditiva());
        comando.expressao = e;
    } else if(op == TipoToken::MAIS_MAIS || op == TipoToken::MENOS_MENOS) {
        pos++;
        comando.expressao = montarIncremento(alvo, op == TipoToken::MAIS_MAIS ? OperadorAritmetico::SOMA : OperadorAritmetico::SUBTRACAO);
    } else {
        if(!ehExpressaoPura(alvo)) erro("operador composto exige destino sem efeito colateral");
        pos++;
        Expressao e;
        e.tipo = Expressao::Tipo::ATRIBUICAO;
        e.valor = nullptr;
        e.esquerda = new Expressao(alvo);
        e.direita = new Expressao(montarOperacaoComposta(op, clonarExpressaoPura(alvo)));
        comando.expressao = e;
    }
    if(verificar(TipoToken::PONTO_VIRGULA)) consumir(TipoToken::PONTO_VIRGULA, "esperado ';' após o comando");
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