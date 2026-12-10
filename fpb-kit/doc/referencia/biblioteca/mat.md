# mat.fpb

A classe `Mat`: números aleatórios e funções matemáticas. Todos os métodos são `estatico`.

```
#incluir "~mat.fpb"
```

Inclui `sischamada.fpb`.

## Aleatórios

| Método | Devolve |
|---|---|
| `longo Mat.aleatorio()` | um `longo` aleatório (pode ser negativo) |
| `flu Mat.aleatorioFlu()` | um `flu` em `[0, 1)`, em passos de 2⁻²⁴ |
| `flu Mat.aleatorioEntre(flu a, flu b)` | um `flu` em `[a, b)` |
| `longo Mat.proximo(longo x)` | o próximo valor de uma sequência do tipo xorshift de 64 bits; `x == 0` é trocado por uma semente fixa |

Cada chamada de `aleatorio` e `aleatorioFlu` pede 8 bytes de aleatoriedade ao sistema (`ALEATORIO`) e mistura com um passo de `proximo`. Não existe semente nem estado: não dá para repetir uma sequência.

```
flu x = Mat.aleatorioFlu();
flu y = Mat.aleatorioEntre(-1.0, 1.0);
```

## Funções

| Método | Devolve |
|---|---|
| `flu Mat.exp(flu x)` | `e` elevado a `x` |
| `flu Mat.pot2(int k)` | `2` elevado a `k` (`k` pode ser negativo; vale até `k` de cerca de 126 em módulo) |
| `dobro Mat.pot10(int n)` | `10` elevado a `n`, por multiplicação: exato até `n = 22`. Para `n <= 0` vale `1.0` |
| `flu Mat.raiz(flu x)` | raiz quadrada; vale `0.0` se `x <= 0` |
| `dobro Mat.seno(dobro x)` | seno de `x`, em radianos |
| `dobro Mat.cosseno(dobro x)` | cosseno de `x`, em radianos |
| `int Mat.piso(dobro x)` | o maior inteiro que não passa de `x` |
| `int Mat.abs(int x)` | valor absoluto |
| `flu Mat.ponto(flu* a, flu* b, int n)` | produto escalar de dois vetores de `n` elementos |

```
flu e = Mat.exp(1.0); // cerca de 2.718282
flu r = Mat.raiz(2.0); // cerca de 1.414214
int p = Mat.piso(-2.5); // -3
dobro s = Mat.seno(1.0); // cerca de 0.841471
dobro c = Mat.cosseno(0.0); // cerca de 1.0
dobro d = Mat.pot10(3); // 1000.0
```

`exp` reduz `x` a `k * ln(2) + r`, calcula `e^r` por série de Taylor e multiplica por `2^k`. Os resultados são de `flu` (cerca de 7 dígitos certos). Antes da conta, `x` é limitado ao intervalo de -87 a 88, para o resultado não estourar o `flu`.

`seno` reduz `x` ao intervalo `[-pi/2, pi/2]` e calcula a série de Taylor até `x^11`, em `dobro`. Como a série para aí, o erro é de cerca de 1e-7, e não da precisão de um `dobro`. `cosseno(x)` é `seno(x + pi/2)`.

`raiz` leva `x` para o intervalo `[1, 4)` multiplicando ou dividindo por 4 (guardando o expoente), faz 6 passos de Newton e devolve o resultado vezes `2^e`.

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

## Bits de flutuantes

Reinterpretam os bits, sem converter o valor:

| Método | Devolve |
|---|---|
| `longo Mat.dobroParaBits(dobro x)` | os 64 bits de um `dobro` |
| `dobro Mat.bitsParaDobro(longo b)` | o `dobro` que tem esses 64 bits |
| `int Mat.fluParaBits(flu x)` | os 32 bits de um `flu` |
| `flu Mat.bitsParaFlu(int b)` | o `flu` que tem esses 32 bits |

```
longo bits = Mat.dobroParaBits(1.0);   // 0x3FF0000000000000
flu um = Mat.bitsParaFlu(0x3F800000);  // 1.0
```

## Armadilhas

- `exp` não estoura: `x` acima de 88 vale como 88, e abaixo de -87 vale como -87. O resultado passa a ser o valor desses limites, não o `e^x` verdadeiro.
- `raiz` devolve `0.0` para `x <= 0`, sem avisar. Para `x` positivo, a normalização mantém a precisão de `flu` em qualquer tamanho.
- `abs` só existe para `int`; `piso` devolve `int`, então não serve para valores acima de dois bilhões.
- Não há `tan`, `log` nem potência qualquer.
- `seno` e `cosseno` perdem precisão para `x` com módulo muito grande, porque `x - k * 2pi` perde dígitos. `piso` devolve `int`, então `x` acima de cerca de 2 bilhões de períodos estoura.
- `proximo` usa `>>` em `longo`, que é aritmético (estende o sinal). Isso não é o xorshift de 64 bits exato, então não conte com o período completo nem com a qualidade estatística dele.
- `tanh` vale `x` quando `|x| < 0.0001`, para evitar o cancelamento da fórmula.
- Os métodos são chamados com o nome da classe: `Mat.exp(x)`, nunca `exp(x)`.
