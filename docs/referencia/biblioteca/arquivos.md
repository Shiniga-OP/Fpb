# arquivos.fpb

A classe `Arquivo`: abrir e ler arquivos. Só leitura.

```
#incluir "~arquivos.fpb"
```

## Métodos

| Método | O que faz |
|---|---|
| `estatico Arquivo* Arquivo.abrir(car* caminho)` | abre para leitura; devolve `nulo` se falhar |
| `estatico bool Arquivo.existe(car* caminho)` | `verdade` se o arquivo pode ser aberto |
| `longo ler(nulo* buffer, longo tam)` | lê até `tam` bytes; devolve quantos leu |
| `longo tam()` | tamanho do arquivo em bytes |
| `nulo fechar()` | fecha o arquivo |

Campos: `int ad` (o descritor do sistema) e `car* caminho` (o mesmo ponteiro recebido em `abrir`, sem cópia).

## Ler um arquivo inteiro

```
#incluir "~arquivos.fpb"
#incluir "~impressao.fpb"

nulo inicio() {
    Arquivo* a = Arquivo.abrir("dados.txt");
    se(a == nulo) {
        escreverl("não abriu");
        retorne;
    }
    longo n = a.tam();
    car* conteudo = malocar(n + 1);
    longo lidos = a.ler(conteudo, n);
    conteudo[lidos] = 0;

    escreverl(conteudo);

    mliberar(conteudo);
    a.fechar();
    apagar a;
}
```

## Detalhes

- Caminhos relativos valem a partir da pasta atual do programa.
- `ler` devolve `0` no fim do arquivo e um valor negativo em caso de erro. A leitura continua de onde parou: chame de novo para ler o resto.
- `tam` descobre o tamanho indo ao fim e voltando; a posição de leitura não muda.
- `abrir` aloca o objeto com `malocar`: depois de `fechar`, libere com `apagar`.

## Armadilhas

- `fechar` não libera o objeto, e `apagar` não fecha o arquivo. Faça os dois.
- `ler` não coloca o 0 final: se vai tratar como texto, reserve um byte a mais e grave o 0 você mesmo.
- `caminho` não é copiado: o texto precisa continuar vivo enquanto o `Arquivo` for usado.
- Não existe escrita, criação nem remoção de arquivos nesta biblioteca.
- `existe` abre e fecha o arquivo: falha também quando não há permissão de leitura.
