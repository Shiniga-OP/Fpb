// util/analise/analise_declaracoes.h
#pragma once
#include "../analisador.h"

// lê "v1, v2, ... }" de uma lista de inicialização(o '{' já foi consumido por quem chama) e marca temLista.
inline void Analisador::analisarListaInicial(DeclaracaoVariavel& decl) {
    while(!verificar(TipoToken::FECHA_CHAVE)) {
        decl.listaInicial.empurrar(analisarExpressaoAditiva());
        if(verificar(TipoToken::VIRGULA)) pos++;
    }
    consumir(TipoToken::FECHA_CHAVE, "esperado '}' para fechar a lista de inicialização");
    decl.temLista = true;
}

// analisa: int nome = expressao; ou car nome = expressao;(caractere) ou car* nome = expressao;(ponteiro de texto)
inline DeclaracaoVariavel Analisador::analisarDeclaracaoVariavel(bool global) {
    DeclaracaoVariavel decl;
    decl.iniciar();
    if(verificar(TipoToken::FINAL)) {
        pos++;
        decl.ehFinal = true;
    }
    if(verificar(TipoToken::NULO)) {
        pos++;
        consumir(TipoToken::VEZES, "esperado '*' apos 'nulo' na declaração de variável(nulo sozinho nao e' um tipo de valor valido)");
        decl.tipo = TipoVariavel::NULO_PONTEIRO;
    } else if(verificar(TipoToken::IDENTIFICADOR)) {
        // "Nome nome" = espaço por valor(corpo no frame); "Nome* nome" = ponteiro pra espaço.
        decl.nomeEspaco = strdup(atual().valor);
        pos++;
        if(verificar(TipoToken::VEZES)) {
            pos++;
            decl.tipo = TipoVariavel::ESPACO_PONTEIRO;
        } else {
            decl.tipo = TipoVariavel::ESPACO;
        }
    } else {
        decl.tipo = analisarTipoValor("esperado 'int', 'longo', 'car', 'bool', 'byte' ou 'curto' no início da declaração de variável");
    }
    bool ehArray = false;
    bool tamanhoInferido = false;
    int tamArray = 0;
    if(verificar(TipoToken::ABRE_COLCHETE)) {
        pos++;
        if(verificar(TipoToken::FECHA_COLCHETE)) tamanhoInferido = true;
        else tamArray = atoi(consumir(TipoToken::NUMERO, "esperado tamanho do array").valor);
        consumir(TipoToken::FECHA_COLCHETE, "esperado ']' após tamanho do array");
        ehArray = true;
    }
    const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado nome da variável");
    decl.nome = strdup(nome.valor);
    if(decl.ehFinal) {
        if(ehArray) erro("'final' não vale para array");
        if(decl.tipo == TipoVariavel::ESPACO || decl.tipo == TipoVariavel::ESPACO_PONTEIRO) erro("'final' só vale para tipos de valor e ponteiros de valor");
    }
    if(ehArray) {
        decl.tamArray = tamArray;
        // "car*[N]" é um array de textos(car**); os demais ponteiros não têm array
        TipoVariavel tipoArray = decl.tipo == TipoVariavel::CAR_PONTEIRO ? TipoVariavel::CAR_PONTEIRO2 : ponteiroDoTipo(decl.tipo);
        if(decl.tipo == TipoVariavel::ESPACO) {
            // "estatico Nome[] x = { {...}, ... };": array de espaço por valor, só global. Fica como ponteiro pro primeiro elemento
            if(!global) erro("array de espaço só vale como 'estatico' global");
            tipoArray = TipoVariavel::ESPACO_PONTEIRO;
        }
        if(tipoArray == decl.tipo) erro("array só aceita int, longo, car, car*, bool, byte, curto, flu ou dobro");
        decl.tipo = tipoArray;
        decl.ehArray = true;
        if(verificar(TipoToken::IGUAL)) {
            // "flu[2] x = { 1f, 1f };": cada valor vira uma escrita no elemento; os que faltam ficam zerados
            pos++;
            consumir(TipoToken::ABRE_CHAVE, "array só pode ser inicializado com uma lista: { valor1, valor2, ... }");
            analisarListaInicial(decl);
            if(tamanhoInferido) decl.tamArray = decl.listaInicial.tam;
            else if(decl.listaInicial.tam > tamArray) erro("a lista de inicialização tem mais valores que o tamanho do array");
        } else if(tamanhoInferido) {
            erro("array sem tamanho precisa de lista de inicialização: 'tipo[] nome = { ... }'");
        }
        pularPontoVirgula();
        return decl;
    }
    if(decl.tipo == TipoVariavel::ESPACO) {
        // espaço por valor: "Nome nome;"(campos sem valor) ou "Nome nome = { e1, e2, ... };"
        if(!verificar(TipoToken::IGUAL)) {
            pularPontoVirgula();
            return decl;
        }
        pos++;
        if(!verificar(TipoToken::ABRE_CHAVE)) {
            // "Nome nome = expr;": a expressão fica sozinha em listaInicial(temLista continua false). O GeradorIR chama o construtor "Nome_criar" ou copia, se expr for outro espaço do mesmo tipo.
            decl.listaInicial.empurrar(analisarExpressaoAditiva());
            pularPontoVirgula();
            return decl;
        }
        pos++;
        analisarListaInicial(decl);
        pularPontoVirgula();
        return decl;
    }
    if(decl.tipo == TipoVariavel::ESPACO_PONTEIRO && verificar(TipoToken::IGUAL) && tipoEm(1) == TipoToken::ABRE_CHAVE) {
        pos += 2;
        analisarListaInicial(decl);
        pularPontoVirgula();
        return decl;
    }
    if(decl.tipo == TipoVariavel::ESPACO_PONTEIRO && (verificar(TipoToken::PONTO_VIRGULA) || (verificar(TipoToken::IGUAL) && tipoEm(1) == TipoToken::NULO))) {
        // "Nome* x;" e "Nome* x = nulo;": ponteiro sem valor começa nulo(0)
        if(verificar(TipoToken::IGUAL)) pos += 2;
        pularPontoVirgula();
        decl.valorInicial = montarNumeroLiteral("0");
        return decl;
    }
    if(!decl.ehFinal && verificar(TipoToken::PONTO_VIRGULA)) {
        // "int x;" e "estatico longo x;": variável sem valor começa em zero
        pos++;
        decl.valorInicial = montarNumeroLiteral("0");
        return decl;
    }
    consumir(TipoToken::IGUAL, "esperado '=' após nome da variável ('final' exige valor inicial)");
    if(decl.ehFinal && verificar(TipoToken::CHAMADA_SISTEMA)) erro("'final' não aceita #chamada_sistema: o valor precisa ser constante");
    if(verificar(TipoToken::CHAMADA_SISTEMA)) {
        decl.ehChamadaSistema = true;
        decl.chamadaSistemaInicial = analisarChamadaSistemaCrua();
        return decl; // analisarChamadaSistemaCrua ja consome o ';' final
    }
    decl.valorInicial = analisarExpressaoAditiva();
    pularPontoVirgula();
    return decl;
}

// "enum Nome { A, B = 5, C }": cada nome vira uma constante int(sem '=' vale o anterior + 1, começando em 0). Não cria variável nem slot:
// os usos que vêm depois da declaração, neste arquivo, são trocados direto pelo número. O nome solto("A") só vale neste arquivo(#incluir): pra isso use #macro.
// "Nome.A" vale em qualquer arquivo: quem troca é o Preprocessador.
inline void Analisador::analisarEnum() {
    pos++;
    if(verificar(TipoToken::IDENTIFICADOR)) pos++;
    consumir(TipoToken::ABRE_CHAVE, "esperado '{' depois de 'enum'");
    VetorStr nomes;
    nomes.iniciar();
    Vetor<long> valores;
    valores.iniciar();
    try {
        long proximo = 0;
        while(!verificar(TipoToken::FECHA_CHAVE) && !verificar(TipoToken::FIM_ARQUIVO)) {
            const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado o nome da constante do enum");
            if(nomes.buscar(nome.valor) >= 0) {
                pos--;
                erro("constante repetida no enum");
            }
            if(verificar(TipoToken::IGUAL)) {
                pos++;
                proximo = strtol(consumir(TipoToken::NUMERO, "esperado um número depois de '=' no enum").valor, nullptr, 0);
            }
            nomes.empurrar(nome.valor);
            valores.empurrar(proximo);
            proximo++;
            if(verificar(TipoToken::VIRGULA)) pos++;
        }
        consumir(TipoToken::FECHA_CHAVE, "esperado '}' para fechar o enum");
    } catch(...) {
        nomes.liberar();
        valores.liberar();
        throw;
    }
    pularPontoVirgula();
    for(int i = (int)pos; i < tokens.tam; i++) {
        Token& t = tokens[i];
        if(t.tipo != TipoToken::IDENTIFICADOR) continue;
        if(i > 0 && tokens[i - 1].tipo == TipoToken::PONTO) continue; // "x.NOME" é campo, não a constante
        int k = nomes.buscar(t.valor);
        if(k < 0) continue;
        free(t.valor);
        t.valor = strdup(std::to_string(valores[k]).c_str());
        t.tipo = TipoToken::NUMERO;
    }
    nomes.liberar();
    valores.liberar();
}