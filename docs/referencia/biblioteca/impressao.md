# impressao.fpb

Escrita na saída padrão e encerramento do programa.

```
#incluir "~impressao.fpb"
```

Tudo é escrito direto no descritor 1 por `#chamada_sistema`, sem área de espera intermediária: cada chamada vira uma escrita no sistema.

## Funções

| Função | O que faz |
|---|---|
| `nulo escrever(car* txt)` | escreve o texto, sem quebra de linha |
| `nulo escreverl(car* txt)` | escreve o texto e uma quebra de linha |
| `nulo escreverint(int num)` | escreve um inteiro em decimal |
| `nulo escreverhex(int num)` | escreve 8 dígitos hexadecimais |
| `nulo escreverhex64(longo num)` | escreve 16 dígitos hexadecimais |
| `nulo escreverf(car* fmt, longo... args)` | escreve com formato |
| `nulo sair(int codigo)` | encerra com o código de saída dado |

```
escrever("Total: ");
escreverint(42);
escreverl("");
```

O hexadecimal sai em minúsculas, sempre com todos os dígitos (com zeros à esquerda) e sem prefixo `0x`: `escreverhex(255)` escreve `000000ff`.

## `escreverf`

```
escreverf("%t tem %i anos e mede %f m\n", "Ana", 30, 1.62);
```

| Marcador | Argumento | Escreve |
|---|---|---|
| `%i` | `int` | inteiro em decimal |
| `%f` | `flu` ou `dobro` | decimal com 6 casas |
| `%h` | `int` | 8 dígitos hexadecimais |
| `%H` | `longo` | 16 dígitos hexadecimais |
| `%t` | `car*` | texto |
| `%c` | `car` | um caractere |
| `%%` | nenhum | o próprio `%` |

Os argumentos extras seguem as regras de parâmetro variádico (veja `funcoes.md`): cada um ocupa 8 bytes, e um `flu` vira `dobro` antes de chegar. Os marcadores consomem os argumentos na ordem.

## `sair`

```
sair(1);
```

Chama a chamada de sistema de saída. Veja o aviso sobre threads em `threads.md`.

## Armadilhas

- `escreverf` não confere a quantidade de argumentos: faltar um argumento lê lixo, e sobrar é ignorado.
- Um marcador desconhecido (`%x`) não escreve nada, mas o caractere é consumido. Um `%` solto no fim do texto é escrito como está.
- `%i` converte o argumento para `int`: um `longo` grande perde os bits de cima. Para 64 bits, use `%H`.
- `%t` com um ponteiro inválido ou nulo derruba o programa.
- Não existe escrita na saída de erro: só o descritor 1.
- `%f` escreve sempre 6 casas e não serve para números acima de cerca de 9 quintilhões (`longo`). Para outras casas, use `dobrotex` (veja `texs.md`).
