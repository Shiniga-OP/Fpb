# Tipos

Os tipos da linguagem e as regras de conversão entre eles.

## Tipos de valor

| Tipo | Tamanho | Sinal | Descrição |
|---|---|---|---|
| `int` | 4 bytes | com sinal | inteiro de 32 bits |
| `longo` | 8 bytes | com sinal | inteiro de 64 bits |
| `curto` | 2 bytes | com sinal | inteiro de 16 bits |
| `byte` | 1 byte | com sinal | inteiro de 8 bits |
| `car` | 1 byte | sem sinal | caractere / byte sem sinal |
| `bool` | 1 byte | sem sinal | `verdade` (1) ou `falso` (0) |
| `flu` | 4 bytes | | ponto flutuante de 32 bits |
| `dobro` | 8 bytes | | ponto flutuante de 64 bits |

O sinal importa só para tipos de 1 e 2 bytes: ao carregar o valor, `car` e `bool` são estendidos com zeros, e `byte` e `curto` são estendidos com o sinal.

```
int idade = 30;
car letra = 'A';
bool pronto = verdade;
dobro pi = 3.14;
flu metade = 0.5f;
```

## Ponteiros

Todo ponteiro ocupa 8 bytes (um endereço). Escreva `*` depois do tipo:

| Tipo | Aponta para |
|---|---|
| `int*`, `longo*`, `curto*`, `byte*`, `car*`, `bool*`, `flu*`, `dobro*` | elementos do tipo indicado |
| `int**`, `car**`, `Nome**`, `int***`... | ponteiro de ponteiro, em qualquer nível: cada `*` a mais aponta para o tipo anterior |
| `nulo*` | endereço genérico, sem tipo de elemento |
| `Nome*` | um espaço (ou classe) chamado `Nome` |

Indexar um ponteiro com `p[i]` anda de `i` em `i` elementos, o endereço é `p + i * tamanho do elemento`. Em `nulo*` não há tamanho de elemento: `p[i]` lê **1 byte** por elemento, como um `car`. Para ler outro tipo, converta antes (`(int*)p`).

```
car* texto = "ola";
car primeira = texto[0];
```

### Ponteiros de ponteiro

Um ponteiro pode ter qualquer quantidade de `*`. Indexar um ponteiro de vários níveis lê outro ponteiro, que pode ser indexado de novo: `pp[i][j]` funciona em qualquer nível.

```
int[2] a = { 1, 2 };
int*[2] linhas = { a, a };
int** pp = linhas;
int x = pp[1][0];
```

`car**` é o tipo dos argumentos de `inicio` (`car** argv`, `car** amb`: veja `funcoes.md`) e dos vetores de textos. `argv[1]` é um `car*`, e `argv[1][0]` é o primeiro caractere dele.

`Nome**` é um ponteiro para vários `Nome*`:

- `pp[i]` lê o `i`-ésimo `Nome*` (8 bytes por elemento), e `pp[i].campo` acessa o campo dele.
- `pp.campo` direto é erro: indexe antes (`pp[0].campo`).
- `pp + n` e `pp - n` andam `n` endereços de 8 bytes, e são as únicas contas aceitas num `Nome**`.
- Conversão: `(Nome**)p`.

`nulo` sozinho não é tipo de valor: serve apenas como tipo de retorno (função sem retorno) ou em `nulo*`. Em uma expressão, `nulo` vale 0.

## Espaços por valor

`Nome x;` declara um espaço (`#espaco` ou `#classe`) por valor: o corpo mora na pilha da função e `x` guarda o endereço base. `Nome* x;` é só um ponteiro. Veja a página de espaços para detalhes.

## Literais

| Forma | Exemplo | Tipo |
|---|---|---|
| inteiro decimal | `42`, `-7` | `int` (ou 8 bytes se não cabe em 32 bits com sinal) |
| inteiro hexadecimal | `0x1F00` | igual ao decimal equivalente |
| inteiro com `L` | `5L`, `0xFFL` | `longo` (8 bytes), mesmo que caiba em 32 bits |
| caractere | `'A'`, `'\n'`, `'\0'` | número com o valor do byte (`int`) |
| decimal | `3.14` | `dobro` |
| decimal com `f` | `3.14f`, `1f` | `flu` |
| booleano | `verdade`, `falso` | número 1 e 0 |
| texto | `"ola\n"` | `car*` (aponta para dado estático) |

Escapes aceitos, iguais em texto e em caractere:

| Escape | Vale |
|---|---|
| `\n` `\t` `\r` | quebra de linha (10), tabulação (9), retorno de carro (13) |
| `\a` `\b` `\f` `\v` | 7, 8, 12 e 11 |
| `\e` | 27 (ESC): `"\e[1m"` liga o negrito em um terminal |
| `\xNN` | o byte `NN` em hexadecimal, com 1 ou 2 dígitos: `\x1b` vale 27 |
| `\N`, `\NN`, `\NNN` | o byte em octal, com 1 a 3 dígitos: `\0` vale 0 e `\033` vale 27 |
| `\\` `\'` `\"` | a própria barra, a aspa simples e a aspa dupla |

Qualquer outro caractere depois da barra vale ele mesmo. `\x` sem nenhum dígito hexadecimal depois é erro. Um `\0` dentro de um texto grava mesmo o byte 0 no meio dele: funções que leem até o 0 final (`textam`, `escrever`) param ali.

O sufixo `L` força um literal inteiro a ter 8 bytes. Sem ele, o literal é `int`, a não ser que não caiba em 32 bits com sinal.

```
longo a = 1L << 40;
longo b = 2147483647L + 1;
longo c = 0xFFL;
```

Na primeira linha o deslocamento usa a largura de `1L` (8 bytes). Na segunda, o resultado é 2147483648, sem estourar. Na terceira, `c` vale 255.

- Só vale o `L` maiúsculo, depois de um inteiro decimal ou hexadecimal.
- Em decimais (`1.5L`, `1fL`) é erro: "o sufixo 'L' só vale para números inteiros".
- Com sinal, o `L` vai no número: `-5L`.

Textos adjacentes são unidos pelo compilador: `"a" "b"` vira `"ab"`. A soma de dois textos literais (`"a" + "b"`) também é resolvida em tempo de compilação.

## Tamanho de um tipo

`bytes(tipo)` e `bytes(variavel)` valem o tamanho em bytes, calculado em tempo de compilação, e são tratados como um literal inteiro.

```
int n = bytes(longo);
int m = bytes(Texto);
```

Aqui `n` vale 8, e `m` vale o tamanho do espaço `Texto`.

## Arrays

`tipo[N] nome;` reserva `N` elementos na pilha da função. `N` precisa ser um número maior que zero. O nome é um ponteiro para o primeiro elemento. Só vale para `int`, `longo`, `curto`, `byte`, `car`, `bool`, `flu`, `dobro` e ponteiros de valor (`T*[N]`, veja abaixo). Arrays de espaços existem só como global (veja "Arrays de espaços globais"). Arrays também podem ser campos de `#espaco` e `#classe` (veja `espacos.md`).

```
int[3] notas = { 7, 8, 9 };
car[16] buffer;
```

Se a lista de inicialização tem menos valores que o tamanho, os que faltam ficam zerados. Mais valores que o tamanho é erro. Sem lista, o conteúdo não é inicializado.

### Tamanho pela lista

Com uma lista de inicialização, o tamanho pode ficar de fora: `tipo[] nome = { ... };` usa a quantidade de valores da lista.

```
int[] primos = { 2, 3, 5, 7, 11 };
estatico dobro[] pesos = { 0.5, 1.5, 2.5 };
```

Aqui `primos` tem 5 elementos. Sem lista, `tipo[]` é erro, porque não há de onde tirar o tamanho. A lista não pode ser vazia.

Um array com tamanho conhecido pode ser percorrido com `por(int x : primos)` (veja `comandos.md`).

### Arrays de textos

`T*[N]` é um array de `N` ponteiros para `T`, e o nome dele é um `T**`. Cada elemento ocupa 8 bytes. O caso mais comum é `car*[N]`, um array de `N` textos, e a lista aceita textos literais. `Nome*[N]` (array de ponteiros de espaço) não existe.

```
car*[3] dias = { "seg", "ter", "qua" };
car*[] nomes = { "ana", "bia" };
escreverl(dias[1]);
```

O mesmo vale como global: `estatico car*[] nomes = { "ana", "bia" };`. Sem valor, um elemento fica nulo (zero).

Um array global também pode ser declarado com `estatico`. Ele mora na memória estática do programa, não na pilha:

```
estatico int[5] primos = { 2, 3, 5, 7, 11 };
estatico int[4] zerados;
```

- A lista de um array global só aceita números constantes (e `@funcao`, em array de `longo`: veja abaixo; e textos literais, em array de `car*`). Os elementos que faltam, e todos os de um array sem lista, ficam zerados.
- O tamanho precisa ser maior que zero.
- Dentro das funções o nome é usado como qualquer array: `primos[2]`, `primos[2] = 50`, `primos[1]++`.

O tamanho `N` precisa ser um número escrito direto: uma constante `final` ou uma chamada de função `final` ainda não serve.

### `@alinhado`

`@alinhado(n)` antes de um array global define o alinhamento dele em bytes. `n` precisa ser uma potência de 2. Serve para estruturas que o hardware exige em endereço alinhado, como uma tabela de páginas.

```
@alinhado(4096)
estatico longo[512] paginas;
```

Sem `@alinhado`, o array fica alinhado pela largura do próprio elemento (numa tabela de espaços, pelo alinhamento do espaço).

### Tabela de funções

Em um array global de `longo`, um elemento da lista pode ser `@funcao`: o valor é o endereço da função.

```
nulo a() {
}

nulo b() {
}

estatico longo[2] tabela = { @a, @b };
```

Cada elemento vira o endereço da função, então a tabela pode ser percorrida e chamada por endereço (veja `funcoes.md`). Misturar números e `@funcao` na mesma lista é aceito.

### Arrays de espaços globais

`estatico Nome[N] nome = { ... };` e `estatico Nome[] nome = { ... };` declaram uma tabela de espaços na memória estática. Cada elemento da lista é um `{ ... }` com um valor por campo, na ordem de declaração, como em `Ponto b = { 1, 2 };`.

```
#espaco PalavraReservada {
    car* texto;
    int tipo;
}

estatico PalavraReservada[] PALAVRAS = {
    {"se", TipoToken.SE},
    {"enq", TipoToken.ENQUANTO},
    {0, 0}
};

bool buscar(PalavraReservada* tabela, car* t, int* saida) {
    por(int i = 0; tabela[i].texto != 0; i++) {
        se(texcomp(t, tabela[i].texto)) {
            saida[0] = tabela[i].tipo;
            retorne verdade;
        }
    }
    retorne falso;
}
```

- Só vale como global (`estatico`). Dentro de funções, `tipo[N]` continua aceitando só tipos de valor.
- Os valores são números constantes, constantes de `enum` (`TipoToken.SE`, trocadas pelo número antes da análise), constantes `final` declaradas antes da tabela, chamadas de função `final` com argumentos constantes e textos literais nos campos `car*`.
- Campos `longo` aceitam `@funcao` (o endereço da função), e campos `flu` e `dobro` aceitam valores decimais.
- O tamanho pode ficar de fora quando há lista, e a lista não pode ser vazia. Os elementos que faltam ficam zerados.
- Use `nome[i].campo` para ler. O nome da tabela também serve como `Nome*`: `buscar(PALAVRAS, "se", r)`.
- Terminar a lista com um elemento zerado (`{0, 0}`) é um jeito simples de saber onde a tabela acaba, como no exemplo.

Dois casos são erro de compilação em uma tabela de espaços:

- uma `#classe` cuja hierarquia tem tabela de métodos (`@sobrepor` ou `@exportar`): o objeto precisaria do cabeçalho de 8 bytes, que a lista não preenche;
- um espaço que tem um campo de outro espaço por valor: a lista dá um valor por campo e não cobre o espaço interno.

## Constantes

`final tipo nome = valor;` declara uma constante. O valor precisa ser conhecido em tempo de compilação, e a variável não ocupa memória: cada uso vira o próprio número. Não vale para espaços, e a constante não tem endereço (`@nome` é erro). Um array só pode ser `final` como tabela global: `estatico final int[] t = { ... };`, lida na compilação por funções `final` (veja `funcoes.md`).

```
final int MAXIMO = 100;
final int AREA = quadrado(8);
```

Fora de qualquer função, o `estatico` é opcional: `final int MAXIMO = 100;` e `estatico final int MAXIMO = 100;` são a mesma declaração.

O valor pode ser um número, uma conta entre constantes, um ternário constante (veja `operadores.md`) ou uma chamada de **função `final`** com todos os argumentos constantes (veja `funcoes.md`). A função roda na compilação e `AREA` vale 64.

## Enumerações

`enum` declara um conjunto de constantes inteiras com nome. Fica no nível de topo do arquivo, ou dentro de um `#espaco` ou `#classe` (veja `espacos.md`).

```
enum Cor { VERMELHO, VERDE, AZUL }
enum Estado { PARADO, ANDANDO = 5, CORRENDO }

nulo inicio() {
    int c = Cor.VERDE;
    se(c == Cor.VERDE) { }
}
```

- Os valores começam em 0 e crescem de 1 em 1. Com `= numero`, o valor é aquele, e os seguintes continuam a partir dele (`CORRENDO` vale 6).
- Só valem literais numéricos não negativos como valor (`= 5`, `= 0x10`). Uma conta, uma constante ou um número negativo é erro.
- Cada nome vira uma constante, como um `final int`: não ocupa memória, e cada uso é trocado pelo número. O tipo é `int`.
- `Nome.A` funciona em qualquer arquivo, depois de incluído o arquivo onde o `enum` foi declarado: a troca é feita antes da análise, pelo pré-processador. Só vale **depois da declaração**, também no mesmo arquivo: usar `Cor.VERDE` acima do `enum Cor` não troca o nome.
- O nome solto (`A`, sem `Nome.`) só vale **no mesmo arquivo**, depois da declaração. Em outro arquivo, use sempre `Nome.A`.
- Redefinir `Nome.A` com valor diferente, mesmo em outro arquivo, é erro.
- O nome do `enum` usado como tipo vale `int`: `Cor c = Cor.VERDE;` declara um `int`. Não há conferência dos valores: qualquer `int` serve.
- Nomes repetidos entre `enum`s do mesmo arquivo, ou iguais a uma função ou variável global, são erro.

## Conversão de tipo

`(tipo)expressao` converte explicitamente.

```
car c = (car)65;
int x = (int)3.9;
dobro d = (dobro)x;
```

Na segunda linha, `x` vale 3.

Regras:

- **Inteiro para inteiro menor** trunca. Em constantes, o truncamento acontece em tempo de compilação: `(byte)200` vale -56.
- **Inteiro para inteiro maior** estende pelo sinal do tipo de origem.
- **Flutuante para inteiro** trunca em direção a zero.
- **`(bool)x`** vale 1 se `x != 0` e 0 caso contrário.
- **Conversão de ponteiro** muda o tamanho do passo na indexação: com `(int*)base`, `p[i]` anda de 4 em 4 bytes, mesmo que `base` fosse `car*`.
- **`(Nome*)x`** converte para ponteiro de espaço, e `(Nome**)x` para ponteiro de ponteiro. Em tempo de execução é só um endereço.
- Um texto literal não pode ser convertido para outro tipo.

Na atribuição e na passagem de argumentos, a conversão entre inteiro e flutuante é feita automaticamente pelo tipo do destino.

```
dobro d = 5;
int i = 2.7;
```

Aqui `d` vale 5.0 e `i` vale 2.

## Aritmética

Operadores, do mais fraco ao mais forte:

| Nível | Operadores |
|---|---|
| 1 | `\|` |
| 2 | `^` |
| 3 | `&` |
| 4 | `<<` `>>` |
| 5 | `+` `-` |
| 6 | `*` `/` `%` |

Todos associam à esquerda. Operadores unários: `-x`, `~x`, `!x`, `++x`, `--x`, `x++`, `x--`.

**Tamanho do resultado:** é a maior largura entre os dois operandos, com mínimo de 4 bytes. Ou seja, `car + car` vira `int`, e `int + longo` vira `longo`. Nos deslocamentos vale só a largura do operando da esquerda.

**Divisão e módulo** são com sinal. Dividir por zero encerra o programa com código de saída 1.

**`>>`** faz deslocamento aritmético se o operando da esquerda tem sinal (`int`, `byte`, `curto`) e lógico se não tem (`car`, `bool`). Uma quantidade de deslocamento fora da largura do tipo não é calculada em tempo de compilação, e segue para a execução.

**Constantes** são calculadas em tempo de compilação quando os dois lados são números.

## Comparação como valor

Uma comparação, `&&` ou `||` pode ser usada onde se espera um valor: vale 1 se for verdadeira e 0 se for falsa, com tipo `int`.

```
int igual = a == b;
conferir("topo nulo", topo == 0, 1);
retorne x > 0 && y > 0;
```

Por dentro é `condicao ? 1 : 0`, então `&&` e `||` avaliam em curto-circuito.

## Flutuantes

`flu` e `dobro` aceitam apenas `+`, `-`, `*` e `/`. Qualquer outro operador é erro.

Se um lado é flutuante e o outro não, o inteiro é convertido. Se um é `dobro`, o resultado é `dobro`; caso contrário, `flu`. Comparações com um valor não numérico são sempre falsas, exceto `!=`.

Argumentos extras de uma função variádica que sejam `flu` viram `dobro`.

## Operadores sobre classes

Se o operando da esquerda é um objeto de uma `#classe` (ou `Nome*`), `a + b` chama o método `somar` da classe, ou seja, `Nome_somar(a, b)`. Os demais operadores seguem o mesmo padrão (detalhes em `classes.md`):

| Operador | Método |
|---|---|
| `+` | `somar` |
| `-` | `subtrair` |
| `*` | `multiplicar` |
| `/` | `dividir` |
| `%` | `modulo` |
| `&` | `e_bit` |
| `\|` | `ou_bit` |
| `^` | `xou` |
| `<<` | `desl_esq` |
| `>>` | `desl_dir` |

O método precisa ter exatamente um parâmetro além de `este` e não pode ser `nulo`.

## Armadilhas

- Uma variável de espaço por valor não pode receber um espaço de outro tipo.
- Passar um ponteiro de espaço onde se espera outro espaço (que não seja base dele) é erro.
- `p[i]` com `p` do tipo `nulo*` lê 1 byte por elemento: converta antes para o tipo certo.
- `1 << 40` não dá o valor esperado, porque o deslocamento usa a largura do lado esquerdo (4 bytes). Escreva `1L << 40`.
- Uma conta entre dois literais `int` é feita em 4 bytes, mesmo que o destino seja `longo`: `longo x = 2147483647 + 1;` estoura. Use `2147483647L + 1`.
- `@alinhado(n)` com `n` que não é potência de 2 é erro, e em variável que não é array também.
- `@funcao` na lista de um array global só vale em array de `longo` (ou em campo `longo` de uma tabela de espaços): em outro tipo de elemento não cabe um endereço de 8 bytes.
- Uma tabela global de espaços não aceita classe com tabela de métodos nem espaço com campo de espaço por valor.
- `Nome*[N]` não existe: só `T*[N]` com `T` de valor.
- `pp.campo` em um `Nome**` é erro: use `pp[i].campo`.
- `tipo[] x;` sem lista é erro: o tamanho vem da lista.
- Em um `enum`, o valor não pode ser negativo nem uma conta; e `Cor` como tipo é só outro nome para `int`.
- `Cor.VERDE` usado antes da declaração do `enum`, mesmo no mesmo arquivo, não é trocado.
