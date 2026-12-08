// compilador/ir/gerador_globais_espaco.h
#pragma once
#include "geradorir.h"

// "estatico Nome[] X = { {a, b}, {c, d} };": array global de espaço por valor.
// A imagem do array é montada em bytes(largura 1) e vai pro .data como qualquer array numérico, sem mexer na emissão.
// Campo numérico/constante já sai pronto na imagem. Texto e "@funcao" não são constantes no .data(PIE):
// são gravados em _iniciar_globais, igual ao "car*[]" que já existe.

inline void gravarBytesNaImagem(std::vector<long>& imagem, int pos, long valor, int largura) {
    for(int b = 0; b < largura; b++) imagem[pos + b] = (long)(((unsigned long)valor >> (8 * b)) & 0xFF);
}

inline bool ehCampoDinamico(const Expressao& e) {
    return e.tipo == Expressao::Tipo::TEXTO_LITERAL || ehEnderecoDeFuncao(e);
}

inline void GeradorIR::registrarArrayEspacoGlobal(const DeclaracaoVariavel& g, const std::string& simbolo, ContextoFuncao& ctx) {
    if(temGlobal(globais, simbolo)) return;
    const std::string& nomeStr = g.nome;
    int id = obterIdEspaco(g.nomeEspaco.c_str());
    if(temTabela(id)) throw std::runtime_error("Variável global '" + nomeStr + "': array de espaço com métodos sobrepostos(tabela) ainda não é suportado");
    if(g.listaInicial.size() > (size_t)g.tamArray) throw std::runtime_error("Variável global '" + nomeStr + "': a lista tem mais itens que o tamanho do array");
    int tamElemento = tamDoEspaco(id);
    int total = g.tamArray * tamElemento;
    int alinhamento = alinhamentoDoEspaco(id);
    VariavelGlobalIR global;
    global.simbolo = simbolo;
    global.largura = 1;
    global.valorInicial = 0;
    global.ehArray = true;
    global.quantidade = total;
    global.alinhamento = g.alinhamento > alinhamento ? g.alinhamento : alinhamento;
    if(!g.listaInicial.empty()) {
        global.valores.resize(total); // zeros, igual ao calloc
    }
    for(size_t j = 0; j < g.listaInicial.size(); j++) {
        const Expressao& item = g.listaInicial[j];
        if(item.tipo != Expressao::Tipo::LISTA) throw std::runtime_error("Variável global '" + nomeStr + "': cada item do array de espaço precisa ser uma lista '{ ... }'");
        if(item.argumentosFuncao.size() > (size_t)totalCampos(id)) throw std::runtime_error("Variável global '" + nomeStr + "': item com mais valores que campos");
        for(size_t k = 0; k < item.argumentosFuncao.size(); k++) {
            const Expressao& valor = item.argumentosFuncao[k];
            if(ehEnderecoDeFuncao(valor)) {
                const DeclaracaoFuncao* declarada = nullptr;
                if(!corposFuncoesUsuario.buscar(valor.esquerda->valor, &declarada)) throw std::runtime_error("Variável global '" + nomeStr + "': a função '" + valor.esquerda->valor + "' não foi declarada");
                continue;
            }
            if(valor.tipo == Expressao::Tipo::TEXTO_LITERAL) continue;
            int pos;
            TipoVariavel tipoCampo;
            posicaoDoCampo(id, campoDoIndice(id, (int)k).nome.c_str(), &pos, &tipoCampo);
            if(tipoCampo == TipoVariavel::ESPACO) throw std::runtime_error("Variável global '" + nomeStr + "': campo de espaço por valor ainda não é suportado na lista");
            // resolverConstante/converterConstante lançam NaoConstanteFinal(não é std::exception): vira erro legível
            long imediato;
            try {
                ArgumentoIR v = converterConstante(resolverConstante(valor, ctx), tipoEhFlutuante(tipoCampo), larguraDoTipo(tipoCampo), ctx);
                imediato = v.imediato;
            } catch(const NaoConstanteFinal&) {
                throw std::runtime_error("Variável global '" + nomeStr + "': os valores da lista precisam ser constantes, texto ou '@funcao'(finais só se declarados antes do array)");
            }
            gravarBytesNaImagem(global.valores, (int)j * tamElemento + pos, imediato, larguraDoTipo(tipoCampo));
        }
    }
    globais.push_back(std::move(global));
}

// em _iniciar_globais: grava o endereço dos textos e das funções nos campos que o .data não consegue preencher
inline void GeradorIR::iniciarArrayEspacoGlobal(const DeclaracaoVariavel& g, const std::string& simbolo, std::vector<ComandoIR>& saida, ContextoFuncao& ctx) {
    int id = obterIdEspaco(g.nomeEspaco.c_str());
    int tamElemento = tamDoEspaco(id);
    CampoEstatico campoArray = campoDoPonteiroGlobal();
    campoArray.tipo = g.tipo;
    ArgumentoIR enderecoArray = enderecoDeGlobal(simbolo, campoArray, saida, ctx);
    for(size_t j = 0; j < g.listaInicial.size(); j++) {
        const Expressao& item = g.listaInicial[j];
        for(size_t k = 0; k < item.argumentosFuncao.size(); k++) {
            const Expressao& valor = item.argumentosFuncao[k];
            if(!ehCampoDinamico(valor)) continue;
            int pos;
            TipoVariavel tipoCampo;
            posicaoDoCampo(id, campoDoIndice(id, (int)k).nome.c_str(), &pos, &tipoCampo);
            ArgumentoIR resolvido = resolverExpressao(valor, saida, ctx);
            emitirEscritaCampo(enderecoArray, (int)j * tamElemento + pos, tipoCampo, resolvido, saida);
        }
    }
}