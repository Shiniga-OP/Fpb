// compilador/analise/analise_primarias.h
#pragma once
#include "analisador.h"

// "#ler_reg<NOME>" ou "#escrever_reg<NOME, valor>".
inline Expressao Analisador::analisarRegistradorSistema() {
    // O valor é lido sem ternário pois o '>' que fecha seria tomado como comparação: use parênteses se precisar
    bool escrever = verificar(TipoToken::ESCREVER_REG);
    pos++;
    consumir(TipoToken::MENOR, "esperado '<' após a diretiva de registrador");
    const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado nome do registrador");
    Expressao e;
    e.tipo = Expressao::Tipo::REGISTRADOR_SISTEMA;
    e.valor = nome.valor;
    e.esquerda = nullptr;
    e.direita = nullptr;
    if(escrever) {
        consumir(TipoToken::VIRGULA, "esperado ',' e o valor em '#escrever_reg'");
        e.esquerda = new Expressao(analisarExpressaoSemTernario());
    }
    consumir(TipoToken::MAIOR, "esperado '>' para fechar a diretiva de registrador");
    return e;
}

// "{ a, b, c }": lista de elementos(itens podem ser outras listas).
inline Expressao Analisador::analisarLista() {
    pos++;
    Expressao e = montarComArgumentos(Expressao::Tipo::LISTA, "");
    while(!verificar(TipoToken::FECHA_CHAVE)) {
        e.argumentosFuncao.push_back(analisarExpressaoAditiva());
        if(verificar(TipoToken::VIRGULA)) pos++;
    }
    consumir(TipoToken::FECHA_CHAVE, "esperado '}' para fechar a lista");
    return e;
}

// "novo Nome(args)" ou "novo Nome": objeto no heap. O GeradorIR aloca e chama o construtor.
inline Expressao Analisador::analisarNovo() {
    pos++;
    const Token& nomeClasse = consumir(TipoToken::IDENTIFICADOR, "esperado nome da classe após 'novo'");
    if(verificar(TipoToken::MENOR)) erro("tipos genéricos (Nome<tipo>) ainda não são suportados");
    Expressao e = montarComArgumentos(Expressao::Tipo::NOVO, nomeClasse.valor.c_str());
    if(verificar(TipoToken::ABRE_PARENTESE)) {
        pos++;
        analisarArgumentos(e.argumentosFuncao);
    }
    return continuarCadeia(e);
}

// "@(expr)": o valor de expr é tratado como endereço. "@nome": endereço da variável "nome". "@nome.campo": endereço do campo.
inline Expressao Analisador::analisarEndereco() {
    pos++;
    Expressao e;
    e.tipo = Expressao::Tipo::ENDERECO;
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
            Expressao acesso = montarAcessoCampo(nome.valor.c_str(), campo.valor.c_str());
            // "@a.b.c": cada ".campo" seguinte embrulha o acesso anterior(chamada de método não entra: "@a.m()" não tem endereço)
            while(verificar(TipoToken::PONTO) && tipoEm(1) == TipoToken::IDENTIFICADOR && tipoEm(2) != TipoToken::ABRE_PARENTESE) {
                pos++;
                const Token& proximo = consumir(TipoToken::IDENTIFICADOR, "esperado nome do campo após '.'");
                Expressao embrulho;
                embrulho.tipo = Expressao::Tipo::ACESSO_CAMPO;
                embrulho.valor = proximo.valor;
                embrulho.esquerda = new Expressao(acesso);
                embrulho.direita = nullptr;
                acesso = embrulho;
            }
            e.esquerda = new Expressao(analisarIndices(acesso));
        } else if(verificar(TipoToken::ABRE_COLCHETE)) {
            // "@nome[i]": endereço do elemento
            e.esquerda = new Expressao(analisarIndices(montarIdentificador(nome.valor.c_str())));
        } else {
            e.esquerda = new Expressao(montarIdentificador(nome.valor.c_str()));
        }
    }
    return e;
}

// "++x" / "--x" pré-fixo: devolve o valor NOVO, ou seja, "x = x + 1".
inline Expressao Analisador::analisarIncrementoPrefixo() {
    bool soma = verificar(TipoToken::MAIS_MAIS);
    pos++;
    Expressao alvo = analisarPrimariaSemPosfixo();
    if(!ehDestinoAtribuicao(alvo)) erro("'++'/'--' só vale em variável, campo ou posição de array");
    return montarIncremento(alvo, soma ? OperadorAritmetico::SOMA : OperadorAritmetico::SUBTRACAO);
}

// "~x" vira "x ^ -1" (-1 tem todos os bits em 1): sem nó novo na AST nem instrução nova no IR.
inline Expressao Analisador::analisarComplemento() {
    pos++;
    return montarBinaria(OperadorAritmetico::XOU, analisarExpressaoPrimaria(), montarNumeroLiteral("-1"));
}

// "-1", "-2.5".
inline Expressao Analisador::analisarNumeroNegativo() {
    pos++; // consome '-'
    const Token& t = tokens[pos++];
    std::string valorNegativo = std::string("-") + t.valor;
    return montarLiteral(t.tipo == TipoToken::DECIMAL ? Expressao::Tipo::DECIMAL_LITERAL : Expressao::Tipo::NUMERO_LITERAL, valorNegativo.c_str());
}

// "-x" vira "0 - x": sem nó novo na AST nem instrução nova no IR.
inline Expressao Analisador::analisarMenosUnario() {
    pos++;
    return montarBinaria(OperadorAritmetico::SUBTRACAO, montarNumeroLiteral("0"), analisarExpressaoPrimaria());
}

// "!x" como valor vira "x == 0 ? 1 : 0". Dentro de condição, quem trata o "!" é analisarCondicaoBase.
inline Expressao Analisador::analisarNegacao() {
    pos++;
    Expressao e;
    e.tipo = Expressao::Tipo::TERNARIA;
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
        e.chamadaSistema = new ChamadaSistemaCrua(analisarNucleoChamadaSistema());
        return e;
    }
    if(verificar(TipoToken::ARROBA)) return analisarEndereco();
    if(verificar(TipoToken::MAIS_MAIS) || verificar(TipoToken::MENOS_MENOS)) return analisarIncrementoPrefixo();
    if(verificar(TipoToken::TIL)) return analisarComplemento();
    if(verificar(TipoToken::MENOS) && (tipoEm(1) == TipoToken::NUMERO || tipoEm(1) == TipoToken::DECIMAL)) return analisarNumeroNegativo();
    if(verificar(TipoToken::MENOS)) return analisarMenosUnario();
    if(verificar(TipoToken::EXCLAMACAO)) return analisarNegacao();
    if(verificar(TipoToken::NULO)) {
        pos++;
        return montarNumeroLiteral("0");
    }
    int posFechaConversao = 2;
    while(tipoEm(posFechaConversao) == TipoToken::VEZES) posFechaConversao++;
    bool ehConversaoEspaco = tipoEm(1) == TipoToken::IDENTIFICADOR && posFechaConversao > 2 && tipoEm(posFechaConversao) == TipoToken::FECHA_PARENTESE;
    if(verificar(TipoToken::ABRE_PARENTESE) && (ehTokenTipoValor(tipoEm(1)) || tipoEm(1) == TipoToken::NULO || ehConversaoEspaco)) {
        return analisarConversao();
    }
    if(verificar(TipoToken::ABRE_PARENTESE)) {
        return analisarExpressaoParentesizada();
    }
    if(verificar(TipoToken::IDENTIFICADOR) && atual().valor == "bytes" && tipoEm(1) == TipoToken::ABRE_PARENTESE) {
        return analisarBytes();
    }
    if(verificar(TipoToken::TEXTO)) return montarLiteral(Expressao::Tipo::TEXTO_LITERAL, tokens[pos++].valor.c_str());
    if(verificar(TipoToken::NUMERO)) return montarLiteral(Expressao::Tipo::NUMERO_LITERAL, tokens[pos++].valor.c_str());
    if(verificar(TipoToken::DECIMAL)) return montarLiteral(Expressao::Tipo::DECIMAL_LITERAL, tokens[pos++].valor.c_str());
    if(ehChamadaMetodo()) {
        return continuarCadeia(analisarChamadaMetodoComoExpressao());
    }
    if(verificar(TipoToken::IDENTIFICADOR) && tipoEm(1) == TipoToken::PONTO) {
        const Token& nome = tokens[pos++];
        pos++; // consome '.'
        const Token& campo = consumir(TipoToken::IDENTIFICADOR, "esperado nome do campo após '.'");
        return continuarCadeia(analisarIndices(montarAcessoCampo(nome.valor.c_str(), campo.valor.c_str())));
    }
    if(verificar(TipoToken::IDENTIFICADOR) && tipoEm(1) == TipoToken::ABRE_PARENTESE) {
        return continuarCadeia(analisarChamadaFuncaoComoExpressao());
    }
    if(verificar(TipoToken::IDENTIFICADOR) && tipoEm(1) == TipoToken::ABRE_COLCHETE) {
        return continuarCadeia(analisarIndexacao());
    }
    if(verificar(TipoToken::IDENTIFICADOR)) {
        return montarIdentificador(tokens[pos++].valor.c_str());
    }
    erro("esperado expressão (texto, identificador, número ou chamada de função)");
}

// "base.campo", "base.campo[i]" e "base.metodo(args)" encadeados sobre qualquer expressão (a.b.c, a.b.dados[i], a.b.metodo()).
// Método sobre expressão vira CHAMADA_FUNCAO de nome ".metodo" com o receptor em argumentosFuncao[0].
inline Expressao Analisador::continuarCadeia(Expressao base) {
    // "f()[i]" e "a.m()[i]": índices logo depois da primária, antes de qualquer ".membro"
    base = analisarIndices(base);
    while(verificar(TipoToken::PONTO) && tipoEm(1) == TipoToken::IDENTIFICADOR) {
        pos++;
        const Token& membro = consumir(TipoToken::IDENTIFICADOR, "esperado nome do campo ou método após '.'");
        Expressao e;
        if(verificar(TipoToken::ABRE_PARENTESE)) {
            e = montarComArgumentos(Expressao::Tipo::CHAMADA_FUNCAO, ("." + membro.valor).c_str());
            e.argumentosFuncao.push_back(base);
            pos++;
            analisarArgumentos(e.argumentosFuncao);
        } else {
            e.tipo = Expressao::Tipo::ACESSO_CAMPO;
            e.valor = membro.valor;
            e.esquerda = new Expressao(base);
            e.direita = nullptr;
        }
        base = analisarIndices(e);
    }
    return base;
}

// "[i]", "[i][j]"...: cada par de colchetes que vem agora vira uma INDEXACAO sobre "base".
inline Expressao Analisador::analisarIndices(Expressao base) {
    if(base.tipo == Expressao::Tipo::IDENTIFICADOR && verificar(TipoToken::ABRE_COLCHETE)) {
        const DeclaracaoRegistrada* vista = declaracaoVisivel(base.valor, pos);
        if(vista && vista->dimensoes.size() > 1) {
            std::vector<int> dimensoes = vista->dimensoes;
            return analisarIndicesMulti(base, dimensoes);
        }
    }
    while(verificar(TipoToken::ABRE_COLCHETE)) {
        pos++;
        Expressao indice = analisarExpressaoAditiva();
        consumir(TipoToken::FECHA_COLCHETE, "esperado ']' apos indice");
        base = montarIndexacao(base, indice);
    }
    return base;
}

// "m[i][j]" de um array declarado "T[N][M]" vira "m[i * M + j]"(com 3 dimensões: "(i * D1 + j) * D2 + k"). Os índices vêm todos juntos: não existe "linha" solta como ponteiro.
inline Expressao Analisador::analisarIndicesMulti(Expressao base, const std::vector<int>& dimensoes) {
    Expressao linear;
    for(size_t k = 0; k < dimensoes.size(); k++) {
        consumir(TipoToken::ABRE_COLCHETE, "array multidimensional precisa de um índice por dimensão: 'm[i][j]'");
        Expressao indice = analisarExpressaoAditiva();
        consumir(TipoToken::FECHA_COLCHETE, "esperado ']' apos indice");
        if(k == 0) {
            linear = indice;
        } else {
            Expressao tamanho = montarNumeroLiteral(std::to_string(dimensoes[k]).c_str());
            linear = montarBinaria(OperadorAritmetico::SOMA, montarBinaria(OperadorAritmetico::MULTIPLICACAO, linear, tamanho), indice);
        }
    }
    return montarIndexacao(base, linear);
}

// analisa "nome[indice]" como expressao de leitura(ex: "int b = txt[i];"
// ou "se(txt[i] == 0)"). "esquerda" guarda o ponteiro(identificador),
// "direita" guarda a expressao de indice.
inline Expressao Analisador::analisarIndexacao() {
    const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado nome do ponteiro");
    return analisarIndices(montarIdentificador(nome.valor.c_str()));
}

// monta "nome.campo" como expressao: "esquerda" guarda a variavel(identificador), "valor" guarda o nome do campo.
inline Expressao Analisador::montarAcessoCampo(const char* nome, const char* campo) {
    Expressao e;
    e.tipo = Expressao::Tipo::ACESSO_CAMPO;
    e.valor = campo;
    e.esquerda = new Expressao(montarIdentificador(nome));
    e.direita = nullptr;
    return e;
}