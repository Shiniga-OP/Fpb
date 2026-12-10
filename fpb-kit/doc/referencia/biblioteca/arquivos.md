# arquivos.fpb

A classe `Arquivo`: abrir, ler e escrever arquivos, e operações básicas de pasta.

```
#incluir "~arquivos.fpb"
```

Inclui `mem.fpb`, `texs.fpb` e `sischamada.fpb`.

## Métodos

| Método | O que faz |
|---|---|
| `estatico Arquivo* Arquivo.abrir(car* caminho)` | abre para leitura; devolve `nulo` se falhar |
| `estatico bool Arquivo.existe(car* caminho)` | `verdade` se o arquivo pode ser aberto |
| `longo ler(nulo* buffer, longo tam)` | lê até `tam` bytes; devolve quantos leu |
| `longo tam()` | tamanho do arquivo em bytes |
| `nulo fechar()` | fecha o arquivo |
| `estatico Arquivo* Arquivo.criar(car* caminho)` | cria o arquivo (ou o zera, se já existe) para escrita, com permissão 0644 antes do umask; devolve `nulo` se falhar |
| `bool escrever(nulo* buffer, longo tam)` | grava `tam` bytes, repetindo a escrita se o sistema gravar só uma parte; `falso` em erro |
| `bool escreverTex(car* txt)` | grava um texto terminado em 0, sem o 0 |
| `estatico bool Arquivo.escreverTudo(car* caminho, nulo* dados, longo tam)` | cria, grava e fecha; `falso` em erro |
| `estatico car* Arquivo.lerTudo(car* caminho, longo* tamSaida)` | lê o arquivo inteiro num texto novo terminado em 0; `nulo` se não abrir |
| `estatico car* Arquivo.lerEntrada(longo* tamSaida)` | o mesmo, para tudo o que vier na entrada padrão |
| `estatico car* Arquivo.lerAd(int ad, longo* tamSaida)` | o mesmo, para um descritor qualquer (arquivo, pipe...) |
| `estatico bool Arquivo.ehPasta(car* caminho)` | `verdade` se o caminho é uma pasta |
| `estatico bool Arquivo.remover(car* caminho)` | apaga um arquivo; `falso` em erro |
| `estatico bool Arquivo.removerPasta(car* caminho)` | apaga uma pasta vazia; `falso` em erro |
| `estatico bool Arquivo.criarPasta(car* caminho)` | cria uma pasta com permissão 0777 (antes do umask); `falso` em erro |
| `estatico longo Arquivo.lerLink(car* caminho, car* buffer, longo tam)` | grava o alvo de um link simbólico em `buffer`; devolve os bytes escritos, ou negativo em erro |

Campos: `int ad` (o descritor do sistema) e `car* caminho` (o mesmo ponteiro recebido em `abrir`, sem cópia).

Há também a constante `Arquivo.separador`: 47 (`/`) em Linux e Android, 92 (`\`) em Windows.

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

## Ler e escrever de uma vez

```
longo n = 0;
car* conteudo = Arquivo.lerTudo("dados.txt", @n);
se(conteudo != nulo) {
    escreverl(conteudo);
    mliberar(conteudo);
}

Arquivo.escreverTudo("saida.txt", "ola\n", 4);

Arquivo* a = Arquivo.criar("log.txt");
a.escreverTex("linha 1\n");
a.escreverTex("linha 2\n");
a.fechar();
apagar a;
```

- `lerTudo`, `lerEntrada` e `lerAd` crescem a memória conforme leem, então servem para arquivo sem tamanho conhecido, pipe e entrada padrão. O texto devolvido termina em 0 e se libera com `mliberar`. `tamSaida` pode ser `nulo`; se não for, recebe a quantidade de bytes lidos (sem o 0), o que importa quando o arquivo tem bytes 0 no meio.
- `escreverTudo` não deixa nada aberto, mas não confere se a pasta existe: falha (e devolve `falso`) se o caminho não puder ser criado.

## Detalhes

- Caminhos relativos valem a partir da pasta atual do programa.
- `ler` devolve `0` no fim do arquivo e um valor negativo em caso de erro. A leitura continua de onde parou: chame de novo para ler o resto.
- `tam` descobre o tamanho indo ao fim e voltando; a posição de leitura não muda.
- `abrir` aloca o objeto com `malocar`: depois de `fechar`, libere com `apagar`.

## Armadilhas

- `fechar` não libera o objeto, e `apagar` não fecha o arquivo. Faça os dois.
- `ler` não coloca o 0 final: se vai tratar como texto, reserve um byte a mais e grave o 0 você mesmo.
- `caminho` não é copiado: o texto precisa continuar vivo enquanto o `Arquivo` for usado.
- Não existe anexar ao fim de um arquivo nem abrir para leitura e escrita ao mesmo tempo: `criar` sempre zera o arquivo.
- `criar` devolve um `Arquivo*` com `malocar`: depois de `fechar`, libere com `apagar`, igual a `abrir`.
- `lerTudo` num arquivo grande reserva a memória inteira de uma vez (ela só cresce por dobra): para arquivos enormes, prefira `ler` em pedaços.
- `removerPasta` só apaga pasta vazia, e `remover` não apaga pasta.
- `lerLink` não grava o 0 final: use `tam - 1` e grave o 0 você mesmo, como em `ler`.
- `criarPasta` falha se a pasta já existe.
- `existe` abre e fecha o arquivo: falha também quando não há permissão de leitura.
