// fpbc.cpp
#include <iostream>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <memory>
#include <cstring>
#include <cctype>
#include <unistd.h>
#include <sys/wait.h>
#include "util/diagnostico.h"
#include "util/lexer.h"
#include "util/analisador.h"
#include "util/preprocessador.h"
#include "util/ir/geradorir.h"
#include "util/arquiteturas/arq.h"
#include "util/arquiteturas/arm64/arm64.h"
#include "util/ligador.h"
#include "otimi/registro.h"

// informações:
static std::string versaoAtual = "0.0.2";
#define ARQ_PADRAO "arm64"

#ifdef __ANDROID__
    static std::string sistemaAtual = "Android";
    static std::string alvoPadrao = ARQ_PADRAO "-android";
#elif defined(__linux__)
    static std::string sistemaAtual = "Linux";
    static std::string alvoPadrao = ARQ_PADRAO "-linux";
#elif defined(_WIN32)
    static std::string sistemaAtual = "Windows";
    static std::string alvoPadrao = ARQ_PADRAO "-windows";
#endif

struct Opcoes {
    std::string caminhoFonte;
    std::string alvoCompleto = alvoPadrao;
    std::string caminhoSaida;
    std::string caminhoReal; // caminho real do fonte, pra resolver os #incluir quando a entrada vem da stdin
    std::string interprete; // linker dinâmico do executável. Vazio = descobre sozinho(ver descobrirInterprete)
    std::string pastasExtras;
    std::string enderecoBase; // endereço do .text(-Ttext do ld). Vazio = padrão do ld
    bool manterAsm = false;
    bool usarPie = false;
    bool modoDiag = false;
    int nivelOtimizacao = 0;
    bool otimiVerboso = false;
};

// registro de arquiteturas disponiveis. Para adicionar uma nova arquitetura,
// basta incluir o header dela e adicionar uma linha aqui.
static std::unique_ptr<Arquitetura> obterArquitetura(const std::string& nomeArquitetura) {
    if(nomeArquitetura == "arm64") return std::make_unique<ARM64>();
    return nullptr;
}

static std::string lerArquivo(const std::string& caminho) {
    if(caminho == "-") {
        std::stringstream conteudo;
        conteudo << std::cin.rdbuf();
        return conteudo.str();
    }
    std::ifstream arquivo(caminho);
    if(!arquivo) falhar("Não foi possível abrir o arquivo: ", caminho);
    std::stringstream conteudo;
    conteudo << arquivo.rdbuf();
    return conteudo.str();
}

static int relatar(bool modoDiag, int idPrincipal) {
    if(modoDiag) imprimirDiagnosticosEditor(idPrincipal);
    else imprimirDiagnosticos();
    return diagnosticos().empty() ? 0 : 1;
}

static void imprimirUso() {
    std::cerr << "Uso: fpbc <arquivo.fpb> [--alvo arm64-linux] [-s saida] [-asm] [-pie] [-interp caminho]\n";
    std::cerr << "  -s saida      caminho do executavel final (padrão: nome do fonte sem extensão)\n";
    std::cerr << "  -asm          gera so o .asm, não monta nem linka\n";
    std::cerr << "  -pie          gera executável PIE (necessário pra rodar no Android)\n";
    std::cerr << "  -interp caminho  linker dinâmico do executável (padrão: o mesmo do próprio fpbc)\n";
    std::cerr << "  -diag         só imprime os diagnósticos (linha:colIni:colFim:E:msg, base 0), sem montar nem linkar\n";
    std::cerr << "  --arquivo caminho  caminho real do fonte, pra resolver os #incluir quando a entrada vem da stdin\n";
    std::cerr << "  -base endereco  endereço do .text do executável(ex: 0x40080000)\n";
    std::cerr << "  -rota pasta   pasta de bibliotecas: usada no link e gravada no executável pra achá-las ao rodar\n";
}

// lê os argumentos da linha de comando. Devolve -1 pra seguir com a compilação, ou o código de saída do processo("-v", uso errado).
static int lerOpcoes(int argc, char** argv, Opcoes& opcoes) {
    if(argc < 2) {
        imprimirUso();
        return 1;
    }
    for(int i = 1; i < argc; i++) {
        std::string argumento = argv[i];
        if(argumento == "-v") {
            std::cout <<
            "FPBC — Fácil Programação Baixo nível Compilador" << '\n' <<
            "Versão: v" << versaoAtual << '\n' <<
            "Arquitetura: " << alvoPadrao << '\n' <<
            "Sistema: " << sistemaAtual << '\n' <<
            "Implementação: Foca-do Estúdios\n";
            return 0;
            // assembly:
        } else if(argumento == "--alvo") {
            opcoes.alvoCompleto = argv[++i];
        } else if(argumento == "-s") {
            opcoes.caminhoSaida = argv[++i];
        } else if(argumento == "-asm") {
            opcoes.manterAsm = true;
        } else if(argumento == "-pie") {
            opcoes.usarPie = true;
            // linker:
        } else if(argumento == "-interp") {
            opcoes.interprete = argv[++i];
        } else if(argumento == "-rota") {
            std::string pasta = argv[++i];
            opcoes.pastasExtras += "-L" + pasta + " -rpath " + pasta + " ";
        } else if(argumento == "-base") {
            opcoes.enderecoBase = argv[++i];
        } else if(argumento == "-diag") {
            opcoes.modoDiag = true;
        } else if(argumento == "--arquivo") {
            opcoes.caminhoReal = argv[++i];
            // otimizações:
        } else if(argumento == "-O0") {
            opcoes.nivelOtimizacao = 0;
        } else if(argumento == "-O1") {
            opcoes.nivelOtimizacao = 1;
        } else if(argumento == "-otimi-info") {
            opcoes.otimiVerboso = true;
            // utilitários:
        } else if(argumento == "-" || argumento[0] != '-') {
            opcoes.caminhoFonte = argumento;
        }
    }
    if(opcoes.caminhoFonte.empty()) {
        std::cerr << "Uso: fpbc <arquivo.fpb> ... (faltou o arquivo de entrada; use '-' pra ler da stdin)\n";
        return 1;
    }
    return -1;
}

// macros do alvo(ex: __ARM64__, __LINUX__) que os #se do fonte enxergam. Devolve true se o alvo é Android.
static bool definirMacrosDoAlvo(Preprocessador& preprocessador, const std::string& nomeArquitetura, const std::string& sistemaAlvo) {
    std::string macroArquitetura = "__" + nomeArquitetura + "__";
    for(char& c : macroArquitetura) c = toupper((unsigned char)c);
    preprocessador.defPredefinida(macroArquitetura.c_str(), 1);
    bool alvoAndroid = sistemaAlvo.find("android") != std::string::npos;
    if(alvoAndroid) preprocessador.defPredefinida("__ANDROID__", 1);
    if(alvoAndroid || sistemaAlvo.find("linux") != std::string::npos) preprocessador.defPredefinida("__LINUX__", 1);
    if(sistemaAlvo.find("win") != std::string::npos) preprocessador.defPredefinida("__WIN__", 1);
    return alvoAndroid;
}

int main(int argc, char** argv) {
    Opcoes opcoes;
    int codigo = lerOpcoes(argc, argv, opcoes);
    if(codigo >= 0) return codigo;

    bool lerEntrada = opcoes.caminhoFonte == "-";
    bool executarDepois = lerEntrada && opcoes.caminhoSaida.empty();
    std::string nomeBase = std::filesystem::path(opcoes.caminhoFonte).stem().string();
    if(lerEntrada) nomeBase = (std::filesystem::temp_directory_path() / ("fpbc_" + std::to_string(getpid()))).string();
    std::string caminhoAsm = nomeBase + ".asm";
    std::string caminhoObjeto = nomeBase + ".o";
    std::string caminhoSaida = opcoes.caminhoSaida.empty() ? nomeBase : opcoes.caminhoSaida;
    int idPrincipal = -1;

    try {
        std::string codigoFonte = lerArquivo(opcoes.caminhoFonte);

        std::string caminhoLogico = opcoes.caminhoReal.empty() ? opcoes.caminhoFonte : opcoes.caminhoReal;
        std::string diretorioBase = std::filesystem::path(caminhoLogico).parent_path().string();
        if(diretorioBase.empty()) diretorioBase = ".";

        idPrincipal = RegistroFontes::instancia().registrar(lerEntrada && opcoes.caminhoReal.empty() ? "<stdin>" : caminhoLogico, codigoFonte, false);
        Lexer lexer(codigoFonte.c_str(), idPrincipal);
        auto tokens = lexer.tokenizar();

        // "#alvo" do fonte vale mais que o "--alvo": precisa ser lido antes do pré-processador, que define as macros do alvo
        for(int i = 0; i + 1 < tokens.tam; i++) {
            if(tokens[i].tipo == TipoToken::ALVO && tokens[i + 1].tipo == TipoToken::TEXTO) opcoes.alvoCompleto = tokens[i + 1].valor;
        }
        size_t traco = opcoes.alvoCompleto.find('-');
        std::string nomeArquitetura = opcoes.alvoCompleto.substr(0, traco);
        std::string sistemaAlvo = traco == std::string::npos ? "linux" : opcoes.alvoCompleto.substr(traco + 1);

        Preprocessador preprocessador;
        bool alvoAndroid = definirMacrosDoAlvo(preprocessador, nomeArquitetura, sistemaAlvo);
        tokens = preprocessador.processar(tokens, diretorioBase);

        // o GeradorIR(e o CarregadorBiblis dentro dele) nasce antes do Analisador:
        // as bibliotecas são lidas e os modelos "Nome<...>" expandidos antes do parse do principal.
        GeradorIR geradorIR(diretorioBase, &preprocessador);
        geradorIR.carregador.prepararPrincipal(tokens, diretorioBase);

        Analisador analisador(tokens);
        auto programa = analisador.analisar();
        if(!diagnosticos().empty()) return relatar(opcoes.modoDiag, idPrincipal);
        auto programaIR = geradorIR.gerar(programa);
        
        Otimizador otimizador;
        registrarOtimizacoes(otimizador);
        otimizador.nivel = opcoes.nivelOtimizacao;
        otimizador.verboso = opcoes.otimiVerboso;
        otimizador.executar(programaIR);
        if(opcoes.modoDiag || !diagnosticos().empty()) return relatar(opcoes.modoDiag, idPrincipal);

        // libera memoria manual da AST/tokens(sem RAII, entao liberamos explicitamente)
        programa.liberar();
        for(int i = 0; i < tokens.tam; i++) tokens[i].liberar();
        tokens.liberar();

        auto arquitetura = obterArquitetura(nomeArquitetura);
        if(!arquitetura) {
            std::cerr << "Arquitetura desconhecida: " << nomeArquitetura << "\n";
            return 1;
        }
        std::ofstream(caminhoAsm) << arquitetura->gerarAssembly(programaIR);

        ParametrosLigacao ligacao;
        ligacao.ehBibli = programaIR.ehBibli;
        for(int i = 0; i < programaIR.funcoes.tam; i++) {
            if(programaIR.funcoes[i].ehExportada) ligacao.temExportada = true;
        }
        programaIR.liberar();

        if(executar(montador + " " + caminhoAsm + " -o " + caminhoObjeto) != 0) {
            std::cerr << "Falha ao montar (as) o arquivo " << caminhoAsm << "\n";
            return 1;
        }
        ligacao.alvoAndroid = alvoAndroid;
        ligacao.usarPie = opcoes.usarPie;
        ligacao.enderecoBase = opcoes.enderecoBase;
        ligacao.interprete = opcoes.interprete;
        ligacao.pastasExtras = opcoes.pastasExtras;
        ligacao.ligacoes = &geradorIR.ligacoes;
        if(ligacao.ehBibli) {
            ligacao.pastaStubs = nomeBase + "_ligacoes";
            criarStubsBibliotecas(ligacao.pastaStubs, geradorIR.ligacoes);
        }
        if(executar(montarComandoLigar(ligacao, caminhoObjeto, caminhoSaida)) != 0) {
            std::cerr << "Falha ao linkar (ld) o arquivo " << caminhoObjeto << "\n";
            return 1;
        }
        if(ligacao.ehBibli) std::filesystem::remove_all(ligacao.pastaStubs);
        if(!opcoes.manterAsm) std::filesystem::remove(caminhoAsm);
        std::filesystem::remove(caminhoObjeto);

        if(executarDepois) {
            int status = executar(caminhoSaida);
            std::filesystem::remove(caminhoSaida);
            return WIFEXITED(status) ? WEXITSTATUS(status) : 1;
        }
        return 0;
    } catch(const ErroCompilacao& e) {
        // entra na lista junto dos que a recuperação já registrou, pra nenhum se perder
        registrarDiagnostico(e);
        relatar(opcoes.modoDiag, idPrincipal);
        return 1;
    } catch(const std::exception& e) {
        if(opcoes.modoDiag) {
            registrarDiagnostico(ERRO_SINTAXE, e.what(), idPrincipal, 1, 1, 1);
            relatar(true, idPrincipal);
            return 1;
        }
        imprimirDiagnosticos(); // os já registrados pela recuperação vêm antes do erro que abortou
        imprimirErroSimples(e.what());
        return 1;
    }
}