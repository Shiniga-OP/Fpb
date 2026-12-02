// util/ir/gerador_heranca.h
#pragma once
#include "geradorir.h"
#include "emissao_ir.h"
#include "../diagnostico.h"
#include <vector>
#include <string>

// id da base de "idEspaco", ou -1 se não herda. validarHeranca já garantiu que a base existe.
inline int GeradorIR::baseDoEspaco(int idEspaco) {
    const char* base = espacos.declaracoes[idEspaco]->base;
    if(!base) return -1;
    return espacos.buscar(base);
}

// true se "idEspaco" é "idBase" ou herda dele(direta ou indiretamente): um Derivada* serve onde se espera Base*.
inline bool GeradorIR::ehSubespaco(int idEspaco, int idBase) {
    for(int id = idEspaco; id >= 0; id = baseDoEspaco(id)) {
        if(id == idBase) return true;
    }
    return false;
}

// acha a função "Classe_metodo" subindo da classe pela cadeia de bases. Sem despacho virtual: vale a classe do tipo declarado da variável.
inline bool GeradorIR::buscarMetodo(int idEspaco, const char* metodo, std::string& nomeFuncao) {
    for(int id = idEspaco; id >= 0; id = baseDoEspaco(id)) {
        std::string candidato = juntar(espacos.declaracoes[id]->nome, "_", metodo);
        int totalParametros;
        if(funcoesUsuario.buscar(candidato.c_str(), &totalParametros)) {
            nomeFuncao = candidato;
            return true;
        }
    }
    return false;
}

// true se a classe tem alguma função(método ou construtor) marcada "@exportar": ela cruza a fronteira do .so.
inline bool GeradorIR::classeExportada(int idEspaco) {
    const DeclaracaoEspaco& espaco = *espacos.declaracoes[idEspaco];
    for(int m = 0; m < espaco.metodos.tam; m++) {
        std::string nomeFuncao = juntar(espaco.nome, "_", espaco.metodos[m].nome);
        const DeclaracaoFuncao* declaracao = nullptr;
        if(corposFuncoesUsuario.buscar(nomeFuncao.c_str(), &declaracao) && declaracao && declaracao->ehExportada) return true;
    }
    return false;
}

// regra do .so: quem compila a biblioteca não vê as subclasses do cliente, e o cliente não vê o que a biblioteca chama direto. Então um método de classe
// exportada(ou de qualquer base dela) que não é "@unico" sempre vai pela tabela. Construtor, destrutor e #interface ficam de fora.
// Vale igual na biblioteca e no executável: o layout(ponteiro na posição 0) tem que bater nos dois lados.
inline bool GeradorIR::metodoForcadoPorExportacao(int idEspaco, const char* metodo) {
    if(metodo[0] == '.') return false;
    if(espacos.declaracoes[idEspaco]->ehInterface) return false;
    if(metodoEhUnico(idEspaco, metodo)) return false;
    for(int i = 0; i < espacos.declaracoes.tam; i++) {
        if(ehSubespaco(i, idEspaco) && classeExportada(i)) return true;
    }
    return false;
}

// true se alguma subclasse(direta ou indireta) de "idEspaco" sobrepõe "metodo". Chamar com o tipo declarado da variável: com Derivada*, só as subclasses de Derivada contam.
inline bool GeradorIR::metodoEhSobreposto(int idEspaco, const char* metodo) {
    if(metodoForcadoPorExportacao(idEspaco, metodo)) return true;
    for(int i = 0; i < espacos.declaracoes.tam; i++) {
        if(i == idEspaco || !ehSubespaco(i, idEspaco)) continue;
        const DeclaracaoEspaco& espaco = *espacos.declaracoes[i];
        for(int m = 0; m < espaco.metodos.tam; m++) {
            if(espaco.metodos[m].ehSobrepor && strcmp(espaco.metodos[m].nome, metodo) == 0) return true;
        }
    }
    return false;
}

// true se o método visto por "idEspaco"(o declarado na própria classe ou na base mais próxima) é "@unico".
inline bool GeradorIR::metodoEhUnico(int idEspaco, const char* metodo) {
    for(int id = idEspaco; id >= 0; id = baseDoEspaco(id)) {
        const DeclaracaoEspaco& espaco = *espacos.declaracoes[id];
        for(int m = 0; m < espaco.metodos.tam; m++) {
            if(strcmp(espaco.metodos[m].nome, metodo) == 0) return espaco.metodos[m].ehUnico;
        }
    }
    return false;
}

// erro de um método em validarHeranca: registra apontando o nome do método no fonte e deixa a validação seguir pros outros métodos.
// Método sem posição(montado pelo compilador, arquivo -1) não tem onde apontar: aborta.
inline void erroNoMetodo(const MetodoDeclarado& metodo, const std::string& mensagem) {
    if(metodo.arquivo < 0) throw std::runtime_error(mensagem);
    registrarDiagnostico(ERRO_SINTAXE, mensagem.c_str(), metodo.arquivo, metodo.linha, metodo.coluna, metodo.tam);
}

// confere a herança depois que todos os espaços foram registrados: base existe, sem ciclo, sem campo repetido na cadeia, estatico sem conflito e
// "@sobrepor" batendo com um método da base("criar" é construtor: não precisa de "@sobrepor").
// Os erros de método são registrados com a posição do método e não param a validação; os outros abortam.
inline void GeradorIR::validarHeranca() {
    int total = espacos.declaracoes.tam;
    for(int i = 0; i < total; i++) {
        const DeclaracaoEspaco& espaco = *espacos.declaracoes[i];
        if(!espaco.base) continue;
        if(espacos.buscar(espaco.base) < 0) {
            falhar("Classe '", espaco.nome, "' herda de '", espaco.base, "', que não foi declarada (faltou #incluir a biblioteca correta?)");
        }
        int id = i;
        int passos = 0;
        while(id >= 0) {
            if(++passos > total) falhar("Herança circular envolvendo '", espaco.nome, "'");
            id = baseDoEspaco(id);
        }
    }
    for(int i = 0; i < total; i++) {
        const DeclaracaoEspaco& espaco = *espacos.declaracoes[i];
        int idBase = baseDoEspaco(i);
        for(int c = 0; c < espaco.campos.tam; c++) {
            if(idBase >= 0 && existeCampo(idBase, espaco.campos[c].nome)) {
                falhar("O campo '", espaco.campos[c].nome, "' de '", espaco.nome, "' já existe numa classe base");
            }
        }
        for(int e = 0; e < espaco.estaticos.tam; e++) {
            const char* nomeEstatico = espaco.estaticos[e].nome;
            if(existeCampo(i, nomeEstatico)) {
                falhar("'", espaco.nome, ".", nomeEstatico, "' é campo estatico e campo de instância ao mesmo tempo");
            }
            for(int f = e + 1; f < espaco.estaticos.tam; f++) {
                if(strcmp(nomeEstatico, espaco.estaticos[f].nome) == 0) {
                    falhar("Classe '", espaco.nome, "' tem o campo estatico '", nomeEstatico, "' repetido");
                }
            }
        }
        for(int m = 0; m < espaco.metodos.tam; m++) {
            const MetodoDeclarado& metodo = espaco.metodos[m];
            bool ehConstrutor = metodo.nome[0] == '.'; // construtor e destrutor não precisam de @sobrepor
            if(metodo.ehUnico && ehConstrutor) {
                erroNoMetodo(metodo, juntar("'@unico' não vale em construtor nem destrutor ('", espaco.nome, ".", metodo.nome, "')"));
                continue;
            }
            if(metodo.ehUnico && espaco.ehInterface) {
                erroNoMetodo(metodo, juntar("'@unico' não vale em método de #interface ('", espaco.nome, ".", metodo.nome, "')"));
                continue;
            }
            bool achou = false;
            bool ancestralUnico = false;
            const char* dono = nullptr;
            for(int ancestral = idBase; ancestral >= 0 && !achou; ancestral = baseDoEspaco(ancestral)) {
                const DeclaracaoEspaco& espacoAncestral = *espacos.declaracoes[ancestral];
                for(int k = 0; k < espacoAncestral.metodos.tam; k++) {
                    if(strcmp(espacoAncestral.metodos[k].nome, metodo.nome) == 0) {
                        achou = true;
                        ancestralUnico = espacoAncestral.metodos[k].ehUnico;
                        dono = espacoAncestral.nome;
                        break;
                    }
                }
            }
            if(achou && ancestralUnico && !ehConstrutor) {
                erroNoMetodo(metodo, juntar("O método '", dono, ".", metodo.nome, "' é @unico e não pode ser sobreposto em '", espaco.nome, "'"));
            } else if(achou && !metodo.ehSobrepor && !ehConstrutor) {
                erroNoMetodo(metodo, juntar("O método '", espaco.nome, ".", metodo.nome, "' já existe em '", dono, "': marque com @sobrepor"));
            } else if(!achou && metodo.ehSobrepor) {
                erroNoMetodo(metodo, juntar("'@sobrepor' em '", espaco.nome, ".", metodo.nome, "', mas nenhuma classe base tem esse método"));
            }
        }
    }
}

// classe mais acima da cadeia de bases de "idEspaco"(ela mesma, se não herda).
inline int GeradorIR::raizDaHierarquia(int idEspaco) {
    int id = idEspaco;
    while(baseDoEspaco(id) >= 0) id = baseDoEspaco(id);
    return id;
}

// true se a hierarquia de "idEspaco" tem polimorfismo(algum "@sobrepor" na raiz ou abaixo dela): só então o objeto ganha o ponteiro da tabela
// de métodos na posição 0. A decisão é da hierarquia inteira: Derivada* precisa servir como Base*, então todas têm o mesmo layout.
inline bool GeradorIR::temTabela(int idEspaco) {
    int raiz = raizDaHierarquia(idEspaco);
    for(int i = 0; i < espacos.declaracoes.tam; i++) {
        if(!ehSubespaco(i, raiz)) continue;
        const DeclaracaoEspaco& espaco = *espacos.declaracoes[i];
        for(int m = 0; m < espaco.metodos.tam; m++) {
            if(espaco.metodos[m].ehSobrepor || metodoForcadoPorExportacao(i, espaco.metodos[m].nome)) return true;
        }
    }
    return false;
}

// bytes reservados no começo do objeto: 8 pro ponteiro da tabela(posição 0), ou 0 se a hierarquia não tem polimorfismo.
inline int GeradorIR::tamCabecalho(int idEspaco) {
    return temTabela(idEspaco) ? 8 : 0;
}

// nomes dos métodos que ocupam a tabela da hierarquia de "idEspaco": os que algum "@sobrepor" da hierarquia sobrepõe, na ordem do primeiro "@sobrepor".
// Mesma lista pra toda classe da hierarquia, então a posição de um método é a mesma em Base e Derivada.
inline void GeradorIR::listarMetodosDaTabela(int idEspaco, std::vector<std::string>& nomes) {
    int raiz = raizDaHierarquia(idEspaco);
    // passada 0: métodos forçados pela exportação; passada 1: os "@sobrepor". A ordem mantém as posições dos métodos da biblioteca iguais na biblioteca e no cliente.
    for(int passada = 0; passada < 2; passada++) {
        for(int i = 0; i < espacos.declaracoes.tam; i++) {
            if(!ehSubespaco(i, raiz)) continue;
            const DeclaracaoEspaco& espaco = *espacos.declaracoes[i];
            for(int m = 0; m < espaco.metodos.tam; m++) {
                bool entra = passada == 0 ? metodoForcadoPorExportacao(i, espaco.metodos[m].nome) : espaco.metodos[m].ehSobrepor;
                if(!entra) continue;
                std::string nome = espaco.metodos[m].nome;
                bool jaTem = false;
                for(size_t k = 0; k < nomes.size(); k++) {
                    if(nomes[k] == nome) jaTem = true;
                }
                if(!jaTem) nomes.push_back(nome);
            }
        }
    }
}

// posição(índice de 8 bytes) de "metodo" na tabela da hierarquia de "idEspaco", ou -1 se o método não está na tabela.
inline int GeradorIR::posicaoNaTabela(int idEspaco, const char* metodo) {
    std::vector<std::string> nomes;
    listarMetodosDaTabela(idEspaco, nomes);
    for(size_t k = 0; k < nomes.size(); k++) {
        if(nomes[k] == metodo) return (int)k;
    }
    return -1;
}

// endereço da tabela de métodos da classe "idEspaco": registra "_tabela_Classe" no .data uma vez(uma entrada por método de listarMetodosDaTabela, na
// mesma ordem pra toda a hierarquia) e devolve REGISTRADOR com o endereço, pronto pra ser gravado na posição 0 do objeto na criação.
// Cada entrada é a função que a classe enxerga pra aquele método(a própria ou a da base mais próxima, via buscarMetodo).
// Os métodos entram como símbolo de função: o fecho de alcançabilidade em "gerar" olha as tabelas registradas, senão o tree shaking os descarta.
inline ArgumentoIR GeradorIR::enderecoDaTabela(int idEspaco, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    const DeclaracaoEspaco& espaco = *espacos.declaracoes[idEspaco];
    if(!temTabela(idEspaco)) {
        falhar("A classe '", espaco.nome, "' não tem tabela de métodos(a hierarquia não tem nenhum '@sobrepor')");
    }
    std::string simbolo = juntar("_tabela_", espaco.nome);
    if(!temGlobal(globais, simbolo)) {
        std::vector<std::string> nomes;
        listarMetodosDaTabela(idEspaco, nomes);
        VariavelGlobalIR global;
        global.simbolo = strdup(simbolo.c_str());
        global.largura = 8;
        global.valorInicial = 0;
        global.ehArray = true;
        global.quantidade = (int)nomes.size();
        global.totalValores = (int)nomes.size();
        global.valores = nullptr;
        global.ehTabela = true;
        global.simbolosValores = (char**)malloc(sizeof(char*) * (nomes.size() > 0 ? nomes.size() : 1));
        for(size_t k = 0; k < nomes.size(); k++) {
            std::string nomeFuncao;
            if(buscarMetodo(idEspaco, nomes[k].c_str(), nomeFuncao)) global.simbolosValores[k] = strdup(nomeFuncao.c_str());
            else global.simbolosValores[k] = nullptr;
        }
        globais.empurrar(global);
    }
    CampoEstatico campo;
    campo.tipo = TipoVariavel::LONGO_PONTEIRO;
    campo.nome = nullptr;
    campo.valorInicial = 0;
    campo.ehFinal = false;
    return enderecoDeGlobal(simbolo, campo, saida, ctx);
}