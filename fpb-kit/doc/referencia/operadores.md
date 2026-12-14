# Operadores

Todos os operadores da linguagem, com precedência e regras de cada um. Os detalhes de tipos e conversões estão em `tipos.md`, e as condições em `comandos.md`.

## Precedência

Do mais fraco ao mais forte, dentro de uma **expressão**:

| Nível | Operadores | Associa |
|---|---|---|
| 1 | `=` (atribuição como valor), `? :` | direita |
| 2 | `\|` | esquerda |
| 3 | `^` | esquerda |
| 4 | `&` | esquerda |
| 5 | `<<` `>>` | esquerda |
| 6 | `+` `-` | esquerda |
| 7 | `*` `/` `%` | esquerda |
| 8 | unários, `@`, `(tipo)`, `.`, `[ ]`, `( )` | |

Dentro de uma **condição** (`se`, `enquanto`, `por` e antes do `?`):

| Nível | Operadores |
|---|---|
| 1 | `\|\|` |
| 2 | `&&` |
| 3 | `!` |
| 4 | `==` `!=` `<` `>` `<=` `>=` (entre duas expressões) |

Parênteses mudam a ordem em qualquer lugar.

## Aritméticos e de bit

`+ - * / % & | ^ << >>`, com as regras de tamanho do resultado, divisão e deslocamento descritas em `tipos.md`. Resumo:

- O resultado tem a maior largura entre os operandos, no mínimo 4 bytes. Nos deslocamentos vale só o lado esquerdo.
- `/` e `%` são com sinal. Dividir por zero encerra o programa com código 1.
- `>>` é aritmético se o lado esquerdo tem sinal, lógico se não tem.
- Quando os dois lados são números, a conta é feita na compilação.
- `flu` e `dobro` só aceitam `+ - * /`.

Como `&`, `|` e `^` são mais fortes que a comparação, `a & 1 == 0` lê-se `(a & 1) == 0`.

## Comparação

`==  !=  <  >  <=  >=`

- São feitas com sinal. Para flutuantes, qualquer comparação com valor não numérico é falsa, exceto `!=`.
- Também valem como valor: `int ok = a == b;` vale 1 se for verdadeira e 0 se for falsa, com tipo `int`. É o mesmo que `a == b ? 1 : 0`.
- Se um dos lados é `flu` ou `dobro`, o outro é convertido.
- Texto literal não pode ser comparado.

### Comparação de ponteiros

Quando **os dois lados** são ponteiros de valor (`int*`, `longo*`, `curto*`, `byte*`, `car*`, `bool*`, `flu*`, `dobro*`, `nulo*`), a comparação é feita pelo **conteúdo**: o compilador lê o elemento para onde cada ponteiro aponta e compara os dois valores. Vale para os seis operadores, e a leitura tem a largura e o sinal do elemento.

```
int[2] a = { 7, 7 };
int* p = a;
int* q = p + 1;
se(p == q) { }
```

Aqui `p == q` é verdadeiro, porque `p[0]` e `q[0]` valem 7, mesmo que os endereços sejam diferentes.

Para comparar os **endereços**, use `@` em um dos lados (ou nos dois, por clareza): `@p == @q` compara onde `p` e `q` apontam, e `@p != @fim` serve de teste de fim de laço.

```
por(; @p != @fim; ++p) {
    se(p == alvo) pare;
}
```

- Não mudam, e comparam o endereço como sempre: `Nome*` (espaço ou classe), `nulo` e qualquer número. `p != nulo` e `se(p)` continuam testando se o ponteiro é nulo.
- Misturar um ponteiro de valor com um número (`p == 5`) também não lê o conteúdo: o ponteiro entra como endereço.
- `nulo*` entra na regra e lê 1 byte por elemento, como em `p[i]` (veja `tipos.md`). Para comparar endereços de `nulo*`, use `@`.
- Os dois lados são lidos antes da comparação. Se o ponteiro não aponta para memória válida, a leitura falha como qualquer `p[0]`.

## Lógicos

| Operador | Significado |
|---|---|
| `&&` | as duas condições verdadeiras |
| `\|\|` | pelo menos uma verdadeira |
| `!` | nega a condição |

`&&` e `||` param assim que o resultado está decidido: em `p != nulo && p.valor > 0`, o campo só é lido se `p` não for nulo.

Os dois também valem como valor, com 1 ou 0: `int ok = a > 0 && b > 0;`.

## Unários

| Forma | Vale |
|---|---|
| `-x` | `0 - x` |
| `~x` | `x ^ -1`: todos os bits invertidos |
| `!x` | 1 se `x` é zero, 0 caso contrário |
| `(tipo)x` | `x` convertido para `tipo` |
| `nulo` | 0 |

Um número negativo escrito direto (`-5`) já é um literal, sem conta.

## Incremento e decremento

| Forma | Vale | Equivale a |
|---|---|---|
| `++x` | o valor novo | `x = x + 1` |
| `--x` | o valor novo | `x = x - 1` |
| `x++` | o valor antigo | `(x = x + 1) - 1` |
| `x--` | o valor antigo | `(x = x - 1) + 1` |

Como comando (inclusive no passo do `por`), `++x;` e `x++;` são equivalentes, porque o valor é descartado.

O destino pode ser uma variável, um campo ou uma posição de array. Se o destino tem chamada de função dentro (`v[f()]++`), é erro, porque seria avaliado duas vezes.

Em um ponteiro, `++p` e `--p` andam um elemento (veja Soma com ponteiros).

## Atribuição

`=` é um operador: `a = b = c = 0` associa à direita e vale o valor gravado.

Os compostos `+=  -=  *=  /=  %=  &=  |=  ^=  <<=  >>=` e `++`/`--` como **comando** equivalem a `x = x OP e`. Só `=`, `++` e `--` funcionam como valor dentro de uma expressão: `y = (x += 1)` não é aceito.

Atribuição de espaço por valor só vale como comando (veja `espacos.md`).

## Ternário

`condicao ? valor1 : valor2` associa à direita. O resultado tem a maior largura dos dois valores (flutuante se algum for), no mínimo 4 bytes. Só o lado escolhido é calculado.

Dentro de uma comparação, o ternário precisa de parênteses: `(a ? b : c) == 1`.

### Ternário constante

Se a condição é uma comparação simples e os dois valores são constantes, o compilador já escolhe o lado na compilação: o ternário vira o próprio valor escolhido, sem desvio nem variável temporária. O tipo é unificado como em um ternário comum.

```
int a = 3 > 2 ? 10 : 20;
int b = !0;
```

Aqui `a` vale 10 e `b` vale 1: `!x` é lido como ternário (`x ? 0 : 1`), então `!0` também é calculado na compilação. Isso permite ternários dentro de `final` e de funções `final` (veja `funcoes.md`).

Se a condição usa `&&` ou `||`, o ternário continua sendo resolvido na execução.

## Endereço

| Forma | Vale |
|---|---|
| `@nome` | o endereço da variável escalar `nome`. Se `nome` é ponteiro ou objeto, vale o conteúdo dele: o endereço para onde ele aponta |
| `@nome.campo` | o endereço do campo dentro do objeto |
| `@a.b.c` | o endereço do campo `c` do espaço `b` que está em `a` (encadeia em qualquer profundidade) |
| `@p[i]` | o endereço do elemento `i`, sem ler o elemento |
| `@funcao` | o endereço da função |
| `@(expr)` | o valor de `expr` tratado como endereço de 8 bytes |

- Uma variável cujo endereço é tomado fica sempre na memória, nunca em registrador.
- Em `@a.b.c`, cada nome antes do último campo precisa ser um espaço (por valor ou `Nome*`). Não aceita índice no meio (`@a.b[i].c`) nem chamada de método.
- `final` não tem endereço: `@MAXIMO` é erro.
- `nome[i]` sobre `@x` anda de largura em largura do próprio `x`.
- Numa comparação entre ponteiros de valor, o `@` em um dos lados faz comparar os endereços em vez do conteúdo (veja Comparação de ponteiros).

## Acesso

| Forma | Significado |
|---|---|
| `p[i]` | o elemento `i` do ponteiro ou array |
| `p[i].campo` | campo do espaço na posição `i` de um vetor de espaços |
| `a.b` | campo `b` do objeto `a` (encadeia: `a.b.c`) |
| `Classe.campo` | campo `estatico` da classe |
| `a.metodo(args)` | chamada de método (veja `classes.md`) |

`p[i]` anda de `i` em `i` elementos: o endereço é `p + i * tamanho do elemento`.

## Conversão

`(tipo)expressao`: veja as regras de truncamento, extensão e ponteiros em `tipos.md`.

## `bytes`

`bytes(tipo)` e `bytes(variavel)` valem o tamanho em bytes, já na compilação, como um literal. Com uma tabela `estatico final`, `bytes(tabela)` vale o array inteiro e `bytes(tabela[i])` um elemento (veja `funcoes.md`).

## Chamada de função `final`

Uma chamada a uma função `final` com todos os argumentos constantes é calculada na compilação e vale como um literal, em qualquer expressão: `int v = quadrado(8) + 1;`. Veja `funcoes.md`.

## Operadores de classe

Quando o lado esquerdo é um objeto de uma `#classe`, os operadores aritméticos e de bit chamam métodos da classe (`+` chama `somar`, `-` chama `subtrair`...). A tabela completa está em `tipos.md`, e as regras em `classes.md`.

## Soma com ponteiros

`p + n` e `p - n` andam `n` **elementos**, como em C++, e o resultado continua do mesmo tipo de ponteiro. O tamanho do passo depende do tipo de `p`:

| Tipo de `p` | O que `p + n` faz | Tipo do resultado |
|---|---|---|
| `Nome*` (espaço ou classe) | avança `n` corpos: soma `n * bytes(Nome)` bytes | continua `Nome*` |
| `Nome**`, `int**` e qualquer ponteiro de ponteiro | avança `n` endereços: soma `n * 8` bytes | continua do mesmo tipo |
| `int*`, `longo*`, `curto*`, `car*` e os outros ponteiros de valor | avança `n` elementos: soma `n * tamanho do elemento` bytes | continua do mesmo tipo |
| `nulo*` | sem tamanho de elemento, anda de 1 em 1 byte | continua `nulo*` |

Com `int* p`, `p + 1` soma 4 bytes. O resultado pode ser indexado ou guardado direto em outro ponteiro:

```
int* q = p + 2;
int x = q[0];

Ponto* r = pontos + 2;
int y = r[0].x;
```

- `++p` e `--p` andam um elemento, porque equivalem a `p = p + 1` e `p = p - 1`.
- O lado direito precisa ser um inteiro. `p + 1.5` ou `p + q` (com `q` ponteiro) não andam elementos.
- `p - q`, com os dois ponteiros, vale a diferença em **bytes**, sem dividir pelo tamanho do elemento.
- Para andar em bytes num ponteiro de valor, converta antes para `car*`: `(int*)((car*)p + 4)`.

Se a classe tem o método `somar`, `p + n` chama o método (veja a seção anterior) em vez de avançar o ponteiro. Para andar pelos corpos de uma classe assim, use `p[i]`.

## Armadilhas

- `p + n` em ponteiro de valor anda `n` **elementos**, não bytes: `int* p; p + 1` avança 4 bytes. Código que somava bytes a um `int*` precisa converter para `car*` antes (veja Soma com ponteiros).
- `p == q` entre dois ponteiros de valor compara o **conteúdo**, não os endereços. Um teste de fim de laço como `p != fim` precisa ser `@p != @fim`. Com `Nome*` e com `nulo` a comparação continua sendo de endereço.
- `p < q` e os outros operadores de ordem também leem o conteúdo quando os dois lados são ponteiros de valor: para ordenar endereços, use `@p < @q`.
- Como valor, `a == b` e `a && b` valem 1 ou 0. Dentro de outra comparação precisam de parênteses: `(a == b) == 1`. Sem eles, `a == b == 1` é erro.
- Operador composto em destino com chamada de função dentro é erro: use uma variável auxiliar.
- Texto literal e `@funcao` não entram em conta: `"abc" + nome` é erro. Para juntar textos, use `texjuntar`, ou deixe um `Texto` à esquerda (`t + "abc"`). Dois literais (`"a" + "b"`) continuam valendo.
- `!x` fora de condição vale 1 ou 0. Dentro de condição, inverte o operador (`==` vira `!=`, `<` vira `>=`) e troca `&&` por `||`.
- Um deslocamento maior ou igual à largura do tipo não é calculado na compilação e segue para a execução.
- Em `se(x = 5)`, a condição não é uma atribuição: use `==` para comparar.
