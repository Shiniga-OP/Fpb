# impressao.fpb

Escrita na saída padrão e encerramento do programa.

```
#incluir "~impressao.fpb"
```

Inclui `texs.fpb`, `formato.fpb` e `sischamada.fpb`. Não inclui `mem.fpb`: se o programa usar `Texto` ou `malocar`, inclua `~mem.fpb` também.

Tudo é escrito no descritor 1 (saída padrão) por `#chamada_sistema`, menos as funções `...Erro`, que escrevem no descritor 2 (saída de erro). `escrever`, `escreverint`, `escreverhex` e `escreverhex64` fazem uma escrita cada. `escreverl` e `escreverf` montam o texto num buffer de 512 bytes e o escrevem de uma vez (veja "Uma chamada só").

## Funções

| Função | O que faz |
|---|---|
| `nulo escrever(car* txt)` | escreve o texto, sem quebra de linha |
| `nulo escreverl(car* txt)` | escreve o texto e uma quebra de linha |
| `nulo escreverint(int num)` | escreve um inteiro em decimal |
| `nulo escreverhex(int num)` | escreve 8 dígitos hexadecimais |
| `nulo escreverhex64(longo num)` | escreve 16 dígitos hexadecimais |
| `nulo escreverf(car* fmt, longo... args)` | escreve com formato |
| `nulo escreverErro(car* txt)` | como `escrever`, na saída de erro |
| `nulo escreverlErro(car* txt)` | como `escreverl`, na saída de erro |
| `nulo escreverfErro(car* fmt, longo... args)` | como `escreverf`, na saída de erro |
| `nulo sair(int codigo)` | encerra o programa inteiro com o código de saída dado |

```
escrever("Total: ");
escreverint(42);
escreverl("");
```

O hexadecimal sai em minúsculas, sempre com todos os dígitos (com zeros à esquerda) e sem prefixo `0x`: `escreverhex(255)` escreve `000000ff`.

## `escreverf`

```
escreverf("%t tem %i anos e mede %.2f m\n", "Ana", 30, 1.62);
```

| Marcador | Argumento | Escreve |
|---|---|---|
| `%i` | `int` | inteiro em decimal |
| `%l` | `longo` | inteiro de 64 bits em decimal |
| `%f` | `flu` ou `dobro` | decimal com 6 casas |
| `%.Nf` | `flu` ou `dobro` | decimal com `N` casas (até 18; mais que isso vale 18) |
| `%h` | `int` | 8 dígitos hexadecimais |
| `%H` | `longo` | 16 dígitos hexadecimais |
| `%t` | `car*` | texto |
| `%c` | `car` | um caractere |
| `%%` | nenhum | o próprio `%` |

O formatador em si está em `formato.fpb` (veja `formato.md`), e `Acumulador.addf` usa os mesmos marcadores. Os argumentos extras seguem as regras de parâmetro variádico (veja `funcoes.md`): cada um ocupa 8 bytes, e um `flu` vira `dobro` antes de chegar. Os marcadores, exceto `%%`, consomem os argumentos na ordem.

### Uma chamada só

`escreverl` e `escreverf` juntam tudo num buffer de 512 bytes e o despejam numa escrita só, para que outro processo não escreva no meio da linha.

- Se o resultado cabe em 512 bytes, sai numa única chamada de sistema.
- Se passa de 512, o buffer é despejado e a montagem continua: a saída vira várias escritas, e a atomicidade se perde. A ordem do texto é sempre mantida.
- Um pedaço sozinho maior que 512 bytes (um `%t` longo, por exemplo) é escrito direto, sem passar pelo buffer.

`Acumulado`, `despejar`, `acumular`, `acumular_tex` e `saidaacumulado` são detalhes de implementação desse buffer: não use diretamente. `formatar_hex` vem de `formato.fpb` e pode ser usada (veja `formato.md`).

## `sair`

```
sair(1);
```

Usa `SAIR_GRUPO`: termina todas as linhas de execução do programa, não só a atual. Para terminar só a linha atual, veja `threads.md`.

## Armadilhas

- `escreverf` não confere a quantidade de argumentos: faltar um argumento lê lixo, e sobrar é ignorado.
- Um marcador desconhecido (`%x`) não escreve nada nem consome argumento, mas o caractere é descartado. Um `%` solto no fim do texto é escrito como está.
- O número de casas (`%.2`) só vale para `%f`; nos outros marcadores é ignorado.
- `%i` e `%h` convertem o argumento para `int`: um `longo` grande perde os bits de cima. Para 64 bits, use `%l` ou `%H`.
- `%t` com um ponteiro inválido ou nulo derruba o programa.
- Só existem a saída padrão (1) e a de erro (2): não há função para escolher outro descritor (para isso, `Sistema.escrita` em `sistema.md` ou `Arquivo`).
- `escreverfErro` não quebra a linha sozinho: termine o formato com `\n`.
- `%f` não serve para números acima de cerca de 9 quintilhões (alcance de `longo`).
