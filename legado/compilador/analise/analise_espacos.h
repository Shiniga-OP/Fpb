// compilador/analise/analise_espacos.h
#pragma once
#include "analisador.h"

// true se o comando/parte do "por" comeca com "Nome nome", "Nome* nome", "Nome** nome" ou "Nome[N][M] nome"(colchetes vazios ou só com número): dois identificadores seguidos,
// identificador-'*'(uma ou mais)-identificador ou colchetes de tamanho seguidos de identificador nunca formam uma expressao valida no inicio de um comando, entao e sempre
// uma declaracao de espaco(struct). Nao precisa conhecer os nomes dos #espaco aqui: quem confere se o espaco existe é o GeradorIR(que ja enxerga os das bibliotecas incluidas).
inline bool Analisador::ehInicioDeclaracaoEspaco() {
    if(!verificar(TipoToken::IDENTIFICADOR)) return false;
    if(tipoEm(1) == TipoToken::IDENTIFICADOR) return true;
    int estrelas = 1;
    while(tipoEm(estrelas) == TipoToken::VEZES) estrelas++;
    if(estrelas > 1 && tipoEm(estrelas) == TipoToken::IDENTIFICADOR) return true;
    int adiante = 1;
    bool achouColchetes = false;
    while(tipoEm(adiante) == TipoToken::ABRE_COLCHETE) {
        if(tipoEm(adiante + 1) == TipoToken::FECHA_COLCHETE) adiante += 2;
        else if(tipoEm(adiante + 1) == TipoToken::NUMERO && tipoEm(adiante + 2) == TipoToken::FECHA_COLCHETE) adiante += 3;
        else return false;
        achouColchetes = true;
    }
    return achouColchetes && tipoEm(adiante) == TipoToken::IDENTIFICADOR;
}

// true se o membro "estatico" que vem a seguir(os modificadores já foram consumidos) é um campo e não um método: o método tem '(' antes de ';', '=' ou '['.
// Campo não-final vira a global "Classe.campo", analisada como qualquer "estatico" de topo.
inline bool Analisador::ehDeclaracaoEstatica() {
    for(size_t i = pos; i < tokens.size(); i++) {
        TipoToken t = tokens[i].tipo;
        if(t == TipoToken::ABRE_PARENTESE) return false;
        if(t == TipoToken::PONTO_VIRGULA || t == TipoToken::IGUAL || t == TipoToken::ABRE_COLCHETE || t == TipoToken::FECHA_CHAVE || t == TipoToken::FIM_ARQUIVO) return true;
    }
    return true;
}

// "= expr" depois do nome do campo(valor padrão): gravado no objeto novo antes do construtor. Espaço por valor não aceita(ele é construído pelo próprio tipo).
inline void Analisador::analisarPadraoCampo(CampoEspaco& campo) {
    if(!verificar(TipoToken::IGUAL)) return;
    if(campo.tipo == TipoVariavel::ESPACO) erro("campo de espaço por valor não aceita valor padrão");
    pos++;
    campo.valorPadrao = analisarExpressaoAditiva();
    campo.temPadrao = true;
}

// "tipo a, b, c;": depois do primeiro campo, cria um campo igual pra cada nome que vem depois de ','. Cada nome pode ter o próprio "= valor"(o do primeiro não vale pros outros).
inline void Analisador::analisarCamposExtras(DeclaracaoEspaco& espaco, const CampoEspaco& campo) {
    while(verificar(TipoToken::VIRGULA)) {
        pos++;
        const Token& outroNome = consumir(TipoToken::IDENTIFICADOR, "esperado nome do campo após ','");
        CampoEspaco outro;
        outro.tipo = campo.tipo;
        outro.nomeEspaco = campo.nomeEspaco;
        outro.nome = outroNome.valor;
        analisarPadraoCampo(outro);
        espaco.campos.push_back(outro);
    }
}

// analisa: #espaco Nome { tipo campo; tipo campo; ... }
// campos: int/longo/car/bool/byte/curto, seus ponteiros, "nulo*", "Outro*"(ponteiro pra outro espaco), "Outro**"(ponteiro de ponteiro) e "Outro"(o espaço inteiro por valor).
// cada campo(exceto "Outro" por valor) aceita "= valor": o padrão gravado em todo objeto novo.
inline DeclaracaoEspaco Analisador::analisarEspaco() {
    consumir(TipoToken::ESPACO, "esperado #espaco");
    const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado nome do espaço após #espaco");
    DeclaracaoEspaco espaco;
    espaco.nome = nome.valor;
    consumir(TipoToken::ABRE_CHAVE, "esperado '{' após nome do espaço");
    while(!verificar(TipoToken::FECHA_CHAVE)) {
        if(verificar(TipoToken::ENUM)) {
            // enum aninhado: não cria campo nem slot, só constantes(quem troca os usos é o Preprocessador)
            analisarEnum(false);
            continue;
        }
        CampoEspaco campo;
        if(verificar(TipoToken::NULO)) {
            pos++;
            consumir(TipoToken::VEZES, "esperado '*' apos 'nulo' no campo(nulo sozinho nao e' um tipo de valor valido)");
            campo.tipo = TipoVariavel::NULO_PONTEIRO;
        } else if(verificar(TipoToken::IDENTIFICADOR)) {
            // "Nome* campo" = ponteiro pra outro espaço; "Nome campo" = o espaço inteiro dentro deste(por valor)
            campo.nomeEspaco = atual().valor;
            pos++;
            if(verificar(TipoToken::VEZES)) {
                pos++;
                campo.tipo = TipoVariavel::ESPACO_PONTEIRO;
                while(verificar(TipoToken::VEZES)) {
                    pos++;
                    campo.tipo = apontadorPara(campo.tipo);
                }
            } else {
                campo.tipo = TipoVariavel::ESPACO;
            }
        } else {
            campo.tipo = analisarTipoValor("esperado tipo do campo");
        }
        const Token& nomeCampo = consumir(TipoToken::IDENTIFICADOR, "esperado nome do campo");
        campo.nome = nomeCampo.valor;
        analisarPadraoCampo(campo);
        espaco.campos.push_back(campo);
        analisarCamposExtras(espaco, campo);
        consumir(TipoToken::PONTO_VIRGULA, "esperado ';' após campo");
    }
    consumir(TipoToken::FECHA_CHAVE, "esperado '}' para fechar o espaço");
    return espaco;
}

// true se o método é um dos que os operadores chamam(somar, subtrair...): esses devolvem "Nome*", não o espaço por valor.
inline bool ehNomeDeOperador(const std::string& nome) {
    static const char* nomes[] = {"somar", "subtrair", "multiplicar", "dividir", "modulo", "e_bit", "ou_bit", "xou", "desl_esq", "desl_dir"};
    for(const char* candidato : nomes) {
        if(nome == candidato) return true;
    }
    return false;
}

// analisa: #interface Nome { tipoRetorno metodo(params); ... }
// igual a #classe, mas só com métodos sem corpo. Não gera função: a chamada "obj.metodo(args)" lê a função em obj[0][posição do método] e chama por endereço.
// analisa: #classe Nome [herda Base] { campos e métodos }
// vira um #espaco Nome(só os campos) + uma função "Nome_metodo" por método, com "este"(Nome*) como parâmetro 0, exceto nos "estatico".
// Campo: "tipo nome;". Campo estático: "estatico tipo nome [= constante];"(variável global, não entra no espaço). Método: "[@sobrepor] [estatico] tipoRetorno nome(params) { corpo }".
// Construtor: "Nome(params) { corpo }" vira o método ".criar". Destrutor: "~Nome() { corpo }" vira o método ".liberar".
// Nomes com '#' não podem ser escritos no fonte, então nunca conflitam com um método do usuário.
// "exportada"(veio com "@exportar"): marca a classe e exporta todos os métodos(inclusive construtor, destrutor e estáticos).
// Adiciona o espaço e as funções direto em "programa".
inline void Analisador::analisarClasse(Programa& programa, bool exportada) {
    bool ehInterface = verificar(TipoToken::INTERFACE);
    consumir(ehInterface ? TipoToken::INTERFACE : TipoToken::CLASSE, "esperado #classe ou #interface");
    const Token& nome = consumir(TipoToken::IDENTIFICADOR, "esperado nome da classe após #classe");
    std::string nomeClasse = nome.valor;
    DeclaracaoEspaco espaco;
    espaco.nome = nomeClasse;
    espaco.ehInterface = ehInterface;
    espaco.ehExportada = exportada;
    if(verificar(TipoToken::HERDA)) {
        if(ehInterface) erro("#interface não herda de outra classe");
        pos++;
        const Token& base = consumir(TipoToken::IDENTIFICADOR, "esperado nome da classe base após 'herda'");
        espaco.base = base.valor;
    }
    consumir(TipoToken::ABRE_CHAVE, "esperado '{' após nome da classe");
    while(!verificar(TipoToken::FECHA_CHAVE) && !verificar(TipoToken::FIM_ARQUIVO)) {
        size_t inicio = pos;
        try {
            if(verificar(TipoToken::ENUM)) {
                // enum aninhado: não cria campo nem slot, só constantes(quem troca os usos é o Preprocessador)
                analisarEnum(false);
                continue;
            }
            if(ehInterface && verificar(TipoToken::IDENTIFICADOR) && atual().valor == "iid" && tipoEm(1) == TipoToken::NUMERO) {
                pos++;
                espaco.iid0 = (long)strtoull(consumir(TipoToken::NUMERO, "esperado o primeiro número do iid").valor.c_str(), nullptr, 0);
                consumir(TipoToken::VIRGULA, "esperado ',' entre os dois números do iid");
                espaco.iid1 = (long)strtoull(consumir(TipoToken::NUMERO, "esperado o segundo número do iid").valor.c_str(), nullptr, 0);
                consumir(TipoToken::PONTO_VIRGULA, "esperado ';' após o iid");
                espaco.temIid = true;
                continue;
            }
            bool ehEstatico = false;
            bool ehSobrepor = false;
            bool ehLista = false;
            bool ehConsulta = false;
            bool ehFinal = false;
            bool ehRepresentante = false;
            bool ehUnico = false;
            while(true) {
                if(consumirAnotacao("sobrepor")) ehSobrepor = true;
                else if(consumirAnotacao("lista")) ehLista = true;
                else if(consumirAnotacao("consulta")) ehConsulta = true;
                else if(consumirAnotacao("unico")) ehUnico = true;
                else if(verificar(TipoToken::ESTATICO)) {
                    pos++;
                    ehEstatico = true;
                } else if(verificar(TipoToken::FINAL)) {
                    pos++;
                    ehFinal = true;
                } else if(verificar(TipoToken::REPRESENTANTE)) {
                    pos++;
                    ehRepresentante = true;
                } else {
                    break;
                }
            }
            bool anotacaoDeMetodo = ehSobrepor || ehLista || ehConsulta || ehUnico;
            if(ehEstatico && !ehFinal && ehDeclaracaoEstatica()) {
                // campo estatico não-final: declaração de verdade, igual ao "estatico" de topo. Vira a global "Classe.campo"(o ponto não existe em identificador, então não conflita com global do usuário)
                if(ehInterface) erro("#interface só tem métodos");
                if(anotacaoDeMetodo) erro("'@sobrepor', '@lista', '@consulta' e '@unico' só valem para método");
                if(ehRepresentante) erro("'representante' não vale para campo estatico");
                DeclaracaoVariavel decl = analisarDeclaracaoVariavel(true);
                decl.nome = nomeClasse + "." + decl.nome;
                programa.variaveisGlobais.push_back(decl);
                continue;
            }
            TipoRetorno tipo;
            tipo.ehNulo = false;
            tipo.tipo = TipoVariavel::INT;
            std::string nomeMembro;
            bool ehConstrutor = false;
            bool ehDestrutor = false;
            // tokens do nome do membro, [posNome, posNomeFim): viram a posição do método(no destrutor, "~Nome")
            size_t posNome = pos;
            if(verificar(TipoToken::IDENTIFICADOR) && atual().valor == nomeClasse && tipoEm(1) == TipoToken::ABRE_PARENTESE) {
                // "Nome(...)": construtor, vira o método ".criar"
                pos++;
                ehConstrutor = true;
                tipo.ehNulo = true;
                nomeMembro = ".criar";
            } else if(verificar(TipoToken::TIL) && tipoEm(1) == TipoToken::IDENTIFICADOR && tokens[pos + 1].valor == nomeClasse && tipoEm(2) == TipoToken::ABRE_PARENTESE) {
                // "~Nome(...)": destrutor, vira o método ".liberar"
                pos += 2;
                ehDestrutor = true;
                tipo.ehNulo = true;
                nomeMembro = ".liberar";
            } else if(verificar(TipoToken::IDENTIFICADOR) && tipoEm(1) == TipoToken::IDENTIFICADOR) {
                // "Nome campo;": espaço por valor dentro da classe
                tipo.tipo = TipoVariavel::ESPACO;
                tipo.nomeEspaco = atual().valor;
                pos++;
                posNome = pos;
                nomeMembro = consumir(TipoToken::IDENTIFICADOR, "esperado nome do campo").valor;
            } else {
                tipo = analisarTipoRetorno();
                posNome = pos;
                nomeMembro = consumir(TipoToken::IDENTIFICADOR, "esperado nome do campo ou do método").valor;
            }
            size_t posNomeFim = pos;
            if(verificar(TipoToken::ABRE_PARENTESE)) {
                if(tipo.tipo == TipoVariavel::ESPACO && ehNomeDeOperador(nomeMembro)) erro("método de operador não pode devolver espaço por valor: use 'Nome*'");
                if(ehInterface && (ehConstrutor || ehDestrutor || ehEstatico || ehFinal || ehSobrepor || ehLista || ehRepresentante || ehUnico)) erro("#interface só aceita métodos comuns");
                if(ehUnico && (ehConstrutor || ehDestrutor || ehEstatico)) erro("'@unico' só vale para método comum(não estatico, construtor nem destrutor)");
                if((ehConstrutor || ehDestrutor) && (ehEstatico || ehSobrepor || ehFinal)) erro("construtor e destrutor não aceitam 'estatico', 'final' nem '@sobrepor'");
                if(ehSobrepor && ehEstatico) erro("'@sobrepor' não vale para método estatico");
                if(ehConsulta && !ehInterface) erro("'@consulta' só vale em método de #interface");
                if(ehLista && (ehConstrutor || ehDestrutor || ehEstatico)) erro("'@lista' só vale para método comum(não estatico, construtor nem destrutor)");
                if(ehFinal) erro("'final' não vale para método");
                if(ehRepresentante) erro("'representante' só vale para campo");
                // posição do nome, usada pelo método(erros de validarHeranca) e pela função(erros do corpo)
                const Token& primeiroNome = tokens[posNome];
                const Token& ultimoNome = tokens[posNomeFim - 1];
                int tamNome = ultimoNome.linha == primeiroNome.linha ? ultimoNome.coluna + ultimoNome.tam - primeiroNome.coluna : primeiroNome.tam;
                if(!ehEstatico) {
                    MetodoDeclarado metodo;
                    metodo.nome = nomeMembro;
                    metodo.ehSobrepor = ehSobrepor;
                    metodo.ehLista = ehLista;
                    metodo.ehConsulta = ehConsulta;
                    metodo.ehUnico = ehUnico;
                    metodo.arquivo = primeiroNome.arquivo;
                    metodo.linha = primeiroNome.linha;
                    metodo.coluna = primeiroNome.coluna;
                    metodo.tam = tamNome;
                    espaco.metodos.push_back(metodo);
                }
                DeclaracaoFuncao funcao;
                funcao.nome = nomeClasse + "_" + nomeMembro;
                funcao.ehExportada = exportada && !ehInterface;
                funcao.tipoRetorno = tipo;
                funcao.arquivo = primeiroNome.arquivo;
                funcao.linha = primeiroNome.linha;
                funcao.coluna = primeiroNome.coluna;
                funcao.tam = tamNome;
                if(!ehEstatico) {
                    Parametro este;
                    este.tipo = TipoVariavel::ESPACO_PONTEIRO;
                    este.nome = "este";
                    este.ehVariadico = false;
                    este.nomeEspaco = nomeClasse;
                    funcao.parametros.push_back(este);
                }
                analisarParametrosECorpo(funcao);
                if(ehInterface && !funcao.ehExterna) erro("método de #interface não tem corpo: termine com ';'");
                if(ehConsulta && funcao.parametros.size() != 3) erro("'@consulta' exige exatamente 2 parâmetros: (iid, destino)");
                if(ehLista && funcao.parametros.size() != 2) erro("'@lista' exige exatamente 1 parâmetro além de 'este'");
                if(ehDestrutor && funcao.parametros.size() != 1) erro("destrutor não recebe parâmetros");
                programa.funcoes.push_back(funcao);
            } else if(ehEstatico) {
                if(ehInterface) erro("#interface só tem métodos");
                if(anotacaoDeMetodo) erro("'@sobrepor', '@lista', '@consulta' e '@unico' só valem para método");
                if(ehRepresentante) erro("'representante' não vale para campo estatico");
                if(tipo.ehNulo) erro("campo estatico não pode ser 'nulo'");
                bool ehFlu = tipo.tipo == TipoVariavel::FLUTUANTE || tipo.tipo == TipoVariavel::DOBRO;
                if(ehFlu && !ehFinal) erro("campo estatico só aceita flu/dobro com 'final'");
                CampoEstatico estatico;
                estatico.tipo = tipo.tipo;
                estatico.nome = nomeMembro;
                estatico.valorInicial = 0;
                estatico.ehFinal = ehFinal;
                if(ehFinal && !verificar(TipoToken::IGUAL)) erro("campo estatico final precisa de valor inicial");
                if(verificar(TipoToken::IGUAL)) {
                    pos++;
                    bool negativo = false;
                    if(verificar(TipoToken::MENOS)) {
                        pos++;
                        negativo = true;
                    }
                    if(ehFlu) {
                        if(!verificar(TipoToken::NUMERO) && !verificar(TipoToken::DECIMAL)) erro("campo estatico final flu/dobro só aceita valor numérico constante");
                        double d = strtod(atual().valor.c_str(), nullptr);
                        pos++;
                        if(negativo) d = -d;
                        if(tipo.tipo == TipoVariavel::FLUTUANTE) {
                            float f = (float)d;
                            unsigned int bits;
                            memcpy(&bits, &f, 4);
                            estatico.valorInicial = (long)bits;
                        } else {
                            memcpy(&estatico.valorInicial, &d, 8);
                        }
                    } else {
                        const Token& numero = consumir(TipoToken::NUMERO, "campo estatico só aceita valor inicial inteiro constante");
                        estatico.valorInicial = atol(numero.valor.c_str());
                        if(negativo) estatico.valorInicial = -estatico.valorInicial;
                    }
                }
                espaco.estaticos.push_back(estatico);
                pularPontoVirgula();
            } else {
                if(ehInterface) erro("#interface só tem métodos");
                if(anotacaoDeMetodo) erro("'@sobrepor', '@lista', '@consulta' e '@unico' só valem para método");
                if(ehFinal) erro("'final' em campo de instância não é suportado: use 'estatico final'");
                CampoEspaco campo;
                campo.tipo = tipo.tipo;
                campo.nomeEspaco = tipo.nomeEspaco;
                campo.nome = nomeMembro;
                if(ehRepresentante) {
                    if(!tipoEhPonteiro(tipo.tipo)) erro("'representante' exige um campo ponteiro(T*)");
                    for(size_t i = 0; i < espaco.campos.size(); i++) {
                        if(espaco.campos[i].ehRepresentante) erro("a classe já tem um campo 'representante'");
                    }
                    campo.ehRepresentante = true;
                }
                analisarPadraoCampo(campo);
                espaco.campos.push_back(campo);
                analisarCamposExtras(espaco, campo);
                pularPontoVirgula();
            }
        } catch(const ErroCompilacao& e) {
            registrarDiagnostico(e);
            sincronizar(inicio, false);
        }
    }
    consumir(TipoToken::FECHA_CHAVE, "esperado '}' para fechar a classe");
    programa.espacos.push_back(espaco);
}