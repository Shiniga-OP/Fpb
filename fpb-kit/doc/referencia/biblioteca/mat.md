# mat.fpb

A classe `Mat`: números aleatórios e funções matemáticas. Todos os métodos são `estatico`.

```
#incluir "~mat.fpb"
```

## Aleatórios

| Método | Devolve |
|---|---|
| `longo Mat.aleatorio()` | um `longo` aleatório (pode ser negativo) |
| `flu Mat.aleatorioFlu()` | um `flu` em `[0, 1)`, em passos de 2⁻²⁴ |
| `flu Mat.aleatorioEntre(flu a, flu b)` | um `flu` em `[a, b)` |
| `longo Mat.proximo(longo x)` | o próximo valor da sequência xorshift de 64 bits |

Cada chamada de `aleatorio` e `aleatorioFlu` pede 8 bytes de aleatoriedade ao sistema (`ALEATORIO`) e mistura com um passo de `proximo`. Não existe semente nem estado: não dá para repetir uma sequência.

```
flu x = Mat.aleatorioFlu();
flu y = Mat.aleatorioEntre(-1.0, 1.0);
```

## Funções

| Método | Devolve |
|---|---|
| `flu Mat.exp(flu x)` | `e` elevado a `x` |
| `flu Mat.pot2(int k)` | `2` elevado a `k` (`k` pode ser negativo) |
| `flu Mat.raiz(flu x)` | raiz quadrada; vale `0.0` se `x <= 0` |
| `flu Mat.seno(flu x)` | seno de `x`, em radianos |
| `flu Mat.cosseno(flu x)` | cosseno de `x`, em radianos |
| `int Mat.piso(flu x)` | o maior inteiro que não passa de `x` |
| `int Mat.abs(int x)` | valor absoluto |
| `flu Mat.ponto(flu* a, flu* b, int n)` | produto escalar de dois vetores de `n` elementos |

```
flu e = Mat.exp(1.0);       // cerca de 2.718282
flu r = Mat.raiz(2.0);      // cerca de 1.414214
int p = Mat.piso(-2.5);     // -3
flu s = Mat.seno(1.0);      // cerca de 0.841471
flu c = Mat.cosseno(0.0);   // cerca de 1.0
```

`exp` reduz `x` a `k * ln(2) + r`, calcula `e^r` por série de Taylor e multiplica por `2^k`. Os resultados são de `flu` (cerca de 7 dígitos certos).

`seno` reduz `x` ao intervalo `[-pi/2, pi/2]` e calcula a série de Taylor até `x^11`. `cosseno(x)` é `seno(x + pi/2)`.

## Ativações

Pensadas para redes neurais:

| Método | Fórmula |
|---|---|
| `Mat.sigmoide(x)` | `1 / (1 + e^-x)` (calculada de forma estável para `x` grande) |
| `Mat.reLU(x)` | `x` se `x > 0`, senão `0` |
| `Mat.tanh(x)` | `2 * sigmoide(2x) - 1` |

```
flu saida = Mat.sigmoide(Mat.ponto(pesos, entradas, 3));
```

## Armadilhas

- `exp` com `x` acima de cerca de 88 passa do alcance de `flu`.
- `raiz` faz 20 passos de Newton a partir de `x`: boa para valores moderados, imprecisa para valores enormes.
- `abs` só existe para `int`; `piso` devolve `int`, então não serve para valores acima de dois bilhões.
- Não há `tan`, `log` nem potência qualquer.
- `seno` e `cosseno` perdem precisão para `x` com módulo muito grande, porque a redução de ângulo é feita em `flu`. `piso` devolve `int`, então `x` acima de cerca de 2 bilhões de períodos estoura.
- Os métodos são chamados com o nome da classe: `Mat.exp(x)`, nunca `exp(x)`.
