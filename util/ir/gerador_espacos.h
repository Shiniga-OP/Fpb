// util/ir/gerador_espacos.h
#pragma once
#include "geradorir.h"
#include "emissao_ir.h"
#include "../diagnostico.h"
#include <vector>
#include <string>

// registra cada #espaco de "programa" na tabela global, checando nome de espaço e de campo repetidos. "origem" só entra na mensagem de erro.
inline void GeradorIR::registrarEspacos(const Programa& programa, const std::string& origem) {
    for(int i = 0; i < programa.espacos.tam; i++) {
        const DeclaracaoEspaco& espaco = programa.espacos[i];
        if(espacos.buscar(espaco.nome) >= 0) {
            falhar("Espaço '", espaco.nome, "' definido mais de uma vez (conflito ao incluir '", origem, "')");
        }
        for(int a = 0; a < espaco.campos.tam; a++) {
            for(int b = a + 1; b < espaco.campos.tam; b++) {
                if(strcmp(espaco.campos[a].nome, espaco.campos[b].nome) == 0) {
                    falhar("Espaço '", espaco.nome, "' tem o campo '", espaco.campos[a].nome, "' repetido");
                }
            }
        }
        espacos.definir(espaco.nome, &espaco);
    }
}

// id do espaço de nome "nome"(erro se não existir).
inline int GeradorIR::obterIdEspaco(const char* nome) {
    int id = espacos.buscar(nome);
    if(id < 0) falhar("Espaço '", nome, "' não foi declarado (faltou #incluir a biblioteca correta?)");
    return id;
}

// id da base de "idEspaco", ou -1 se não herda. validarHeranca já garantiu que a base existe.
inline int GeradorIR::baseDoEspaco(int idEspaco) {
    const char* base = espacos.declaracoes[idEspaco]->base;
    if(!base) return -1;
    return espacos.buscar(base);
}

// total de campos de instância, contando os da base primeiro.
inline int GeradorIR::totalCampos(int idEspaco) {
    int idBase = baseDoEspaco(idEspaco);
    int total = espacos.declaracoes[idEspaco]->campos.tam;
    if(idBase >= 0) total += totalCampos(idBase);
    return total;
}

// campo de índice "indice" na ordem do layout: primeiro os da base, depois os próprios.
inline const CampoEspaco& GeradorIR::campoDoIndice(int idEspaco, int indice) {
    int idBase = baseDoEspaco(idEspaco);
    int totalBase = idBase >= 0 ? totalCampos(idBase) : 0;
    if(indice < totalBase) return campoDoIndice(idBase, indice);
    return espacos.declaracoes[idEspaco]->campos[indice - totalBase];
}

// true se o espaço tem o campo de instância "campo"(próprio ou da base).
inline bool GeradorIR::existeCampo(int idEspaco, const char* campo) {
    int total = totalCampos(idEspaco);
    for(int i = 0; i < total; i++) {
        if(strcmp(campoDoIndice(idEspaco, i).nome, campo) == 0) return true;
    }
    return false;
}

// campo "representante" da classe ou de uma base(o que "xs[i]" indexa), ou nullptr.
inline const CampoEspaco* GeradorIR::campoRepresentante(int idEspaco) {
    int total = totalCampos(idEspaco);
    for(int i = 0; i < total; i++) {
        const CampoEspaco& atual = campoDoIndice(idEspaco, i);
        if(atual.ehRepresentante) return &atual;
    }
    return nullptr;
}

// objeto de classe com "representante" usado onde se espera o tipo do representante(ex: Texto onde se espera car*): vale o campo, não o objeto.
inline ArgumentoIR GeradorIR::valorRepresentante(ArgumentoIR valor, TipoVariavel tipoDestino, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(valor.tipo != ArgumentoIR::Tipo::REGISTRADOR || valor.idEspaco < 0) return valor;
    // destino espaço(Nome ou Nome*): o próprio objeto já serve. Sem isso, em Vetor<Vetor<int>> o representante bateria com o "este" e seria trocado pelo campo "dados"
    if(tipoDestino == TipoVariavel::ESPACO || tipoDestino == TipoVariavel::ESPACO_PONTEIRO) return valor;
    const CampoEspaco* representante = campoRepresentante(valor.idEspaco);
    if(!representante || representante->tipo != tipoDestino) return valor;
    return lerCampoDeBase(valor, representante->nome, saida, ctx);
}

// mesma regra, com o destino já resolvido(variável existente na reatribuição, onde a tabela só guarda o ArgumentoIR).
inline ArgumentoIR GeradorIR::valorRepresentante(ArgumentoIR valor, const ArgumentoIR& destino, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(valor.tipo != ArgumentoIR::Tipo::REGISTRADOR || valor.idEspaco < 0) return valor;
    if(!destino.ehPonteiro || destino.idEspaco >= 0) return valor;
    const CampoEspaco* representante = campoRepresentante(valor.idEspaco);
    if(!representante) return valor;
    ArgumentoIR modelo = argumentoSlot(0, representante->tipo);
    if(modelo.larguraElemento != destino.larguraElemento || modelo.elementoSinalizado != destino.elementoSinalizado || modelo.elementoFlutuante != destino.elementoFlutuante) return valor;
    return lerCampoDeBase(valor, representante->nome, saida, ctx);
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

// campo estatico "campo" da classe ou de uma base. "simbolo" recebe o nome da variável global(da classe que declarou o campo).
// Campo estatico não-final é a global escalar "Classe.campo"(registrada em globaisDeclarados): vem em campoGlobalAtual.
inline const CampoEstatico* GeradorIR::buscarEstatico(int idEspaco, const char* campo, std::string& simbolo) {
    for(int id = idEspaco; id >= 0; id = baseDoEspaco(id)) {
        const DeclaracaoEspaco& espaco = *espacos.declaracoes[id];
        for(int i = 0; i < espaco.estaticos.tam; i++) {
            if(strcmp(espaco.estaticos[i].nome, campo) == 0) {
                simbolo = juntar("_estatico_", espaco.nome, "_", campo);
                return &espaco.estaticos[i];
            }
        }
        std::string completo = juntar(espaco.nome, ".", campo);
        if(buscarGlobalEscalar(completo.c_str(), campoGlobalAtual, simbolo)) return &campoGlobalAtual;
    }
    return nullptr;
}

// id da classe de "nomeBase.campo" estatico: "nomeBase" é o nome de uma classe ou uma variável de espaço(sem campo de instância com esse nome). -1 se não for.
inline int GeradorIR::idClasseDoEstatico(const char* nomeBase, const char* campo, ContextoFuncao& ctx) {
    ArgumentoIR variavel;
    if(ctx.variaveisLocais.buscar(nomeBase, &variavel)) {
        if(variavel.idEspaco < 0 || existeCampo(variavel.idEspaco, campo)) return -1;
        return variavel.idEspaco;
    }
    return espacos.buscar(nomeBase);
}

// "nomeBase.campo" é um campo estatico escalar(constante "final" ou global "Classe.campo")?
inline bool GeradorIR::localizarEstatico(const char* nomeBase, const char* campo, ContextoFuncao& ctx, std::string& simbolo, const CampoEstatico** estatico) {
    int id = idClasseDoEstatico(nomeBase, campo, ctx);
    if(id < 0) return false;
    *estatico = buscarEstatico(id, campo, simbolo);
    return *estatico != nullptr;
}

// "nomeBase.campo" estatico que é array ou espaço por valor: vincularGlobais já ligou a global a um slot chamado "Classe.campo"(sobe pelas bases).
inline bool GeradorIR::localizarGlobalDeClasse(const char* nomeBase, const char* campo, ContextoFuncao& ctx, ArgumentoIR* resultado) {
    int id = idClasseDoEstatico(nomeBase, campo, ctx);
    for(int i = id; i >= 0; i = baseDoEspaco(i)) {
        std::string completo = juntar(espacos.declaracoes[i]->nome, ".", campo);
        if(ctx.variaveisLocais.buscar(completo.c_str(), resultado)) return true;
    }
    return false;
}

// guarda a variável global na lista que vai pro ProgramaIR(só as usadas são emitidas, sem repetir).
inline void GeradorIR::registrarGlobalUsada(const std::string& simbolo, int largura, long valorInicial) {
    if(temGlobal(globais, simbolo)) return;
    VariavelGlobalIR global;
    global.simbolo = strdup(simbolo.c_str());
    global.largura = largura;
    global.valorInicial = valorInicial;
    globais.empurrar(global);
}

// coloca o endereço da variável global num slot novo(mesmo caminho do endereço de um texto literal) e devolve um REGISTRADOR que serve de base pra
// LEITURA_INDEXADA/ESCRITA_INDEXADA com índice 0.
inline ArgumentoIR GeradorIR::enderecoDeGlobal(const std::string& simbolo, const CampoEstatico& estatico, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    int largura = larguraDoTipo(estatico.tipo);
    registrarGlobalUsada(simbolo, largura, estatico.valorInicial);
    ArgumentoIR textoSimbolo;
    textoSimbolo.tipo = ArgumentoIR::Tipo::SIMBOLO_TEXTO;
    textoSimbolo.simbolo = strdup(simbolo.c_str());
    textoSimbolo.imediato = 0;
    textoSimbolo.larguraBytes = 8;
    textoSimbolo.ehPonteiro = true;
    int slot = ctx.variaveisLocais.proximoSlot++;
    empurrarReatribuicao(saida, slot, textoSimbolo, 8);

    ArgumentoIR endereco = argumentoSlotLargura(slot, 8);
    endereco.ehPonteiro = true;
    endereco.larguraElemento = largura;
    return endereco;
}

// "Classe.campo" estatico como valor de leitura: LEITURA_INDEXADA no endereço da variável global, igual a um campo de instância.
inline ArgumentoIR GeradorIR::resolverAcessoEstatico(const std::string& simbolo, const CampoEstatico& estatico, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(estatico.ehFinal) return constanteDoTipo(estatico.valorInicial, estatico.tipo); // constante: sem global, sem leitura
    ArgumentoIR endereco = enderecoDeGlobal(simbolo, estatico, saida, ctx);
    int slot = ctx.variaveisLocais.proximoSlot++;
    empurrarLeituraIndexada(saida, slot, endereco, imediatoInt(0));
    return argumentoSlot(slot, estatico.tipo);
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

// posição(em bytes, a partir do endereço base) e tipo do campo "campo" do espaço "idEspaco". Os campos da base vêm primeiro(mesmas posições na derivada)
// e cada campo é alinhado à própria largura, então a posição é múltipla da largura: dá pra reusar LEITURA_INDEXADA/ESCRITA_INDEXADA com índice = pos / largura.
inline void GeradorIR::posicaoDoCampo(int idEspaco, const char* campo, int* posSaida, TipoVariavel* tipoSaida) {
    int total = totalCampos(idEspaco);
    int pos = tamCabecalho(idEspaco); // com tabela, os campos começam depois do ponteiro(posição 0)
    for(int i = 0; i < total; i++) {
        const CampoEspaco& atual = campoDoIndice(idEspaco, i);
        int largura = larguraDoTipo(atual.tipo);
        pos = ((pos + largura - 1) / largura) * largura;
        if(strcmp(atual.nome, campo) == 0) {
            *posSaida = pos;
            *tipoSaida = atual.tipo;
            return;
        }
        pos += largura;
    }
    falhar("Espaço '", espacos.declaracoes[idEspaco]->nome, "' não tem o campo '", campo, "'");
}

// tamanho total em bytes do espaço(com os campos da base), arredondado pro maior alinhamento entre os campos.
inline int GeradorIR::tamDoEspaco(int idEspaco) {
    int total = totalCampos(idEspaco);
    int pos = tamCabecalho(idEspaco);
    int maiorLargura = pos > 0 ? 8 : 1;
    for(int i = 0; i < total; i++) {
        int largura = larguraDoTipo(campoDoIndice(idEspaco, i).tipo);
        pos = ((pos + largura - 1) / largura) * largura + largura;
        if(largura > maiorLargura) maiorLargura = largura;
    }
    return ((pos + maiorLargura - 1) / maiorLargura) * maiorLargura;
}

// id do espaço apontado pelo campo "Nome* campo" (ou -1 se o campo não aponta pra espaço).
inline int GeradorIR::idEspacoDoCampo(int idEspaco, const char* campo) {
    int total = totalCampos(idEspaco);
    for(int i = 0; i < total; i++) {
        const CampoEspaco& atual = campoDoIndice(idEspaco, i);
        if(strcmp(atual.nome, campo) != 0) continue;
        if(!atual.nomeEspaco) return -1;
        return obterIdEspaco(atual.nomeEspaco);
    }
    return -1;
}

// lê o campo "campo" do espaço cujo endereço base está em "base": emite LEITURA_INDEXADA num slot novo e devolve REGISTRADOR com a largura e o sinal
// do campo. Campo "Nome*" devolve o idEspaco, pra permitir a.b.c.
inline ArgumentoIR GeradorIR::lerCampoDeBase(const ArgumentoIR& base, const char* campo, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(base.idEspaco < 0) falhar("O valor à esquerda de '.", campo, "' não é um espaço, não tem campos");
    int posCampo;
    TipoVariavel tipoCampo;
    posicaoDoCampo(base.idEspaco, campo, &posCampo, &tipoCampo);
    int largura = larguraDoTipo(tipoCampo);

    int slot = ctx.variaveisLocais.proximoSlot++;
    ArgumentoIR ponteiro = copiarArgumento(base);
    ponteiro.larguraElemento = largura;
    empurrarLeituraIndexada(saida, slot, ponteiro, imediatoInt(posCampo / largura));

    ArgumentoIR referenciaSlot = argumentoSlot(slot, tipoCampo);
    if(tipoCampo == TipoVariavel::ESPACO_PONTEIRO) {
        referenciaSlot.idEspaco = idEspacoDoCampo(base.idEspaco, campo);
    }
    return referenciaSlot;
}

// "Interface.iid": endereço de um array de 2 longos no .data com o IID da interface(emitido uma vez por interface)
inline ArgumentoIR GeradorIR::enderecoDoIid(int idEspaco, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    const DeclaracaoEspaco& espaco = *espacos.declaracoes[idEspaco];
    std::string simbolo = juntar("_iid_", espaco.nome);
    if(!temGlobal(globais, simbolo)) {
        VariavelGlobalIR global;
        global.simbolo = strdup(simbolo.c_str());
        global.largura = 8;
        global.valorInicial = 0;
        global.ehArray = true;
        global.quantidade = 2;
        global.totalValores = 2;
        global.valores = (long*)malloc(sizeof(long) * 2);
        global.valores[0] = espaco.iid0;
        global.valores[1] = espaco.iid1;
        globais.empurrar(global);
    }
    CampoEstatico campo;
    campo.tipo = TipoVariavel::LONGO_PONTEIRO;
    campo.nome = nullptr;
    campo.valorInicial = 0;
    campo.ehFinal = false;
    return enderecoDeGlobal(simbolo, campo, saida, ctx);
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

// resolve "nome.campo" (ou "qualquer.coisa.campo") como valor de leitura. "nome" pode ser um espaço por valor ou um parâmetro/variável "Nome*": nos dois o
// slot guarda o endereço base, então o acesso é o mesmo.
inline ArgumentoIR GeradorIR::resolverAcessoCampo(const Expressao& expressao, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(expressao.esquerda->tipo != Expressao::Tipo::IDENTIFICADOR) {
        ArgumentoIR baseComposta = resolverExpressao(*expressao.esquerda, saida, ctx);
        return lerCampoDeBase(baseComposta, expressao.valor, saida, ctx);
    }
    if(strcmp(expressao.valor, "iid") == 0) {
        ArgumentoIR variavelIid;
        int idIid = espacos.buscar(expressao.esquerda->valor);
        if(idIid >= 0 && espacos.declaracoes[idIid]->temIid && !ctx.variaveisLocais.buscar(expressao.esquerda->valor, &variavelIid)) {
            return enderecoDoIid(idIid, saida, ctx);
        }
    }
    std::string simbolo;
    const CampoEstatico* estatico = nullptr;
    if(localizarEstatico(expressao.esquerda->valor, expressao.valor, ctx, simbolo, &estatico)) {
        ArgumentoIR valorEstatico = resolverAcessoEstatico(simbolo, *estatico, saida, ctx);
        if(estatico->tipo == TipoVariavel::ESPACO_PONTEIRO && estatico->nome) valorEstatico.idEspaco = idEspacoDaGlobal(estatico->nome); // "Classe.ptr.campo" e "Classe.ptr.metodo()"
        return valorEstatico;
    }
    ArgumentoIR globalDaClasse;
    if(localizarGlobalDeClasse(expressao.esquerda->valor, expressao.valor, ctx, &globalDaClasse)) return globalDaClasse; // array ou espaço por valor
    ArgumentoIR base;
    ArgumentoIR esteBase;
    bool achouBase = ctx.variaveisLocais.buscar(expressao.esquerda->valor, &base);
    if(!achouBase && ctx.variaveisLocais.buscar("este", &esteBase) && esteBase.idEspaco >= 0 && existeCampo(esteBase.idEspaco, expressao.esquerda->valor)) {
        // "p.campo" com "p" campo de "este": vira "este.p.campo"
        base = lerCampoDeBase(esteBase, expressao.esquerda->valor, saida, ctx);
        achouBase = true;
    }
    if(!achouBase) achouBase = baseGlobalDeEspaco(expressao.esquerda->valor, base, saida, ctx);
    if(!achouBase) {
        if(espacos.buscar(expressao.esquerda->valor) >= 0) {
            falhar("Classe '", expressao.esquerda->valor, "' não tem o campo estatico '", expressao.valor, "'");
        }
        falhar("Variável '", expressao.esquerda->valor, "' não foi declarada");
    }
    if(base.idEspaco < 0) falhar("Variável '", expressao.esquerda->valor, "' não é um espaço, não tem campos");
    return lerCampoDeBase(base, expressao.valor, saida, ctx);
}

// emite ESCRITA_INDEXADA de "valor" no campo(posCampo, tipoCampo) do espaço cujo endereço base está em "base". Usada pela lista de
// inicialização e por "nome.campo = expr;". Imediato é montado direto na largura do campo; registrador mantém a largura de origem.
inline void GeradorIR::emitirEscritaCampo(const ArgumentoIR& base, int posCampo, TipoVariavel tipoCampo, ArgumentoIR valor, Vetor<ComandoIR>& saida) {
    int largura = larguraDoTipo(tipoCampo);
    if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) valor.larguraBytes = largura;
    ArgumentoIR ponteiro = copiarArgumento(base);
    ponteiro.larguraElemento = largura;
    empurrarEscritaIndexada(saida, ponteiro, imediatoInt(posCampo / largura), valor);
}

// grava "valor"(já resolvido) em "nome.campo": campo estático(global) ou de instância(base + posição).
inline ArgumentoIR GeradorIR::gravarEmCampo(const char* nome, const char* campo, ArgumentoIR valor, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    std::string simbolo;
    const CampoEstatico* estatico = nullptr;
    if(localizarEstatico(nome, campo, ctx, simbolo, &estatico)) {
        if(estatico->ehFinal) falhar("'", nome, ".", campo, "' é final e não pode ser alterado");
        ArgumentoIR endereco = enderecoDeGlobal(simbolo, *estatico, saida, ctx);
        if(estatico->tipo == TipoVariavel::ESPACO_PONTEIRO && estatico->nome && valor.tipo == ArgumentoIR::Tipo::REGISTRADOR && valor.idEspaco >= 0 && !ehSubespaco(valor.idEspaco, idEspacoDaGlobal(estatico->nome))) {
            falhar("'", nome, ".", campo, "' recebe um ponteiro de outro espaço");
        }
        valor = valorRepresentante(valor, estatico->tipo, saida, ctx);
        valor = converterParaTipo(valor, tipoEhFlutuante(estatico->tipo), larguraDoTipo(estatico->tipo), saida, ctx);
        if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) valor.larguraBytes = larguraDoTipo(estatico->tipo);
        emitirEscritaCampo(endereco, 0, estatico->tipo, valor, saida);
        return valor;
    }
    ArgumentoIR globalDaClasse;
    if(localizarGlobalDeClasse(nome, campo, ctx, &globalDaClasse)) {
        // campo estatico por valor("estatico Nome x;"): mesma regra de gravarEmVariavel numa variável por valor. Array não é atribuível
        int idDestino = globalDaClasse.idEspaco;
        if(idDestino < 0) falhar("'", nome, ".", campo, "' é array e não pode ser atribuído");
        if(valor.tipo == ArgumentoIR::Tipo::REGISTRADOR && valor.idEspaco >= 0 && valor.idEspaco != idDestino) {
            falhar("'", nome, ".", campo, "' só pode receber um espaço do mesmo tipo");
        }
        if(valor.tipo == ArgumentoIR::Tipo::REGISTRADOR && valor.idEspaco == idDestino) {
            if(valor.registrador == globalDaClasse.registrador) return valor; // x = x
            emitirLiberar(globalDaClasse, idDestino, saida);
            if(valor.ehTemporario) moverEspaco(valor, globalDaClasse, idDestino, saida, ctx);
            else copiarObjeto(valor, globalDaClasse, idDestino, saida, ctx);
            return valor;
        }
        emitirLiberar(globalDaClasse, idDestino, saida);
        emitirCriar(globalDaClasse, valor, idDestino, saida);
        return valor;
    }
    ArgumentoIR base;
    ArgumentoIR esteBase;
    bool achouBase = ctx.variaveisLocais.buscar(nome, &base);
    if(!achouBase && ctx.variaveisLocais.buscar("este", &esteBase) && esteBase.idEspaco >= 0 && existeCampo(esteBase.idEspaco, nome)) {
        // "p.campo = e" com "p" campo de "este": vira "este.p.campo = e"
        base = lerCampoDeBase(esteBase, nome, saida, ctx);
        achouBase = true;
    }
    if(!achouBase) achouBase = baseGlobalDeEspaco(nome, base, saida, ctx);
    if(!achouBase) {
        if(espacos.buscar(nome) >= 0) falhar("Classe '", nome, "' não tem o campo estatico '", campo, "'");
        falhar("Variável '", nome, "' não foi declarada");
    }
    if(base.idEspaco < 0) falhar("Variável '", nome, "' não é um espaço, não tem campos");
    return gravarEmCampoBase(base, campo, valor, saida, ctx);
}

// grava "valor"(já resolvido) no campo "campo" do espaço cujo endereço base está em "base".
inline ArgumentoIR GeradorIR::gravarEmCampoBase(const ArgumentoIR& base, const char* campo, ArgumentoIR valor, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    if(base.idEspaco < 0) falhar("O valor à esquerda de '.", campo, "' não é um espaço, não tem campos");
    int posCampo;
    TipoVariavel tipoCampo;
    posicaoDoCampo(base.idEspaco, campo, &posCampo, &tipoCampo);
    valor = valorRepresentante(valor, tipoCampo, saida, ctx);
    valor = converterParaTipo(valor, tipoEhFlutuante(tipoCampo), larguraDoTipo(tipoCampo), saida, ctx);
    if(valor.tipo == ArgumentoIR::Tipo::IMEDIATO) valor.larguraBytes = larguraDoTipo(tipoCampo);
    emitirEscritaCampo(base, posCampo, tipoCampo, valor, saida);
    return valor;
}

// "nome.campo = expr;"
inline void GeradorIR::gerarAtribuicaoCampo(const AtribuicaoCampo& atr, Vetor<ComandoIR>& saida, ContextoFuncao& ctx) {
    ArgumentoIR valor = resolverExpressao(atr.valor, saida, ctx);
    gravarEmCampo(atr.nome, atr.campo, valor, saida, ctx);
}