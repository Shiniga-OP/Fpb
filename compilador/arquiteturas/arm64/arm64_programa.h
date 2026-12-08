// compilador/arquiteturas/arm64/arm64_programa.h
#pragma once
#include "arm64.h"

// "op destino, origem, #valor" com qualquer valor positivo: o imediato de add/sub só vai até 4095, ou até 4095 << 12
inline void emitirAddSubImediato(std::ostringstream& saida, const char* op, const char* destino, const char* origem, long valor, const char* rascunho = "x16") {
    if(valor <= 4095) {
        saida << op << " " << destino << ", " << origem << ", #" << valor << "\n";
        return;
    }
    if(valor <= 0xFFFFFF) {
        long alto = valor >> 12;
        long baixo = valor & 0xFFF;
        saida << op << " " << destino << ", " << origem << ", #" << alto << ", lsl #12\n";
        if(baixo) saida << op << " " << destino << ", " << destino << ", #" << baixo << "\n";
        return;
    }
    // acima de 16MB: monta no rascunho e usa a forma com registrador, que aceita sp
    saida << "movz " << rascunho << ", #" << (valor & 0xFFFF) << "\n";
    if((valor >> 16) & 0xFFFF) saida << "movk " << rascunho << ", #" << ((valor >> 16) & 0xFFFF) << ", lsl #16\n";
    if((valor >> 32) & 0xFFFF) saida << "movk " << rascunho << ", #" << ((valor >> 32) & 0xFFFF) << ", lsl #32\n";
    saida << op << " " << destino << ", " << origem << ", " << rascunho << "\n";
}

// operando de memória "[sp, #pos]" pra um ldr/str de "largura" bytes(1, 2, 4 ou 8): o deslocamento imediato vai até 4095 * largura.
// Passou disso, calcula o endereço em x17(rascunho, fora do pool de slots e do x16 do blr) e devolve "[x17]".
inline std::string operandoPilha(std::ostringstream& saida, long pos, int largura) {
    if(pos <= 4095L * largura) return "[sp, #" + std::to_string(pos) + "]";
    emitirAddSubImediato(saida, "add", "x17", "sp", pos, "x17");
    return "[x17]";
}

// sobe "maior" pros bytes de pilha da maior chamada do bloco(e dos aninhados) que passa dos x0-x7/v0-v7 (8 bytes cada)
inline void acumularBytesArgsSaida(const std::vector<ComandoIR>& bloco, int& maior) {
    for(size_t i = 0; i < bloco.size(); i++) {
        const ComandoIR& c = bloco[i];
        if(c.tipo == ComandoIR::Tipo::CHAMADA_FUNCAO_USUARIO) {
            int ints = 0, flus = 0, pilha = 0;
            for(size_t a = 0; a < c.chamadaFuncaoUsuario.argumentos.size(); a++) {
                if(c.chamadaFuncaoUsuario.argumentos[a].ehFlutuante) { if(flus++ >= 8) pilha++; }
                else { if(ints++ >= 8) pilha++; }
            }
            if(pilha * 8 > maior) maior = pilha * 8;
        }
        paraCadaFilho(c, [&maior](const std::vector<ComandoIR>& filho) { acumularBytesArgsSaida(filho, maior); });
    }
}

// bytes de pilha que a MAIOR chamada do bloco precisa pra args alem de x0-x7/v0-v7 (8 bytes cada)
inline int bytesArgsSaida(const std::vector<ComandoIR>& bloco) {
    int maior = 0;
    acumularBytesArgsSaida(bloco, maior);
    return maior;
}

// contexto de uma função @excecao: x0..x30, ELR_EL1 e SPSR_EL1(272 bytes), salvo antes de qualquer outra coisa.
// Não salva v0..v31: um tratador que usa flutuante suja os do código interrompido.
inline void emitirSalvarContextoExcecao(std::ostringstream& saida) {
    saida << "sub sp, sp, #272\n";
    for(int r = 0; r < 30; r += 2) saida << "stp x" << r << ", x" << r + 1 << ", [sp, #" << r * 8 << "]\n";
    saida << "str x30, [sp, #240]\n";
    saida << "mrs x9, elr_el1\n";
    saida << "mrs x10, spsr_el1\n";
    saida << "stp x9, x10, [sp, #256]\n\n";
}

// desfaz emitirSalvarContextoExcecao e volta ao código interrompido(eret no lugar do ret)
inline void emitirRestaurarContextoExcecao(std::ostringstream& saida) {
    saida << "ldp x9, x10, [sp, #256]\n";
    saida << "msr elr_el1, x9\n";
    saida << "msr spsr_el1, x10\n";
    saida << "ldr x30, [sp, #240]\n";
    for(int r = 28; r >= 0; r -= 2) saida << "ldp x" << r << ", x" << r + 1 << ", [sp, #" << r * 8 << "]\n";
    saida << "add sp, sp, #272\n";
    saida << "eret\n\n";
}

// argc/argv/env do inicio: lidos da pilha do processo, antes do frame mexer no sp
inline void emitirArgumentosInicio(std::ostringstream& saida, int total) {
    if(total == 0) return;
    saida << "ldr x0, [sp]\n";
    if(total >= 2) saida << "add x1, sp, #8\n";
    if(total >= 3) {
        saida << "add x2, x1, x0, lsl #3\n";
        saida << "add x2, x2, #8\n";
    }
}

inline std::string ARM64::gerarAssembly(const ProgramaIR& programa) {
    std::ostringstream saida;

    for(size_t i = 0; i < programa.funcoes.size(); i++) {
        const FuncaoIR& f = programa.funcoes[i];
        if(programa.ehBibli || f.ehExportada || f.ehInicio) saida << ".global " << f.nome << "\n.type " << f.nome << ", %function\n";
        // iniciador da biblioteca: escondido, senão a .init_array de uma .so poderia resolver pro _iniciar_globais de outra(ou do executável)
        if(f.ehIniciador) saida << ".hidden " << f.nome << "\n";
    }
    saida << ".section .rodata\n";
    for(size_t i = 0; i < programa.dados.size(); i++) {
        const DadoEstaticoIR& dado = programa.dados[i];
        saida << dado.simbolo << ": .asciz \"" << escaparParaAsm(dado.valor.c_str(), (int)dado.valor.size()) << "\"\n";
    }
    if(!programa.globais.empty()) {
        bool temBss = false;
        saida << "\n.section .data\n";
        for(size_t i = 0; i < programa.globais.size(); i++) {
            const VariavelGlobalIR& global = programa.globais[i];
            if(global.ehArray && global.valores.empty() && !global.ehTabela) {
                temBss = true;
                continue;
            }
            const char* diretiva = global.largura == 1 ? ".byte" : global.largura == 2 ? ".hword" : global.largura == 4 ? ".word" : ".quad";
            saida << ".weak " << global.simbolo << "\n";
            saida << ".hidden " << global.simbolo << "\n";
            saida << ".balign " << (global.alinhamento > global.largura ? global.alinhamento : global.largura) << "\n";
            if(global.ehTabela) {
                // tabela de métodos: o endereço de cada função é constante de link(relocação em PIE), não precisa gravar em _iniciar_globais
                saida << global.simbolo << ":\n";
                for(size_t k = 0; k < global.simbolosValores.size(); k++) {
                    if(!global.simbolosValores[k].empty()) saida << ".quad " << global.simbolosValores[k] << "\n";
                    else saida << ".quad 0\n";
                }
                continue;
            }
            if(!global.ehArray) {
                saida << global.simbolo << ": " << diretiva << " " << global.valorInicial << "\n";
                continue;
            }
            saida << global.simbolo << ":\n";
            for(size_t k = 0; k < global.valores.size(); k++) {
                if(!global.simbolosValores.empty() && k < global.simbolosValores.size() && !global.simbolosValores[k].empty())
                    saida << ".quad " << global.simbolosValores[k] << "\n";
                else
                    saida << diretiva << " " << global.valores[k] << "\n";
            }
            int restante = global.quantidade - (int)global.valores.size();
            if(restante > 0) saida << ".zero " << (long)restante * global.largura << "\n";
        }
        if(temBss) {
            saida << "\n.section .bss\n";
            for(size_t i = 0; i < programa.globais.size(); i++) {
                const VariavelGlobalIR& global = programa.globais[i];
                if(!global.ehArray || !global.valores.empty() || global.ehTabela) continue;
                saida << ".weak " << global.simbolo << "\n";
                saida << ".hidden " << global.simbolo << "\n";
                saida << ".balign " << (global.alinhamento > global.largura ? global.alinhamento : global.largura) << "\n";
                saida << global.simbolo << ": .zero " << (long)global.quantidade * global.largura << "\n";
            }
        }
    }
    bool usaExcecao = false;
    for(size_t i = 0; i < programa.funcoes.size(); i++) {
        if(programa.funcoes[i].usaExcecao) usaExcecao = true;
    }
    if(usaExcecao) {
        const char* nomesExcecao[] = {"_excecao_topo", "_excecao_atual"};
        saida << "\n.section .bss\n";
        for(const char* nomeExcecao : nomesExcecao) {
            saida << ".weak " << nomeExcecao << "\n.hidden " << nomeExcecao << "\n.balign 8\n" << nomeExcecao << ": .zero 8\n";
        }
    }
    saida << "\n.section .text\n";
    for(size_t i = 0; i < programa.funcoes.size(); i++) {
        const FuncaoIR& funcao = programa.funcoes[i];
        funcaoAtual = &funcao;
        saida << funcao.nome << ":\n";

        int registradoresUsados[TOTAL_REGISTRADORES_FISICOS];
        int totalRegistradoresUsados;
        calcularRegistradoresUsados(funcao, registradoresUsados, &totalRegistradoresUsados);
        // espaco extra no frame pra salvar cada callee-saved usado(16
        // bytes por par, igual stp/ldp de x29/x30: arredonda pra cima
        // se for impar, mantendo o sp alinhado a 16 como a AAPCS64 exige).
        int espacoChamadaSalva = ((totalRegistradoresUsados + 1) / 2) * 16;

        // tamanho do frame desta funcao: 16 bytes fixos pra x29/x30(registrador link, necessario porque o corpo pode chamar outras funcoes via 'bl', o que sobrescreve x30), mais 16 bytes por
        // slot(8 usados + 8 de espaço, mantendo o sp alinhado a 16 como a AAPCS64 exige), mais espacoChamadaSalva(callee-saved usados por esta funcao, ver acima). Slot inclui parametros e variaveis
        // locais declaradas no corpo, nessa ordem(totalSlots >= totalParametros). Slots que ganharam registrador fisico
        // via "liberacao por ultimo uso" nao usam esse espaço pra leitura/escrita normal, mas o espaço continua reservado
        // no frame(simplifica o calculo de tamFrame e mantem os indices de slot estaveis).
        // layout do frame (do sp pra cima): x29/x30 em 0, callee-saved em 16,
        // slots depois deles, arrays por ultimo. Tudo que usa stp/ldp (alcance
        // maximo 504) fica nos primeiros bytes, longe do tamanho dos slots.
        int bytesSaida = (bytesArgsSaida(funcao.instrucoes) + 15) & ~15;
        int posFp = bytesSaida;
        int posSalvos = bytesSaida + 16;
        baseSlots = posSalvos + espacoChamadaSalva;
        baseArrays = baseSlots + funcao.totalSlots * 16;
        int tamFrame = baseArrays + funcao.bytesArrays;
        tamFrame = (tamFrame + 15) & ~15; // sp sempre alinhado a 16, mesmo com array de tamanho impar

        // 'inicio' tambem precisa de frame (slots e arrays moram em [sp, ...]),
        // mas nao salva x29/x30 nem callee-saved: ninguem espera nada de volta.
        if(funcao.ehNua) {
            if(bytesSaida > 0 || funcao.bytesArrays > 0) throw std::runtime_error("Função '" + funcao.nome + "' é @nua: não pode usar array nem passar argumentos pela pilha");
        } else {
            if(funcao.ehExcecao) emitirSalvarContextoExcecao(saida);
            if(funcao.ehInicio) emitirArgumentosInicio(saida, funcao.totalParametros);
            emitirAddSubImediato(saida, "sub", "sp", "sp", tamFrame);
        }
        if(!funcao.ehInicio && !funcao.ehNua) {
            saida << "stp x29, x30, [sp, #" << posFp << "]\n";
            saida << "add x29, sp, #" << posFp << "\n";
            emitirPuxarPegarSalvo(saida, registradoresUsados, totalRegistradoresUsados, posSalvos, true);
            // materializa cada parametro recebido em x0..x5 no seu slot
            // logico: se o slot ganhou registrador fisico(liberacao por
            // ultimo uso), move pra la; senao grava na pilha como antes.
            // A partir daqui, nenhum uso do parametro confia mais no
            // registrador original x0-x5(pode ser sujado por qualquer chamada dentro do corpo).
            // inteiros e ponteiros chegam em x0..x7 e flutuantes em s0..s7/d0..d7, com contadores independentes(AAPCS64)
            int totalInteiros = 0;
            int totalFlutuantes = 0;
            int totalPilha = 0;
            for(int p = 0; p < funcao.totalParametros; p++) {
                int largura = funcao.parametrosLargura[p];
                bool flu = funcao.parametrosFlutuante[p];
                int& contador = flu ? totalFlutuantes : totalInteiros;
                if(contador >= 8) {
                    contador++;
                    // args alem do 8o ficam logo acima do frame, na area de saida do chamador
                    int posArg = tamFrame + totalPilha++ * 8;
                    std::string operandoArg = operandoPilha(saida, posArg, 8);
                    saida << "ldr x9, " << operandoArg << "\n";
                    emitirGravarSlot(saida, "x9", p, largura);
                } else if(flu) {
                    saida << "fmov " << (largura == 4 ? "w9, s" : "x9, d") << totalFlutuantes++ << "\n";
                    emitirGravarSlot(saida, "x9", p, largura);
                } else {
                    std::string registrador = "x" + std::to_string(totalInteiros++);
                    emitirGravarSlot(saida, registrador.c_str(), p, largura);
                }
            }
            saida << "\n";
        }
        if(funcao.ehInicio && !funcao.ehNua) {
            for(int p = 0; p < funcao.totalParametros; p++) {
                std::string registrador = "x" + std::to_string(p);
                emitirGravarSlot(saida, registrador.c_str(), p, funcao.parametrosLargura[p]);
            }
            saida << "\n";
        }
        emitirBlocoComandos(saida, funcao.instrucoes, programa);
        // recebe prologo/epilogo nem "ret". Toda outra funcao pode ser
        // chamada via "bl" e precisa desfazer o frame e retornar.
        if(funcao.ehNua) saida << "_fim_" << funcao.nome << ":\n\n";
        if(!funcao.ehInicio && !funcao.ehNua) {
            // rotulo de fim: alvo de qualquer "retorne" no meio do corpo
            // (inclusive dentro de "se"/"enquanto"), que salta direto pra
            // ca via "b _fim_<nome>" em vez de continuar o resto do corpo.
            // emitido sempre(mesmo que a funcao nao use "retorne" em
            // nenhum ponto), pra manter o calculo do frame/epilogo simples.
            // O restore dos salvo TEM que acontecer aqui(unico
            // ponto de saida), nunca antes: um "retorne" no meio do corpo
            // salta direto pra ca via "b", pulando qualquer codigo entre
            // o retorne e o fim do corpo textual da funcao.
            saida << "_fim_" << funcao.nome << ":\n";
            emitirPuxarPegarSalvo(saida, registradoresUsados, totalRegistradoresUsados, posSalvos, false);
            saida << "ldp x29, x30, [sp, #" << posFp << "]\n";
            emitirAddSubImediato(saida, "add", "sp", "sp", tamFrame);
            if(funcao.ehExcecao) emitirRestaurarContextoExcecao(saida);
            else saida << "ret\n\n";
        }
        funcaoAtual = nullptr;
    }
    // .init_array: o carregador dinâmico chama cada endereço daqui ao carregar a .so, antes de qualquer função exportada ser usada
    for(size_t i = 0; i < programa.funcoes.size(); i++) {
        const FuncaoIR& funcao = programa.funcoes[i];
        if(!funcao.ehIniciador) continue;
        saida << "\n.section .init_array,\"aw\"\n";
        saida << ".balign 8\n";
        saida << ".quad " << funcao.nome << "\n";
    }
    std::string resultado = saida.str();
    return otimizarMovsRedundantes(resultado);
}

// mapa: id abstrato de chamada de sistema -> numero real da chamada de sistema no Linux/ARM64
inline long ARM64::numSistema(ChamadaSistemaId id) {
    switch(id) {
        case ChamadaSistemaId::ESCREVER: return 64;
        case ChamadaSistemaId::SAIR: return 93;
        case ChamadaSistemaId::ALOCAR: return 222; // mmap
        case ChamadaSistemaId::LIBERAR: return 215; // munmap
        case ChamadaSistemaId::ALEATORIO: return 278;
        case ChamadaSistemaId::ABRIR: return 56;
        case ChamadaSistemaId::FECHAR: return 57;
        case ChamadaSistemaId::LER: return 63;
        case ChamadaSistemaId::POSICIONAR: return 62;
        case ChamadaSistemaId::CLONE: return 220; // clone
        case ChamadaSistemaId::FUTEX: return 98;
        case ChamadaSistemaId::SAIR_GRUPO: return 94; // saída em grupo
        case ChamadaSistemaId::RELOGIO: return 113; // obter o tempo do relógio 
        case ChamadaSistemaId::DORMIR: return 101; // dormir em nanos
        case ChamadaSistemaId::PID: return 172; // obter PID
        case ChamadaSistemaId::TID: return 178; // obter TID
        case ChamadaSistemaId::CEDER: return 124;
        case ChamadaSistemaId::EXECUTAR: return 221;
        case ChamadaSistemaId::ESPERAR: return 260;
        case ChamadaSistemaId::CANO: return 59;
        case ChamadaSistemaId::DUPLICAR: return 24;
        case ChamadaSistemaId::REMOVER: return 35; // unlinkat
        case ChamadaSistemaId::LER_LINK: return 78; // readlinkat
        case ChamadaSistemaId::PASTA_ATUAL: return 17; // getcwd
        case ChamadaSistemaId::CRIAR_PASTA: return 34; // mkdirat
        case ChamadaSistemaId::CONTROLAR: return 29; // ioctl
        default: throw std::runtime_error("Arquitetura ARM64: chamada de sistema sem mapeamento");
    }
}

// mapa: id abstrato de instrução crua -> mnemônico ARM64
inline void ARM64::emitirInstrucaoCrua(std::ostringstream& saida, const InstrucaoCrua& instrucao) {
    const char* texto;
    switch(instrucao.id) {
        case InstrucaoId::SAIR_EXCECAO: texto = "eret"; break;
        case InstrucaoId::ESPERAR_INT: texto = "wfi"; break;
        case InstrucaoId::ESPERAR_EVENTO: texto = "wfe"; break;
        case InstrucaoId::SINALIZAR_EVENTO: texto = "sev"; break;
        case InstrucaoId::NADA: texto = "nop"; break;
        case InstrucaoId::BARREIRA_INST: texto = "isb"; break;
        case InstrucaoId::BARREIRA_DADOS: texto = "dsb sy"; break;
        case InstrucaoId::BARREIRA_MEM: texto = "dmb sy"; break;
        case InstrucaoId::LIMPAR_TLB: texto = "tlbi vmalle1"; break;
        case InstrucaoId::LIMPAR_ICACHE: texto = "ic iallu"; break;
        case InstrucaoId::SIS_CHAMADA: texto = "svc #0"; break;
        case InstrucaoId::HIP_CHAMADA: texto = "hvc #0"; break;
        case InstrucaoId::SEG_CHAMADA: texto = "smc #0"; break;
        default: throw std::runtime_error("Arquitetura ARM64: instrução sem mapeamento");
    }
    saida << texto << "\n";
}

// emite cada ComandoIR de um bloco("entao" ou "senao" de um "se");
// usado tanto pelo corpo normal de uma funcao quanto recursivamente
// por blocos de "se" aninhados.
inline void ARM64::emitirBlocoComandos(std::ostringstream& saida, const std::vector<ComandoIR>& bloco, const ProgramaIR& programa) {
    for(size_t i = 0; i < bloco.size(); i++) {
        const ComandoIR& comando = bloco[i];
        if(comando.tipo == ComandoIR::Tipo::CHAMADA_SISTEMA_CRUA) {
            emitirChamadaSistemaCrua(saida, comando.chamadaSistemaCrua);
        } else if(comando.tipo == ComandoIR::Tipo::CHAMADA_FUNCAO_USUARIO) {
            emitirChamadaFuncaoUsuario(saida, comando.chamadaFuncaoUsuario);
        } else if(comando.tipo == ComandoIR::Tipo::SE) {
            emitirSe(saida, comando.instrucaoSe, programa);
        } else if(comando.tipo == ComandoIR::Tipo::ENQUANTO) {
            emitirEnquanto(saida, comando.instrucaoEnquanto, programa);
        } else if(comando.tipo == ComandoIR::Tipo::REATRIBUICAO) {
            emitirReatribuicao(saida, comando.instrucaoReatribuicao);
        } else if(comando.tipo == ComandoIR::Tipo::OPERACAO_ARITMETICA) {
            emitirOperacaoAritmetica(saida, comando.instrucaoOperacaoAritmetica);
        } else if(comando.tipo == ComandoIR::Tipo::LEITURA_INDEXADA) {
            emitirLeituraIndexada(saida, comando.instrucaoLeituraIndexada);
        } else if(comando.tipo == ComandoIR::Tipo::ESCRITA_INDEXADA) {
            emitirEscritaIndexada(saida, comando.instrucaoEscritaIndexada);
        } else if(comando.tipo == ComandoIR::Tipo::ENDERECO_FRAME) {
            emitirEnderecoFrame(saida, comando.instrucaoEnderecoFrame);
        } else if(comando.tipo == ComandoIR::Tipo::ENDERECO_SLOT) {
            emitirEnderecoSlot(saida, comando.instrucaoEnderecoSlot);
        } else if(comando.tipo == ComandoIR::Tipo::CONVERSAO_NUMERICA) {
            emitirConversaoNumerica(saida, comando.instrucaoConversaoNumerica);
        } else if(comando.tipo == ComandoIR::Tipo::REGISTRADOR_SISTEMA) {
            emitirRegistradorSistema(saida, comando.instrucaoRegistradorSistema);
        } else if(comando.tipo == ComandoIR::Tipo::INSTRUCAO_CRUA) {
            emitirInstrucaoCrua(saida, comando.instrucaoCrua);
        } else if(comando.tipo >= ComandoIR::Tipo::TENTAR_ENTRAR) {
            emitirExcecao(saida, comando);
        } else if(comando.tipo == ComandoIR::Tipo::PARE) {
            saida << "b " << rotulosFim.back() << "\n\n";
        } else if(comando.tipo == ComandoIR::Tipo::CONTINUE) {
            saida << "b " << rotulosContinue.back() << "\n\n";
        } else {
            emitirRetorne(saida, comando.instrucaoRetorne);
        }
    }
}