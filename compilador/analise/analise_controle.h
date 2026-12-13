// compilador/analise/analise_controle.h
#pragma once
#include "analisador.h"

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
    comandoSe.condicao = analisarCondicao("se");
    consumir(TipoToken::FECHA_PARENTESE, "esperado ')' após condição do 'se'");

    analisarBloco(comandoSe.entao);

    if(verificar(TipoToken::SENAO)) {
        pos++;
        comandoSe.temSenao = true;
        if(verificar(TipoToken::SE)) {
            // "senao se": encadeia como um unico Comando SE dentro do corpo do senao.
            size_t inicioAninhado = pos;
            Comando comandoAninhado;
            comandoAninhado.tipo = Comando::Tipo::SE;
            comandoAninhado.comandoSe = analisarSe();
            comandoSe.senaoCorpo.push_back(posicionarComando(comandoAninhado, tokens, inicioAninhado, pos));
        } else {
            analisarBloco(comandoSe.senaoCorpo);
        }
    }
    return comandoSe;
}

// analisa: enquanto(condicao) BLOCO
inline ComandoEnquanto Analisador::analisarEnquanto() {
    consumir(TipoToken::ENQUANTO, "esperado 'enquanto'");
    consumir(TipoToken::ABRE_PARENTESE, "esperado '(' apos 'enquanto'");

    ComandoEnquanto comandoEnquanto;
    comandoEnquanto.condicao = analisarCondicao("enquanto");
    consumir(TipoToken::FECHA_PARENTESE, "esperado ')' apos condicao do 'enquanto'");

    analisarBloco(comandoEnquanto.corpo);
    return comandoEnquanto;
}

// uma parte do cabeçalho do "por", empurrada em "destino": inicialização (declaração ou
// reatribuição) quando ehInicio, ou passo (só reatribuição: "i = i + 1", "i += 1", "i++", "++i", "--i").
inline void Analisador::analisarPartePor(std::vector<Comando>& destino, bool ehInicio) {
    Comando comando;
    size_t inicio = pos;
    bool comecaComTipo = ehTokenTipoValor(atual().tipo) || (verificar(TipoToken::NULO) && tipoEm(1) == TipoToken::VEZES) || ehInicioDeclaracaoEspaco();
    if(ehInicio && comecaComTipo) {
        comando.tipo = Comando::Tipo::DECLARACAO_VARIAVEL;
        comando.declaracaoVariavel = analisarDeclaracaoVariavel();
    } else if(verificar(TipoToken::MAIS_MAIS) || verificar(TipoToken::MENOS_MENOS)) {
        comando.tipo = Comando::Tipo::EXPRESSAO;
        comando.expressao = analisarIncrementoPrefixo();
        pularPontoVirgula();
    } else if(verificar(TipoToken::IDENTIFICADOR) && ehTokenReatribuicao(tipoEm(1))) {
        comando.tipo = Comando::Tipo::REATRIBUICAO;
        comando.reatribuicao = analisarReatribuicao();
    } else if(verificar(TipoToken::IDENTIFICADOR) && tipoEm(1) == TipoToken::PONTO) {
        comando = analisarComandoCadeia();
    } else if(ehInicio) {
        erro("esperado declaração ou reatribuição na inicialização do 'por'");
    } else {
        erro("esperado reatribuição (i = i + 1, i += 1, i++, ++i) no passo do 'por'");
    }
    destino.push_back(posicionarComando(comando, tokens, inicio, pos));
}

// analisa: por(inicio; condicao; passo) BLOCO. Inicio e passo podem ser vazios.
//
// Também aceita a forma sobre um objeto: por(Tipo x : objeto) { ... }. Ela é reescrita em tokens, antes da análise,
// para o "por" comum(o gerador não sabe que ela existe). O objeto precisa ter os campos "dados" e "tam"(como Vetor e
// Acumulador) e ser uma variável ou uma cadeia de campos(a, a.b, a.b.c): é repetido no teste e no corpo, então não
// pode ter efeito colateral.
//   por(int x : v) { ... }    vira  por(longo $iN = 0; $iN < v.tam; $iN++) { int x = v.dados[$iN]; ... }
//   por(Foo f : v) { ... }    vira  por(longo $iN = 0; $iN < v.tam; $iN++) { Foo* f = v.dados + $iN; ... }
// Quando o tipo é um nome de espaço sem '*'(Foo), "f" é o endereço do elemento dentro do vetor(sem cópia, e
// f.campo = ... altera o elemento). Nos outros tipos(int, car*, Foo*...) "x" é uma cópia do valor do elemento.
inline ComandoPor Analisador::analisarPor() {
    if(pos + 1 < tokens.size() && tokens[pos + 1].tipo == TipoToken::ABRE_PARENTESE) {
        size_t abre = pos + 1;
        size_t fecha = 0;
        size_t doisPontos = 0;
        bool achouDoisPontos = false;
        bool temPontoVirgula = false;
        int profundidade = 0;
        for(size_t j = abre; j < tokens.size() && tokens[j].tipo != TipoToken::FIM_ARQUIVO; j++) {
            TipoToken t = tokens[j].tipo;
            if(t == TipoToken::ABRE_PARENTESE) {
                profundidade++;
            } else if(t == TipoToken::FECHA_PARENTESE) {
                profundidade--;
                if(profundidade == 0) {
                    fecha = j;
                    break;
                }
            } else if(profundidade == 1 && t == TipoToken::PONTO_VIRGULA) {
                temPontoVirgula = true;
            } else if(profundidade == 1 && t == TipoToken::DOIS_PONTOS && !achouDoisPontos) {
                achouDoisPontos = true;
                doisPontos = j;
            }
        }
        // sem ';' no cabeçalho e com ':' no nível de cima: forma sobre objeto(um ternário do "por" comum sempre tem ';')
        if(fecha != 0 && !temPontoVirgula && achouDoisPontos) {
            size_t inicioTipo = abre + 1;
            size_t idxNome = doisPontos - 1;
            if(idxNome <= inicioTipo || tokens[idxNome].tipo != TipoToken::IDENTIFICADOR) erro("esperado 'Tipo nome : objeto' no 'por'");
            size_t quantosObjeto = fecha - doisPontos - 1;
            if(quantosObjeto == 0 || quantosObjeto % 2 == 0) erro("o objeto do 'por ... :' precisa ser uma variável ou campos encadeados (v, a.b, a.b.c)");
            for(size_t j = doisPontos + 1; j < fecha; j++) {
                bool deveSerNome = ((j - doisPontos - 1) % 2) == 0;
                if(tokens[j].tipo != (deveSerNome ? TipoToken::IDENTIFICADOR : TipoToken::PONTO)) {
                    erro("o objeto do 'por ... :' precisa ser uma variável ou campos encadeados (v, a.b, a.b.c)");
                }
            }
            if(fecha + 1 >= tokens.size() || tokens[fecha + 1].tipo != TipoToken::ABRE_CHAVE) erro("o corpo do 'por ... :' precisa estar entre chaves");

            bool elementoEspaco = tokens[inicioTipo].tipo == TipoToken::IDENTIFICADOR && tokens[idxNome - 1].tipo != TipoToken::VEZES;
            // "por(T x : v)" com "v" um array declarado com tamanho: o laço vai até o tamanho e lê "v[i]"(arrays não têm ".tam" nem ".dados")
            const DeclaracaoRegistrada* vista = quantosObjeto == 1 ? declaracaoVisivel(tokens[doisPontos + 1].valor, pos) : nullptr;
            if(vista && vista->dimensoes.size() > 1) erro("o 'por ... :' não percorre array multidimensional: use um 'por' para cada dimensão");
            int tamFixo = vista ? vista->tamArray : -1;
            std::vector<Token> tipoTokens(tokens.begin() + inicioTipo, tokens.begin() + idxNome);
            std::vector<Token> objetoTokens(tokens.begin() + doisPontos + 1, tokens.begin() + fecha);
            Token nomeToken = tokens[idxNome];
            Token molde = tokens[pos];
            std::string indice = "$i" + std::to_string(pos);
            auto tk = [&](TipoToken tipo, const std::string& valor) {
                Token novo = molde;
                novo.tipo = tipo;
                novo.valor = valor;
                return novo;
            };
            auto objeto = [&](std::vector<Token>& destino) {
                destino.insert(destino.end(), objetoTokens.begin(), objetoTokens.end());
            };

            // por(longo $iN = 0; $iN < objeto.tam; $iN++)     (array de tamanho conhecido: $iN < tamanho)
            std::vector<Token> cabecalho;
            cabecalho.push_back(tk(TipoToken::POR, "por"));
            cabecalho.push_back(tk(TipoToken::ABRE_PARENTESE, "("));
            cabecalho.push_back(tk(TipoToken::LONGO, "longo"));
            cabecalho.push_back(tk(TipoToken::IDENTIFICADOR, indice));
            cabecalho.push_back(tk(TipoToken::IGUAL, "="));
            cabecalho.push_back(tk(TipoToken::NUMERO, "0"));
            cabecalho.push_back(tk(TipoToken::PONTO_VIRGULA, ";"));
            cabecalho.push_back(tk(TipoToken::IDENTIFICADOR, indice));
            cabecalho.push_back(tk(TipoToken::MENOR, "<"));
            if(tamFixo >= 0) {
                cabecalho.push_back(tk(TipoToken::NUMERO, std::to_string(tamFixo)));
            } else {
                objeto(cabecalho);
                cabecalho.push_back(tk(TipoToken::PONTO, "."));
                cabecalho.push_back(tk(TipoToken::IDENTIFICADOR, "tam"));
            }
            cabecalho.push_back(tk(TipoToken::PONTO_VIRGULA, ";"));
            cabecalho.push_back(tk(TipoToken::IDENTIFICADOR, indice));
            cabecalho.push_back(tk(TipoToken::MAIS_MAIS, "++"));
            cabecalho.push_back(tk(TipoToken::FECHA_PARENTESE, ")"));

            // Tipo x = objeto.dados[$iN];     ou, para espaço por valor,     Tipo* x = objeto.dados + $iN;     (array: sem ".dados")
            std::vector<Token> declaracao;
            declaracao.insert(declaracao.end(), tipoTokens.begin(), tipoTokens.end());
            if(elementoEspaco) declaracao.push_back(tk(TipoToken::VEZES, "*"));
            declaracao.push_back(nomeToken);
            declaracao.push_back(tk(TipoToken::IGUAL, "="));
            objeto(declaracao);
            if(tamFixo < 0) {
                declaracao.push_back(tk(TipoToken::PONTO, "."));
                declaracao.push_back(tk(TipoToken::IDENTIFICADOR, "dados"));
            }
            if(elementoEspaco) {
                declaracao.push_back(tk(TipoToken::MAIS, "+"));
                declaracao.push_back(tk(TipoToken::IDENTIFICADOR, indice));
            } else {
                declaracao.push_back(tk(TipoToken::ABRE_COLCHETE, "["));
                declaracao.push_back(tk(TipoToken::IDENTIFICADOR, indice));
                declaracao.push_back(tk(TipoToken::FECHA_COLCHETE, "]"));
            }
            declaracao.push_back(tk(TipoToken::PONTO_VIRGULA, ";"));

            // primeiro o que vem depois do '{'(índice maior), depois troca o cabeçalho antigo pelo novo
            tokens.insert(tokens.begin() + fecha + 2, declaracao.begin(), declaracao.end());
            tokens.erase(tokens.begin() + pos, tokens.begin() + fecha + 1);
            tokens.insert(tokens.begin() + pos, cabecalho.begin(), cabecalho.end());
        }
    }

    consumir(TipoToken::POR, "esperado 'por'");
    consumir(TipoToken::ABRE_PARENTESE, "esperado '(' após 'por'");

    ComandoPor comandoPor;
    if(!verificar(TipoToken::PONTO_VIRGULA)) analisarPartePor(comandoPor.inicio, true);
    // declaração/reatribuição já consomem o ';' sozinhas(é opcional nelas): só exige se não veio
    if(tokens[pos - 1].tipo != TipoToken::PONTO_VIRGULA) consumir(TipoToken::PONTO_VIRGULA, "esperado ';' após a inicialização do 'por'");

    comandoPor.condicao = analisarCondicao("por");
    consumir(TipoToken::PONTO_VIRGULA, "esperado ';' após a condição do 'por'");

    if(!verificar(TipoToken::FECHA_PARENTESE)) analisarPartePor(comandoPor.passo, false);
    consumir(TipoToken::FECHA_PARENTESE, "esperado ')' após o passo do 'por'");

    analisarBloco(comandoPor.corpo);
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
    analisarBloco(t.corpo);
    consumir(TipoToken::PEGAR, "esperado 'pegar' depois do bloco do 'tentar'");
    consumir(TipoToken::ABRE_PARENTESE, "esperado '(' após 'pegar'");
    t.nomeEspaco = consumir(TipoToken::IDENTIFICADOR, "esperado o tipo da exceção em 'pegar'").valor;
    consumir(TipoToken::VEZES, "esperado '*' no 'pegar': use 'pegar(Excecao* e)'");
    t.nomeVar = consumir(TipoToken::IDENTIFICADOR, "esperado nome da variável da exceção").valor;
    consumir(TipoToken::FECHA_PARENTESE, "esperado ')' após a variável do 'pegar'");
    analisarBloco(t.pegar);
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