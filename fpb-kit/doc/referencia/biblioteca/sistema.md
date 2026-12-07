# sistema.fpb

A classe `Sistema`: escrita bruta, relógio, espera e identificadores do processo. Todos os métodos são `estatico`.

```
#incluir "~sistema.fpb"
```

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
