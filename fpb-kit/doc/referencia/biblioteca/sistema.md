# sistema.fpb

A classe `Sistema`: escrita bruta, relógio, espera e identificadores do processo. Todos os métodos são `estatico`.

```
#incluir "~sistema.fpb"
```

Inclui `sischamada.fpb`, então as macros de chamada de sistema (`ESCREVER`, `PID`, `LER`...) passam a existir no programa.

## Métodos

| Método | O que faz |
|---|---|
| `nulo Sistema.escrita(car* buffer, int saida, int tam)` | escreve `tam` bytes do `buffer` no descritor `saida` |
| `longo Sistema.nano()` | nanossegundos desde um ponto qualquer; nunca volta atrás |
| `longo Sistema.milis()` | o mesmo, em milissegundos |
| `longo Sistema.horaReal()` | segundos desde 1970 |
| `nulo Sistema.dormir(longo ms)` | pausa o programa por `ms` milissegundos |
| `int Sistema.pid()` | identificador do processo |
| `int Sistema.tid()` | identificador da thread atual |
| `nulo Sistema.ceder()` | oferece o processador a outra thread |
| `longo Sistema.pastaAtual(car* buffer, longo tam)` | grava a pasta atual em `buffer`, com 0 no fim; devolve o tamanho gravado (com o 0), ou negativo em erro |
| `longo Sistema.controlar(int ad, longo pedido, nulo* arg)` | chamada `ioctl`: `pedido` é o número do pedido do driver e `arg` o ponteiro dele |
| `int Sistema.executar(car* cmd)` | roda `cmd` com `/bin/sh -c` e espera terminar; devolve o código de saída (0 a 255), `1` se o filho morreu por sinal, ou `-1` se não conseguiu criar o filho |
| `nulo Sistema.defAmbiente(car** env)` | guarda o vetor de variáveis de ambiente (o terceiro parâmetro de `inicio`) para o filho de `executar` |

```
longo ini = Sistema.milis();
Sistema.dormir(250);
longo gasto = Sistema.milis() - ini; // cerca de 250
```

## Relógios

- `nano` e `milis` usam o relógio monotônico (`RELOGIO` com `1`). Servem para medir intervalos, mas o valor sozinho não significa nada.
- `horaReal` usa o relógio de parede (`RELOGIO` com `0`). Só tem precisão de segundos e pode ser ajustado pelo sistema, inclusive para trás.
- `milis` é `nano() / 1000000`.

## Armadilhas

- `escrita` não devolve nada: não dá para saber se escreveu tudo. Para texto comum, use `impressao.fpb`.
- `escrita` não confere `tam`: um valor maior que o texto lê memória além dele.
- `dormir` não trata `ms` negativo, e não refaz a espera se o sistema a interromper antes do fim.
- Para intervalos, nunca use `horaReal`: use `nano` ou `milis`.
- `ceder` é só uma sugestão ao sistema: não garante que outra thread rode.
- `pastaAtual` falha (negativo) se o caminho não cabe em `tam`. Reserve um buffer grande, como `car[4096]`.
- `controlar` não confere `pedido` nem `arg`: um ponteiro errado para o driver derruba o programa. Devolve o retorno cru do sistema (negativo em erro).
- `executar` usa `CLONE` com `SIGCHLD` (como um `fork`), `EXECUTAR` de `/bin/sh` e `ESPERAR`. A saída do filho vai para a mesma saída do programa, sem buffer: o texto do filho pode aparecer antes de texto que o programa escreveu e ainda não despejou.
- Sem `defAmbiente`, o filho roda com ambiente vazio: o `sh` usa o `PATH` padrão dele, que pode não achar programas fora dos caminhos comuns (no Android, `/bin/sh` pode nem existir). Chame `Sistema.defAmbiente(env)` no começo de `inicio(int argc, car** argv, car** env)`.
- `executar` não confere o comando e não escapa nada: o texto vai inteiro para o `sh`. Não monte `cmd` com texto que veio de fora sem tratar.
