// util/analise/analise_primarias.h
#pragma once
#include "../analisador.h"

// "#ler_reg<NOME>" ou "#escrever_reg<NOME, valor>".
inline Expressao Analisador::analisarRegistradorSistema() {
    // "#ler_reg<NOME>" ou "#escrever_reg<NOME, valor>". O valor é lido sem ternário pois o '>' que fecha seria tomado como comparação: use parênteses se precisar
    bool escrever = verificar(TipoToken::ESCREVER_REG);
    pos++;
    consumir(TipoToken::MENOR, "esperado '<' após a diretiva de registrador");
    const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado nome do registrador");
    Expressao e;
    e.tipo = Expressao::Tipo::REGISTRADOR_SISTEMA;
    e.valor = strdup(nome.valor);
    e.esquerda = nullptr;
    e.direita = nullptr;
    if(escrever) {
        consumir(TipoToken::VIRGULA, "esperado ',' e o valor em '#escrever_reg'");
        e.esquerda = new Expressao(analisarExpressaoSemTernario());
    }
    consumir(TipoToken::MAIOR, "esperado '>' para fechar a diretiva de registrador");
    return e;
}

// "{ a, b, c }".
inline Expressao Analisador::analisarLista() {
    // "{ a, b, c }": lista de elementos(itens podem ser outras listas)
    pos++;
    Expressao e;
    e.tipo = Expressao::Tipo::LISTA;
    e.valor = nullptr;
    e.nomeFuncao = nullptr;
    e.argumentosFuncao = new Vetor<Expressao>();
    e.argumentosFuncao->iniciar();
    while(!verificar(TipoToken::FECHA_CHAVE)) {
        e.argumentosFuncao->empurrar(analisarExpressaoAditiva());
        if(verificar(TipoToken::VIRGULA)) pos++;
    }
    consumir(TipoToken::FECHA_CHAVE, "esperado '}' para fechar a lista");
    return e;
}

// "novo Nome(args)".
inline Expressao Analisador::analisarNovo() {
    // "novo Nome(args)" ou "novo Nome": objeto no heap. O GeradorIR aloca e chama o construtor.
    pos++;
    const Token& nomeClasse = consumir(TipoToken::IDENTIFICADOR, "esperado nome da classe após 'novo'");
    if(verificar(TipoToken::MENOR)) erro("tipos genéricos (Nome<tipo>) ainda não são suportados");
    Expressao e;
    e.tipo = Expressao::Tipo::NOVO;
    e.valor = nullptr;
    e.nomeFuncao = strdup(nomeClasse.valor);
    e.argumentosFuncao = new Vetor<Expressao>();
    e.argumentosFuncao->iniciar();
    if(verificar(TipoToken::ABRE_PARENTESE)) {
        pos++;
        analisarArgumentos(*e.argumentosFuncao);
    }
    return continuarCadeia(e);
}

// "@(expr)", "@nome" e "@nome.campo".
inline Expressao Analisador::analisarEndereco() {
    // "@(expr)": o valor de expr é tratado como endereço. "@nome": endereço da variável "nome".
    pos++;
    Expressao e;
    e.tipo = Expressao::Tipo::ENDERECO;
    e.valor = nullptr;
    e.direita = nullptr;
    if(verificar(TipoToken::ABRE_PARENTESE)) {
        e.enderecoDeValor = true;
        e.esquerda = new Expressao(analisarExpressaoParentesizada());
    } else {
        e.enderecoDeValor = false;
        const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado nome da variável ou '(' após '@'");
        if(verificar(TipoToken::PONTO)) {
            pos++; // consome '.'
            const Token& campo = consumir(TipoToken::IDENTIFICADOR, "esperado nome do campo após '.'");
            e.esquerda = new Expressao(montarAcessoCampo(nome.valor, campo.valor));
        } else {
            Expressao variavel;
            variavel.tipo = Expressao::Tipo::IDENTIFICADOR;
            variavel.valor = strdup(nome.valor);
            e.esquerda = new Expressao(variavel);
        }
    }
    return e;
}

// "++x" e "--x".
inline Expressao Analisador::analisarIncrementoPrefixo() {
    // "++x" / "--x" pré-fixo: devolve o valor NOVO, ou seja, "x = x + 1".
    bool soma = verificar(TipoToken::MAIS_MAIS);
    pos++;
    Expressao alvo = analisarPrimariaSemPosfixo();
    if(!ehDestinoAtribuicao(alvo)) erro("'++'/'--' só vale em variável, campo ou posição de array");
    return montarIncremento(alvo, soma ? OperadorAritmetico::SOMA : OperadorAritmetico::SUBTRACAO);
}

// "~x".
inline Expressao Analisador::analisarComplemento() {
    // "~x" vira "x ^ -1" (-1 tem todos os bits em 1): sem nó novo na AST nem instrução nova no IR.
    pos++;
    Expressao menosUm;
    menosUm.tipo = Expressao::Tipo::NUMERO_LITERAL;
    menosUm.valor = strdup("-1");
    Expressao e;
    e.tipo = Expressao::Tipo::BINARIA;
    e.valor = nullptr;
    e.operadorAritmetico = OperadorAritmetico::XOU;
    e.esquerda = new Expressao(analisarExpressaoPrimaria());
    e.direita = new Expressao(menosUm);
    return e;
}

// "-1", "-2.5".
inline Expressao Analisador::analisarNumeroNegativo() {
    pos++; // consome '-'
    const Token& t = tokens[pos++];
    Expressao e;
    e.tipo = (t.tipo == TipoToken::DECIMAL) ? Expressao::Tipo::DECIMAL_LITERAL : Expressao::Tipo::NUMERO_LITERAL;
    std::string valorNegativo = std::string("-") + t.valor;
    e.valor = strdup(valorNegativo.c_str());
    return e;
}

// "-x".
inline Expressao Analisador::analisarMenosUnario() {
    // "-x" vira "0 - x": sem nó novo na AST nem instrução nova no IR
    pos++;
    Expressao e;
    e.tipo = Expressao::Tipo::BINARIA;
    e.valor = nullptr;
    e.operadorAritmetico = OperadorAritmetico::SUBTRACAO;
    e.esquerda = new Expressao(montarNumeroLiteral("0"));
    e.direita = new Expressao(analisarExpressaoPrimaria());
    return e;
}

// "!x" como valor.
inline Expressao Analisador::analisarNegacao() {
    // "!x" como valor vira "x == 0 ? 1 : 0". Dentro de condição, quem trata o "!" é analisarCondicaoBase.
    pos++;
    Expressao e;
    e.tipo = Expressao::Tipo::TERNARIA;
    e.valor = nullptr;
    e.condicaoTernaria = new Condicao();
    e.condicaoTernaria->tipo = Condicao::Tipo::COMPARACAO;
    e.condicaoTernaria->esquerda = analisarExpressaoPrimaria();
    e.condicaoTernaria->operador = OperadorComparacao::IGUAL;
    e.condicaoTernaria->direita = montarNumeroLiteral("0");
    e.esquerda = new Expressao(montarNumeroLiteral("1"));
    e.direita = new Expressao(montarNumeroLiteral("0"));
    return e;
}

inline Expressao Analisador::analisarPrimariaSemPosfixo() {
    if(verificar(TipoToken::LER_REG) || verificar(TipoToken::ESCREVER_REG)) return analisarRegistradorSistema();
    if(verificar(TipoToken::ABRE_CHAVE)) return analisarLista();
    if(verificar(TipoToken::NOVO)) return analisarNovo();
    if(verificar(TipoToken::CHAMADA_SISTEMA)) {
        Expressao e;
        e.tipo = Expressao::Tipo::CHAMADA_SISTEMA;
        e.valor = nullptr;
        e.chamadaSistema = new ChamadaSistemaCrua(analisarNucleoChamadaSistema());
        return e;
    }
    if(verificar(TipoToken::ARROBA)) return analisarEndereco();
    if(verificar(TipoToken::MAIS_MAIS) || verificar(TipoToken::MENOS_MENOS)) return analisarIncrementoPrefixo();
    if(verificar(TipoToken::TIL)) return analisarComplemento();
    if(verificar(TipoToken::MENOS) && (tokens[pos + 1].tipo == TipoToken::NUMERO || tokens[pos + 1].tipo == TipoToken::DECIMAL)) return analisarNumeroNegativo();
    if(verificar(TipoToken::MENOS)) return analisarMenosUnario();
    if(verificar(TipoToken::EXCLAMACAO)) return analisarNegacao();
    if(verificar(TipoToken::NULO)) {
        pos++;
        Expressao e;
        e.tipo = Expressao::Tipo::NUMERO_LITERAL;
        e.valor = strdup("0");
        return e;
    }
    bool ehConversaoEspaco = pos + 3 < tokens.tam && tokens[pos + 1].tipo == TipoToken::IDENTIFICADOR && tokens[pos + 2].tipo == TipoToken::VEZES && tokens[pos + 3].tipo == TipoToken::FECHA_PARENTESE;
    if(verificar(TipoToken::ABRE_PARENTESE) && (ehTokenTipoValor(tokens[pos + 1].tipo) || tokens[pos + 1].tipo == TipoToken::NULO || ehConversaoEspaco)) {
        return analisarConversao();
    }
    if(verificar(TipoToken::ABRE_PARENTESE)) {
        return analisarExpressaoParentesizada();
    }
    if(verificar(TipoToken::IDENTIFICADOR) && strcmp(atual().valor, "bytes") == 0 && tokens[pos + 1].tipo == TipoToken::ABRE_PARENTESE) {
        return analisarBytes();
    }
    if(verificar(TipoToken::TEXTO)) {
        const Token& t = tokens[pos++];
        Expressao e;
        e.tipo = Expressao::Tipo::TEXTO_LITERAL;
        e.valor = strdup(t.valor);
        return e;
    }
    if(verificar(TipoToken::NUMERO)) {
        const Token& t = tokens[pos++];
        Expressao e;
        e.tipo = Expressao::Tipo::NUMERO_LITERAL;
        e.valor = strdup(t.valor);
        return e;
    }
    if(verificar(TipoToken::DECIMAL)) {
        const Token& t = tokens[pos++];
        Expressao e;
        e.tipo = Expressao::Tipo::DECIMAL_LITERAL;
        e.valor = strdup(t.valor);
        return e;
    }
    if(ehChamadaMetodo()) {
        return continuarCadeia(analisarChamadaMetodoComoExpressao());
    }
    if(verificar(TipoToken::IDENTIFICADOR) && tokens[pos + 1].tipo == TipoToken::PONTO) {
        const Token& nome = tokens[pos++];
        pos++; // consome '.'
        const Token& campo = consumir(TipoToken::IDENTIFICADOR, "esperado nome do campo após '.'");
        Expressao resultado = montarAcessoCampo(nome.valor, campo.valor);
        while(verificar(TipoToken::ABRE_COLCHETE)) {
            pos++;
            Expressao indice = analisarExpressaoAditiva();
            consumir(TipoToken::FECHA_COLCHETE, "esperado ']' apos indice");
            Expressao e;
            e.tipo = Expressao::Tipo::INDEXACAO;
            e.valor = nullptr;
            e.esquerda = new Expressao(resultado);
            e.direita = new Expressao(indice);
            resultado = e;
        }
        return continuarCadeia(resultado);
    }
    if(verificar(TipoToken::IDENTIFICADOR) && tokens[pos + 1].tipo == TipoToken::ABRE_PARENTESE) {
        return analisarChamadaFuncaoComoExpressao();
    }
    if(verificar(TipoToken::IDENTIFICADOR) && tokens[pos + 1].tipo == TipoToken::ABRE_COLCHETE) {
        return continuarCadeia(analisarIndexacao());
    }
    if(verificar(TipoToken::IDENTIFICADOR)) {
        const Token& t = tokens[pos++];
        Expressao e;
        e.tipo = Expressao::Tipo::IDENTIFICADOR;
        e.valor = strdup(t.valor);
        return e;
    }
    erro("esperado expressão (texto, identificador, número ou chamada de função)");
}

// "base.campo", "base.campo[i]" e "base.metodo(args)" encadeados sobre qualquer expressão (a.b.c, a.b.dados[i], a.b.metodo()).
// Método sobre expressão vira CHAMADA_FUNCAO de nome ".metodo" com o receptor em argumentosFuncao[0].
inline Expressao Analisador::continuarCadeia(Expressao base) {
    while(verificar(TipoToken::PONTO) && tokens[pos + 1].tipo == TipoToken::IDENTIFICADOR) {
        pos++;
        const Token& membro = consumir(TipoToken::IDENTIFICADOR, "esperado nome do campo ou método após '.'");
        Expressao e;
        e.valor = nullptr;
        if(verificar(TipoToken::ABRE_PARENTESE)) {
            e.tipo = Expressao::Tipo::CHAMADA_FUNCAO;
            std::string nome = std::string(".") + membro.valor;
            e.nomeFuncao = strdup(nome.c_str());
            e.argumentosFuncao = new Vetor<Expressao>();
            e.argumentosFuncao->iniciar();
            e.argumentosFuncao->empurrar(base);
            pos++;
            analisarArgumentos(*e.argumentosFuncao);
        } else {
            e.tipo = Expressao::Tipo::ACESSO_CAMPO;
            e.valor = strdup(membro.valor);
            e.esquerda = new Expressao(base);
            e.direita = nullptr;
        }
        base = e;
        while(verificar(TipoToken::ABRE_COLCHETE)) {
            pos++;
            Expressao indice = analisarExpressaoAditiva();
            consumir(TipoToken::FECHA_COLCHETE, "esperado ']' apos indice");
            Expressao indexacao;
            indexacao.tipo = Expressao::Tipo::INDEXACAO;
            indexacao.valor = nullptr;
            indexacao.esquerda = new Expressao(base);
            indexacao.direita = new Expressao(indice);
            base = indexacao;
        }
    }
    return base;
}

// analisa "nome[indice]" como expressao de leitura(ex: "int b = txt[i];"
// ou "se(txt[i] == 0)"). "esquerda" guarda o ponteiro(identificador),
// "direita" guarda a expressao de indice.
inline Expressao Analisador::analisarIndexacao() {
    const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado nome do ponteiro");
    Expressao ponteiro;
    ponteiro.tipo = Expressao::Tipo::IDENTIFICADOR;
    ponteiro.valor = strdup(nome.valor);

    Expressao resultado = ponteiro;
    consumir(TipoToken::ABRE_COLCHETE, "esperado '[' apos nome do ponteiro");
    while(true) {
        Expressao indice = analisarExpressaoAditiva();
        consumir(TipoToken::FECHA_COLCHETE, "esperado ']' apos indice");
        Expressao e;
        e.tipo = Expressao::Tipo::INDEXACAO;
        e.valor = nullptr;
        e.esquerda = new Expressao(resultado);
        e.direita = new Expressao(indice);
        resultado = e;
        if(!verificar(TipoToken::ABRE_COLCHETE)) break;
        pos++;
    }
    return resultado;
}

// monta "nome.campo" como expressao: "esquerda" guarda a variavel(identificador), "valor" guarda o nome do campo.
inline Expressao Analisador::montarAcessoCampo(const char* nome, const char* campo) {
    Expressao base;
    base.tipo = Expressao::Tipo::IDENTIFICADOR;
    base.valor = strdup(nome);
    Expressao e;
    e.tipo = Expressao::Tipo::ACESSO_CAMPO;
    e.valor = strdup(campo);
    e.esquerda = new Expressao(base);
    e.direita = nullptr;
    return e;
}