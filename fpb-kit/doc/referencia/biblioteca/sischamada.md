# sischamada.fpb

Dá nome aos números de chamada de sistema da linguagem (veja `#chamada_sistema` em `diretivas.md`). São macros, então cada uso vira o número.

```
#incluir "~sischamada.fpb"

#chamada_sistema ESCREVER, 1, "ola\n", 4;
```

## Macros

| Macro | Número | Argumentos | Usada por |
|---|---|---|---|
| `ESCREVER` | 1 | descritor, endereço, quantidade | `impressao.fpb`, `sistema.fpb` |
| `SAIR` | 2 | código | `threads.fpb` (termina só a linha atual) |
| `ALOCAR` | 3 | endereço (`nulo`), tamanho, proteção, opções, descritor, deslocamento | `mem.fpb`, `threads.fpb` |
| `LIBERAR` | 4 | endereço, tamanho | `mem.fpb`, `threads.fpb` |
| `ALEATORIO` | 5 | endereço, quantidade, opções | `mat.fpb` |
| `ABRIR` | 6 | pasta (`-100` = atual), caminho, opções, modo | `arquivos.fpb` |
| `FECHAR` | 7 | descritor | `arquivos.fpb` |
| `LER` | 8 | descritor, endereço, quantidade | `arquivos.fpb`, `texs.fpb` (`ler_car`, que escreve o número `8` direto) |
| `POSICIONAR` | 9 | descritor, deslocamento, origem (0 início, 1 atual, 2 fim) | `arquivos.fpb` |
| `CLONE` | 10 | marcas, pilha, tid do pai, TLS, tid do filho | `threads.fpb`, `sistema.fpb` (`executar`, com a marca `17`, como um `fork`) |
| `FUTEX` | 11 | endereço, operação, valor, e três campos extras | `threads.fpb` |
| `SAIR_GRUPO` | 12 | código | `sair` em `impressao.fpb` (termina o programa inteiro) |
| `RELOGIO` | 13 | relógio (`0` real, `1` monotônico), endereço de `longo[2]` | `sistema.fpb` |
| `DORMIR` | 14 | endereço de `longo[2]` (segundos, nanossegundos), resto (`0`) | `sistema.fpb` |
| `PID` | 15 | nenhum | `sistema.fpb` |
| `TID` | 16 | nenhum | `sistema.fpb` |
| `CEDER` | 17 | nenhum | `sistema.fpb` |
| `EXECUTAR` | 18 | caminho, vetor de argumentos (termina em `0`), vetor de ambiente (termina em `0`) | `sistema.fpb` |
| `ESPERAR` | 19 | pid, endereço de um `int` para o estado, opções (`0`), resto (`0`) | `sistema.fpb` |
| `CANO` | 20 | a documentar | nenhuma biblioteca ainda |
| `DUPLICAR` | 21 | a documentar | nenhuma biblioteca ainda |
| `REMOVER` | 22 | pasta (`-100` = atual), caminho, opções (`0` arquivo, `512` pasta) | `arquivos.fpb` |
| `LER_LINK` | 23 | pasta (`-100` = atual), caminho, buffer, tamanho | `arquivos.fpb` |
| `PASTA_ATUAL` | 24 | buffer, tamanho | `sistema.fpb` |
| `CRIAR_PASTA` | 25 | pasta (`-100` = atual), caminho, permissão | `arquivos.fpb` |
| `CONTROLAR` | 26 | descritor, pedido, argumento | `sistema.fpb` |

O número real de cada chamada no alvo está na tabela de `diretivas.md`.

## Observações

- Os valores `3, 34, -1, 0` que `malocar` passa a `ALOCAR` pedem uma região de leitura e escrita, privada e anônima (sem arquivo por trás).
- `SAIR` e `SAIR_GRUPO` diferem no alcance: `SAIR` termina a linha de execução que a chamou; `SAIR_GRUPO` termina todas, ou seja, o programa.
- Dentro de `#chamada_sistema`, o `id` precisa ser constante: macros servem, variáveis não.
- Não crie macros com esses nomes em programas que incluem a biblioteca: redefinir uma macro com corpo diferente é erro.
