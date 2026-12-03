// util/ligador.h
#pragma once
#include <string>
#include <fstream>
#include <sstream>
#include <filesystem>
#include <cstdlib>
#include <cstring>
#include <elf.h>
#include "config.h"

inline const std::string montador = "as";
inline const std::string ligador = "ld";

inline int executar(const std::string& comando) {
    return std::system(comando.c_str());
}

// lê o PT_INTERP de um ELF 64 bits: o linker dinâmico que o sistema usa pra rodar esse binário.
// Usado no próprio fpbc("/proc/self/exe"): se ele roda aqui, o linker dele serve pros executáveis que ele gera.
// Devolve "" se o binário for estático ou não for ELF 64 bits.
inline std::string descobrirInterprete(const std::string& caminhoElf) {
    std::ifstream arquivo(caminhoElf, std::ios::binary);
    if(!arquivo) return "";
    Elf64_Ehdr cabecalho;
    if(!arquivo.read((char*)&cabecalho, sizeof(cabecalho))) return "";
    if(memcmp(cabecalho.e_ident, ELFMAG, SELFMAG) != 0 || cabecalho.e_ident[EI_CLASS] != ELFCLASS64) return "";
    for(int i = 0; i < cabecalho.e_phnum; i++) {
        Elf64_Phdr programa;
        arquivo.seekg(cabecalho.e_phoff + (std::streamoff)i * cabecalho.e_phentsize);
        if(!arquivo.read((char*)&programa, sizeof(programa))) return "";
        if(programa.p_type == PT_INTERP) {
            std::string caminho(programa.p_filesz, '\0');
            arquivo.seekg(programa.p_offset);
            if(!arquivo.read(&caminho[0], programa.p_filesz)) return "";
            return caminho.c_str();
        }
    }
    return "";
}

// "-L<pasta>" pra cada pasta do LD_LIBRARY_PATH e pra "<pasta do ld>/../lib".
inline std::string descobrirPastasBiblis() {
    std::string resultado;
    const char* ambBiblis = getenv("LD_LIBRARY_PATH");
    if(ambBiblis) {
        std::stringstream fluxo(ambBiblis);
        std::string pasta;
        while(std::getline(fluxo, pasta, ':')) {
            if(!pasta.empty()) resultado += "-L" + pasta + " ";
        }
    }
    const char* ambCaminho = getenv("PATH");
    if(ambCaminho) {
        std::stringstream fluxo(ambCaminho);
        std::string pasta;
        while(std::getline(fluxo, pasta, ':')) {
            if(pasta.empty()) continue;
            std::error_code erro;
            if(!std::filesystem::exists(std::filesystem::path(pasta) / ligador, erro)) continue;
            std::filesystem::path pastaLib = std::filesystem::path(pasta).parent_path() / "lib";
            if(std::filesystem::is_directory(pastaLib, erro)) resultado += "-L" + pastaLib.string() + " ";
            break;
        }
    }
    return resultado;
}

struct ParametrosLigacao {
    bool ehBibli = false;
    bool temExportada = false;
    bool alvoAndroid = false;
    bool usarPie = false;
    std::string interprete; // vazio = descobre sozinho
    std::string pastasExtras; // "-L<pasta> -rpath <pasta> " do "-rota"
    std::string enderecoBase; // vazio = padrão do ld. Senão vira "-Ttext=" no executável
    std::string pastaStubs; // só biblioteca: pasta com os lib<nome>.so vazios(ver criarStubsBibliotecas)
    VetorStr* ligacoes = nullptr; // nomes das "#ligar"
};

// biblioteca(.so): cada "#ligar" vira um lib<nome>.so vazio em "pasta", só pra o ld resolver os "-l" no link.
inline void criarStubsBibliotecas(const std::string& pasta, VetorStr& ligacoes) {
    std::filesystem::create_directories(pasta);
    std::ofstream(pasta + "/vazio.s").close();
    executar(montador + " " + pasta + "/vazio.s -o " + pasta + "/vazio.o");
    for(int i = 0; i < ligacoes.tam; i++) {
        int tam;
        const char* texto = ligacoes.obter(i, &tam);
        std::string nome(texto, tam);
        executar(ligador + " -shared -soname lib" + nome + ".so " + pasta + "/vazio.o -o " + pasta + "/lib" + nome + ".so");
    }
}

// comando completo do ld: executável(-e inicio, linker dinâmico, PIE, rotas) ou biblioteca(-shared contra os stubs).
inline std::string montarComandoLigar(ParametrosLigacao p, const std::string& caminhoObjeto, const std::string& caminhoSaida) {
    std::string comando = ligador + " ";
    if(p.ehBibli) {
        comando += "-shared -z max-page-size=16384 -L" + p.pastaStubs + " --no-as-needed ";
    } else {
        comando += "-e inicio -z max-page-size=16384 ";
        if(!p.enderecoBase.empty()) comando += "-Ttext=" + p.enderecoBase + " ";
        if(p.ligacoes->tam > 0) {
            comando += "--no-as-needed ";
            if(p.alvoAndroid) p.usarPie = true;
            if(p.interprete.empty()) p.interprete = descobrirInterprete("/proc/self/exe");
            if(!p.interprete.empty()) {
                comando += "-dynamic-linker " + p.interprete + " ";
                if(p.interprete.find("linker") != std::string::npos) p.usarPie = true;
            }
            comando += descobrirPastasBiblis() + p.pastasExtras;
        }
        if(p.usarPie) comando += "-pie ";
        if(p.temExportada) comando += "--export-dynamic ";
    }
    for(int i = 0; i < p.ligacoes->tam; i++) {
        int tam;
        const char* texto = p.ligacoes->obter(i, &tam);
        comando += "-l" + std::string(texto, tam) + " ";
    }
    return comando + caminhoObjeto + " -o " + caminhoSaida;
}