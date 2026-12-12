// compilador/analise/analise_declaracoes.h
#pragma once
#include "analisador.h"
#include <algorithm>

// lê "v1, v2, ... }" de uma lista de inicialização(o '{' já foi consumido por quem chama) e marca temLista.
inline void Analisador::analisarListaInicial(DeclaracaoVariavel& decl) {
    while(!verificar(TipoToken::FECHA_CHAVE)) {
        decl.listaInicial.push_back(analisarExpressaoAditiva());
        if(verificar(TipoToken::VIRGULA)) pos++;
    }
    consumir(TipoToken::FECHA_CHAVE, "esperado '}' para fechar a lista de inicialização");
    decl.temLista = true;
}

// guarda o nome e o tamanho(-1 se não for array) de cada variável declarada, pro "por(T x : nome)" saber o tamanho de um array do próprio escopo.
inline DeclaracaoVariavel Analisador::analisarDeclaracaoVariavel(bool global) {
    size_t inicio = pos;
    DeclaracaoVariavel decl = analisarDeclaracaoVariavelBase(global);
    declaracoesVistas.push_back({decl.nome, decl.ehArray ? decl.tamArray : -1, inicio});
    return decl;
}

// tamanho do array "nome" visível em "posUso"(a declaração mais recente cujo escopo ainda não fechou), ou -1 se "nome" não é array ali.
// Uma declaração sai de vista quando aparece um '}' sem '{' correspondente entre ela e o uso.
inline int Analisador::tamanhoDeArrayVisivel(const std::string& nome, size_t posUso) {
    for(size_t k = declaracoesVistas.size(); k > 0; k--) {
        const DeclaracaoRegistrada& vista = declaracoesVistas[k - 1];
        if(vista.nome != nome) continue;
        int profundidade = 0;
        bool visivel = true;
        for(size_t j = vista.pos; j < posUso && j < tokens.size(); j++) {
            if(tokens[j].tipo == TipoToken::ABRE_CHAVE) {
                profundidade++;
            } else if(tokens[j].tipo == TipoToken::FECHA_CHAVE && --profundidade < 0) {
                visivel = false;
                break;
            }
        }
        if(visivel) return vista.tamArray;
    }
    return -1;
}

// analisa: int nome = expressao; ou car nome = expressao;(caractere) ou car* nome = expressao;(ponteiro de texto)
inline DeclaracaoVariavel Analisador::analisarDeclaracaoVariavelBase(bool global) {
    DeclaracaoVariavel decl;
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
        decl.nomeEspaco = atual().valor;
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
        else tamArray = atoi(consumir(TipoToken::NUMERO, "esperado tamanho do array").valor.c_str());
        consumir(TipoToken::FECHA_COLCHETE, "esperado ']' após tamanho do array");
        ehArray = true;
    }
    const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado nome da variável");
    decl.nome = nome.valor;
    if(decl.ehFinal) {
        // "estatico final T[] x = { ... };": tabela constante. Os elementos são lidos em tempo de compilação por funções 'final'(ver reescreverFinais)
        if(ehArray) {
            if(!global) erro("'final' em array só vale como 'estatico' global");
        } else if(decl.tipo == TipoVariavel::ESPACO || decl.tipo == TipoVariavel::ESPACO_PONTEIRO) {
            erro("'final' só vale para tipos de valor e ponteiros de valor");
        }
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
            if(tamanhoInferido) decl.tamArray = decl.listaInicial.size();
            else if((int)decl.listaInicial.size() > tamArray) erro("a lista de inicialização tem mais valores que o tamanho do array");
        } else if(tamanhoInferido) {
            erro("array sem tamanho precisa de lista de inicialização: 'tipo[] nome = { ... }'");
        } else if(decl.ehFinal) {
            erro("array 'final' precisa de lista de inicialização: 'estatico final tipo[] nome = { ... }'");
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
            decl.listaInicial.push_back(analisarExpressaoAditiva());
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
// "Nome.A" vale em qualquer arquivo: quem troca é o Preprocessador. Enum dentro de #espaco/#classe(substituirNomes = false) não troca nomes soltos: só "Espaco.Nome.A", e "Nome.A" dentro do próprio espaço.
// O próprio nome do enum("Nome c", "Nome* c", "Nome[3] v", parâmetros, retornos) vira o token 'int': o enum é só um apelido de int pro resto do compilador.
inline void Analisador::analisarEnum(bool substituirNomes) {
    pos++;
    std::string nomeEnum;
    if(verificar(TipoToken::IDENTIFICADOR)) {
        nomeEnum = atual().valor;
        pos++;
    }
    consumir(TipoToken::ABRE_CHAVE, "esperado '{' depois de 'enum'");
    std::vector<std::string> nomes;
    std::vector<long> valores;
    long proximo = 0;
    while(!verificar(TipoToken::FECHA_CHAVE) && !verificar(TipoToken::FIM_ARQUIVO)) {
        const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado o nome da constante do enum");
        if(std::find(nomes.begin(), nomes.end(), nome.valor) != nomes.end()) {
            pos--;
            erro("constante repetida no enum");
        }
        if(verificar(TipoToken::IGUAL)) {
            pos++;
            proximo = strtol(consumir(TipoToken::NUMERO, "esperado um número depois de '=' no enum").valor.c_str(), nullptr, 0);
        }
        nomes.push_back(nome.valor);
        valores.push_back(proximo);
        proximo++;
        if(verificar(TipoToken::VIRGULA)) pos++;
    }
    consumir(TipoToken::FECHA_CHAVE, "esperado '}' para fechar o enum");
    pularPontoVirgula();
    if(!nomeEnum.empty()) {
        int profundidade = 0;
        for(int i = (int)pos; i < (int)tokens.size(); i++) {
            Token& t = tokens[i];
            if(t.tipo == TipoToken::ABRE_CHAVE) {
                profundidade++;
            } else if(t.tipo == TipoToken::FECHA_CHAVE) {
                if(profundidade == 0 && substituirNomes == false) break; // enum aninhado: a troca acaba no '}' que fecha o #espaco/#classe dele
                profundidade--;
            }
            if(t.tipo != TipoToken::IDENTIFICADOR || t.valor != nomeEnum) continue;
            if(i > 0 && tokens[i - 1].tipo == TipoToken::ENUM) continue; // "enum Nome": é a declaração de outro enum, não um uso do tipo
            if(i > 0 && tokens[i - 1].tipo == TipoToken::PONTO) continue; // "x.Nome" é campo, não o tipo
            if(i + 1 < (int)tokens.size() && tokens[i + 1].tipo == TipoToken::PONTO) continue; // "Nome.A" quem troca é o Preprocessador
            t.tipo = TipoToken::INT;
            t.valor = "int";
        }
    }
    if(substituirNomes == false) return; // dentro de #espaco/#classe: só o Preprocessador troca, e só a forma qualificada("Espaco.Enum.A" ou "Enum.A" dentro do espaço)
    for(int i = (int)pos; i < (int)tokens.size(); i++) {
        Token& t = tokens[i];
        if(t.tipo != TipoToken::IDENTIFICADOR) continue;
        if(i > 0 && tokens[i - 1].tipo == TipoToken::PONTO) continue; // "x.NOME" é campo, não a constante
        auto achado = std::find(nomes.begin(), nomes.end(), t.valor);
        if(achado == nomes.end()) continue;
        t.valor = std::to_string(valores[achado - nomes.begin()]);
        t.tipo = TipoToken::NUMERO;
    }
}