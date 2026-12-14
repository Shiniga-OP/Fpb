# Funções

Uma função é um bloco de comandos com nome, parâmetros e um tipo de retorno. A ordem de declaração não importa: uma função pode chamar outra declarada mais abaixo no arquivo.

## Declaração

Sintaxe: `[final] tipoRetorno nome(parametros) { corpo }`

```
int somar(int a, int b) {
    retorne a + b;
}

nulo avisar(car* texto) {
    escreverl(texto);
}
```

O tipo de retorno pode ser:

- `nulo`: a função não devolve valor.
- Um tipo de valor (`int`, `longo`, `curto`, `byte`, `car`, `bool`, `flu`, `dobro`).
- Um ponteiro (`car*`, `int*`, `nulo*`, `Nome*`...).

Um espaço ou classe por valor também pode ser retornado (`Ponto f()`): veja Retorno de espaço por valor.

Os nomes de função são únicos no programa inteiro, inclusive entre o arquivo principal e as bibliotecas incluídas. Repetir um nome é erro.

## `inicio`

`nulo inicio()` é o ponto de entrada do programa.

- Se o corpo não termina com uma chamada de sistema `SAIR` (id 2), o compilador acrescenta uma saída com código 0. Só o `SAIR` conta como saída explícita: a saída acrescentada usa `SAIR_GRUPO` (id 12), que encerra todas as linhas de execução.
- Um programa sem `inicio` (no arquivo principal ou nos incluídos) é compilado como **biblioteca** (`.so`), e todas as funções dela ficam exportadas. Se não há nenhuma função raiz (`inicio` ou `@exportar`), o erro é "Nenhuma função raiz".
- O ponto de entrada é o símbolo `inicio`, indicado ao ligador (`-e inicio`). Não há seção nem posição especial: com `-base`, o que define o endereço de carga é o início do `.text` (veja `inicio.md`).
- Um `inicio` marcado com `@nua` recebe os registradores como estão na entrada, em vez de uma pilha pronta (veja `@nua`).

`inicio` pode ter 0, 2 ou 3 parâmetros:

| Forma | O que recebe |
|---|---|
| `nulo inicio()` | nada |
| `nulo inicio(int argc, car** argv)` | a quantidade de argumentos e o vetor deles |
| `nulo inicio(int argc, car** argv, car** amb)` | o mesmo, mais o vetor das variáveis de ambiente |

```
#incluir "~impressao.fpb"
#incluir "~texs.fpb"

nulo inicio(int argc, car** argv, car** amb) {
    por(int i = 0; i < argc; i++) {
        escreverl(argv[i]);
    }
    car* casa = ambobter(amb, "HOME");
}
```

- `argv[0]` é o nome do programa, e `argv[i]` é um `car*`. O vetor `argv` termina em `0`.
- `amb` é um vetor de textos `nome=valor`, terminado em `0`. Para procurar uma variável pelo nome, use `ambobter` (veja `texs.md`).
- Só a **quantidade** de parâmetros é conferida (0, 2 ou 3): qualquer outra, como um parâmetro só, é erro. Os tipos não são conferidos, então use sempre `int` e `car**` para o programa receber os valores certos.

## Parâmetros

Cada parâmetro é `tipo nome`. Os tipos aceitos:

| Forma | O que a função recebe |
|---|---|
| `int x`, `car x`, `flu x`... | uma cópia do valor |
| `int* p`, `car* t`, `nulo* p` | um endereço |
| `car** v` | o endereço de um vetor de textos |
| `int** p`, `Nome** p` | o endereço de um vetor de ponteiros (qualquer quantidade de `*`) |
| `Nome* p` | o endereço de um objeto |
| `Nome x` | uma **cópia** do objeto, feita pelo chamador (veja `espacos.md` e `classes.md`) |

Na chamada, a conversão entre inteiro e flutuante é automática pelo tipo do parâmetro: `dobrar(5)` com um parâmetro `dobro` recebe 5.0.

### Valor padrão

`tipo nome = valor` torna o argumento opcional. Quando a chamada omite o argumento, o chamador completa com o valor padrão.

```
int somar(int a, int b = 10) {
    retorne a + b;
}

nulo escrever(car* texto, int vezes = 1, car fim = '\n') {
    por(int i = 0; i < vezes; i++) {
        escrever(texto);
        escrever(fim);
    }
}

nulo inicio() {
    int x = somar(1);
    int y = somar(1, 2);
    escrever("ola");
    escrever("ola", 3);
}
```

Aqui `x` vale 11 e `y` vale 3.

- Só os argumentos do **fim** podem ser omitidos: `escrever("ola", , '!')` não existe. Para dar o terceiro, dê também o segundo.
- Depois de um parâmetro com valor padrão, todos os seguintes precisam ter valor padrão. Senão é erro.
- O valor padrão não vale em parâmetro variádico (`longo...`), e um variádico não pode vir depois de um parâmetro com padrão.
- O valor é qualquer expressão, mas é avaliado **no escopo de quem chama**, a cada chamada. Use literais, constantes `final` e variáveis globais. Uma variável local do chamador com o mesmo nome do que o padrão cita seria usada no lugar.
- O valor é convertido para o tipo do parâmetro, como qualquer argumento.
- Vale em métodos de `#classe`, em funções `final` e em funções externas. Em um método, o `este` conta como primeiro parâmetro e nunca tem padrão.
- Em função `final`, o padrão também é dobrado na compilação: `final int f(int x, int y = 2)` chamada como `f(3)` com tudo constante vira um número.
- Na chamada de método por herança ou por tabela (`@sobrepor`), vale o padrão da função que o compilador resolve pelo tipo declarado da variável, não o da subclasse.
- A declaração sem corpo e a definição (veja Funções externas) precisam concordar em **quais** parâmetros têm padrão. O valor que vale é o da definição.
- Mensagem de erro quando faltam ou sobram argumentos: "Função 'f' espera de 1 a 2 argumento(s), recebeu 3".
- Não vale em chamada por endereço (`@f`): o compilador não conhece a assinatura, então passe todos os argumentos.
- Os construtores que o compilador chama sozinho não usam valor padrão: `Nome x = valor;` (`criar` com 1 parâmetro além de `este`), o construtor sem argumentos de campo por valor e de base (`criar` só com `este`). Um `criar` com padrão ainda funciona quando você o chama com `novo Nome(...)` ou `Nome x = { ... };`.

### Parâmetros variádicos

`longo... nome` aceita qualquer quantidade de argumentos extras. Só pode ser o último parâmetro, e só existe com o tipo `longo`.

```
longo somar(int quantidade, longo... valores) {
    longo total = 0;
    por(int i = 0; i < quantidade; i++) {
        total += valores[i];
    }
    retorne total;
}

nulo inicio() {
    longo r = somar(3, 10, 20, 30);
}
```

Dentro da função, `valores` é um `longo*`: cada extra ocupa 8 bytes. A função não sabe sozinha quantos extras vieram, então passe a quantidade em outro parâmetro. Um argumento `flu` entre os extras vira `dobro`.

## Retorno

```
int dobrar(int x) {
    retorne x * 2;
}
```

- Em função tipada, o **último comando do corpo** precisa ser `retorne valor;` ou `lancar`. Senão é erro: "precisa terminar com 'retorne <valor>;'".
- Um `retorne` no meio do corpo (dentro de `se` ou de um laço) é permitido.
- O valor é convertido para o tipo declarado.
- Antes de sair, os destrutores das variáveis de classe ainda vivas rodam (veja `classes.md`).

Mais detalhes de `retorne` em `comandos.md`.

## Retorno de espaço por valor

`Nome f()` devolve um objeto inteiro. O valor de `retorne` precisa ser do mesmo espaço.

```
#espaco Ponto {
    int x, y;
}

Ponto origem() {
    Ponto p = { 0, 0 };
    retorne p;
}

nulo inicio() {
    Ponto a = origem();
    int x = origem().x;
}
```

- Por dentro, quem chama reserva o corpo do resultado no frame dele e passa o endereço como primeiro argumento oculto. O `retorne` copia o valor para lá, antes de liberar as variáveis locais.
- A cópia segue as regras de `classes.md`: uma classe com destrutor precisa do método `copiar`.
- O resultado é um temporário de quem chama: vive até o fim do comando, e o destrutor dele roda ali. Pode ser usado em `f().campo`, `f().metodo()`, como argumento e em `Nome x = f();`.
- O argumento oculto conta como o primeiro argumento inteiro nas chamadas por endereço e pela tabela (limite de 8).
- Quando o valor de `retorne` é `p[i]` e `p` aponta para `Nome`, vale o i-ésimo corpo.
- Não vale para `inicio` nem para função `final`. Em método de `#classe` vale, e o argumento oculto vem antes do `este`. Os métodos de operador (veja `classes.md`) devolvem `Nome*`.

## Chamada

```
int s = somar(2, 3);
escreverl("ola");
```

- A quantidade de argumentos precisa bater com a de parâmetros. Com valores padrão, pode faltar qualquer quantidade dos últimos parâmetros que tenham padrão (veja Valor padrão). Em função variádica, precisa ser pelo menos a dos parâmetros fixos.
- Os argumentos são avaliados da esquerda para a direita. Os valores padrão, quando usados, são avaliados depois dos argumentos dados.
- Como comando, o valor de retorno é descartado.
- Uma função `nulo` não pode ser usada como valor: `int x = avisar("a");` é erro.
- Chamar uma função que não foi declarada nem veio de uma biblioteca incluída é erro: "Função 'nome' não foi declarada (faltou #incluir a biblioteca correta?)".

Chamadas de método (`obj.metodo()`) estão em `classes.md`. Dentro de um método, `metodo()` sem receptor chama o método de `este` (veja `classes.md`).

### Limites de argumentos

Os 8 primeiros argumentos inteiros e os 8 primeiros flutuantes vão em registradores. Os que passam disso vão pela pilha, sem limite fixo.

## Funções `final`

`final` antes do tipo de retorno marca uma função que o compilador pode executar na compilação.

```
final int quadrado(int x) {
    retorne x * x;
}

final int T = quadrado(8);
estatico final int TAM = quadrado(8);
int v = quadrado(3) + 1;
```

- Se **todos** os argumentos da chamada são constantes, o corpo roda na compilação e a chamada vira um número, como um literal. Vale em `final int x = ...;`, em `estatico final` e em qualquer expressão.
- Se algum argumento não é constante, é uma chamada normal, e a função é gerada como qualquer outra. Então a mesma função serve para os dois usos.
- Uma função `final` só usada em constantes não entra no assembly.
- Vale depois de anotações: `@exportar final int f(int x) { ... }`.
- O resultado é truncado pela largura e pelo sinal do tipo (um `car` que daria 300 vale 44).
- Aceita valor padrão nos parâmetros: `final int f(int x, int y = 2)` chamada como `f(3)` roda na compilação com `y = 2`, se `3` é constante.
- Recursão e laços funcionam:

```
final int fat(int n) {
    se(n <= 1) retorne 1;
    retorne n * fat(n - 1);
}

final int soma(int n) {
    int total = 0;
    por(int i = 1; i <= n; i++) {
        total += i;
    }
    retorne total;
}

estatico final int F = fat(5);
estatico final int S = soma(100);
```

Aqui `F` vale 120 e `S` vale 5050.

### O que uma função `final` aceita

Os erros abaixo são de compilação, e apontam o comando da declaração.

- **Parâmetros e retorno:** só escalares (`int`, `longo`, `curto`, `byte`, `car`, `bool`, `flu`, `dobro`). Não vale ponteiro, espaço, variádica, `nulo`, `@nua`, `@excecao` nem função sem corpo.
- **Comandos do corpo:** declaração de variável escalar, atribuição (inclusive `+=` e `++` como comando), `se`, `escolher`, `enquanto`, `por`, `pare`, `continue` e `retorne`.
- **Expressões:** literais, identificadores, aritmética e bits, conversão, `bytes()`, ternário, chamada a outra função `final`, globais `estatico final` e leitura de tabela `estatico final` (veja Tabelas `final`).
- **Proibido:** texto, ponteiro, indexação e campo (a não ser a leitura de tabela `estatico final`; campo estático de classe também é proibido), `#chamada_sistema`, `#ler_reg`, `novo`, atribuição como valor, chamada de método, `tentar` e `lancar`.
- **Métodos:** métodos de `#classe` não podem ser `final`.

### Tabelas `final`

`estatico final tipo[] nome = { ... };` declara uma tabela constante. Para o código normal ela é um array global comum, mas uma função `final` (e qualquer valor constante) pode lê-la na compilação.

```
estatico final int[] QUADRADOS = { 0, 1, 4, 9, 16 };

final int soma(int n) {
    int total = 0;
    por(int i = 0; i < n; i++) {
        total += QUADRADOS[i];
    }
    retorne total;
}

estatico final int S = soma(5);
estatico final int TAM = bytes(QUADRADOS);
```

- Só vale como `estatico` global, e precisa da lista de inicialização.
- `T[i]` com índice constante vira o valor do elemento. Índice fora do array é erro de compilação. Se o índice não é constante na compilação, a chamada da função deixa de ser calculada e vira uma chamada normal.
- Em tabela de espaços (`estatico final Nome[] T = { {...}, ... };`), `T[i].campo` vira o valor do campo na lista. O campo que a lista não cobre vale o padrão do campo, ou 0. `T[i]` sozinho não é um valor.
- `bytes(T)` vale o tamanho do array inteiro, e `bytes(T[i])` o de um elemento.
- Em tabela de números, só os literais numéricos são lidos na compilação. Tabela de textos (`car*[]`) e campo de espaço por valor não são.
- Fora de um contexto constante, `T[i]` é a leitura de um array global comum.

### Limites

A execução na compilação para em **1.000.000 de passos** ou em **profundidade de recursão 200**. Estourar um dos dois é erro de compilação, por exemplo em um laço infinito.

## Funções genéricas

Uma função genérica recebe tipos como parâmetro, entre `<` e `>`, depois do nome. Sintaxe: `tipoRetorno nome<T, U>(parametros) { corpo }`

```
T maior<T>(T a, T b) {
    se(a > b) {
        retorne a;
    }
    retorne b;
}

nulo inicio() {
    int x = maior<int>(3, 7);
    longo y = maior<longo>(10, 2);
}
```

- Os tipos são sempre escritos na chamada: `maior(3, 7)` não existe.
- O compilador cria uma função para cada combinação de tipos usada (`maior_int`, `maior_longo`). Com ponteiro, o nome termina em `Ptr` (`maior_carPtr`).
- O tipo pode ser um tipo de valor, um espaço ou classe, ou uma classe genérica (`Lista<int>`), com no máximo um `*`.
- `T` pode aparecer nos parâmetros, no retorno e no corpo, inclusive como `T*`.
- Dentro do corpo, o nome da função sem `<...>` chama a mesma instância (recursão).
- O corpo precisa fazer sentido para o tipo usado. O erro aponta para a linha da função genérica e diz qual instância o causou: `em 'maior' com T = int, usado em main.fpb:12:13`.
- Métodos de classe também podem ser genéricos: `estatico Texto converter<T>(T n)`, chamado como `Texto.converter<longo>(5)`. O método precisa ter o corpo dentro da classe.
- A função genérica precisa ter corpo: não existe declaração externa.
- Anotações (`@exportar`, `@nua`, `@excecao`) não podem ser usadas em função genérica.

## Funções por endereço

`@nome` dá o endereço de uma função. Uma variável que guarda esse endereço pode ser chamada como se fosse a função:

```
int dobrar(int x) {
    retorne x * 2;
}

nulo inicio() {
    nulo* f = @dobrar;
    int r = f(4);
}
```

Não há conferência de assinatura: o compilador só verifica que a variável tem 8 bytes. O retorno é tratado como `longo` (8 bytes), e a chamada aceita no máximo 8 argumentos inteiros e 8 flutuantes. Valores padrão não valem aqui: passe todos os argumentos.

`@(endereco)` trata um número como endereço, útil para chamar código em um endereço conhecido (veja `operadores.md`).

Um array global de `longo` também aceita `@nome` na lista de valores, o que monta uma tabela de funções (veja `tipos.md`).

## Funções externas

Uma função declarada sem corpo, terminando em `;`, é externa: o compilador não gera código para ela e só emite a chamada. Combine com `#ligar` para linkar a biblioteca que a define (veja `diretivas.md`).

```
#ligar "minhabibli"

int calcular(int valor, int fator = 1);

nulo inicio() {
    int r = calcular(3);
}
```

Se uma função com corpo, de mesmo nome e mesma assinatura, for definida depois (ou antes), ela vale no lugar da declaração, em qualquer arquivo. É assim que se declara um método dentro da classe e se define fora (veja `classes.md`). Os dois lados precisam concordar em quais parâmetros têm valor padrão, e o valor que vale é o da definição.

## `@exportar`

`@exportar` antes de uma função a torna visível para quem carrega o programa ou a biblioteca. Ela também vira uma raiz de compilação, como `inicio`.

```
@exportar
int somar(int a, int b) {
    retorne a + b;
}
```

Antes de uma `#classe`, `@exportar` exporta a classe inteira (veja `classes.md`). Quem chama de fora (outra linguagem, outro programa) não ganha os valores padrão: eles só existem para quem compila uma chamada em FPB.

## `@nua`

`@nua` antes de uma função tira tudo o que o compilador acrescenta em volta do corpo: não há prólogo, não há epílogo e não há `ret`. A função é só o código que você escreveu, e usa apenas registradores.

```
@nua
nulo esperar() {
    enquanto(verdade) {
        #instrucao<ESPERAR_INT>;
    }
}
```

- Não pode ter parâmetros nem tipo de retorno: use `nulo` e sem parâmetros.
- Como não há `ret`, o corpo precisa terminar por conta própria: com um laço infinito, uma saída de exceção (`#instrucao<SAIR_EXCECAO>;`), um desvio para outro lugar etc.
- Variável que precisaria ir para a pilha é **erro de compilação**. Só cabem variáveis que ficam em registradores.
- Num `inicio` com `@nua`, os registradores chegam como estavam na entrada (não há pilha configurada). Serve para o código que liga o hardware antes de qualquer outra coisa, como em um núcleo.

## `@excecao`

`@excecao` antes de uma função a transforma em um tratador de exceção **do processador** (não confundir com `tentar`/`pegar`, em `comandos.md`). Na entrada, o compilador salva os registradores `x0` a `x30`, `ELR_EL1` e `SPSR_EL1`. No fim, restaura tudo e termina em `eret`, retornando para onde a exceção aconteceu.

```
estatico int excecoes = 0;

@excecao
nulo tratar() {
    excecoes++;
}
```

- Não tem parâmetros nem retorno.
- Também é uma **raiz de alcançabilidade**, como `inicio` e `@exportar`: é gerada mesmo que ninguém a chame (veja a próxima seção), já que quem a chama é o processador.
- Para instalar o tratador, grave o endereço dele no registrador de vetores com `#escrever_reg<VBAR_EL1, ...>` (veja `diretivas.md`).
- Para ler ou alterar os registradores salvos (por exemplo, para atender uma chamada de sistema), use `#ler_reg<QUADRO_EXCECAO>`: ele dá o endereço do quadro com `x0` a `x30`, `ELR_EL1` e `SPSR_EL1` (veja `diretivas.md`).

## Só o que é usado é gerado

O compilador gera código apenas para as funções alcançáveis a partir das raízes: `inicio`, as funções `@exportar` e as funções `@excecao`. A partir delas, entra no código toda função que:

- é chamada, direto ou por outra função alcançável;
- é referenciada por `@funcao`;
- aparece nas tabelas de métodos (de uma hierarquia com `@sobrepor` ou de uma classe `@exportar`);
- é chamada pela inicialização de uma variável global (por exemplo, o construtor em `estatico No* n = novo No(1);`).

Uma função do arquivo principal que ninguém alcança não vai para o assembly, mas é conferida do mesmo jeito: erros nela continuam sendo reportados.

Uma função `final` que só aparece em chamadas dobradas na compilação também não vai para o assembly.

## Variáveis globais

`estatico tipo nome [= valor];` fora de qualquer função declara uma variável global.

```
estatico int contador = 0;
estatico car* titulo = "FPB";
estatico final int MAXIMO = 100;

nulo contar() {
    contador++;
}
```

- Globais escalares (`int`, `car*`...) aceitam um número ou um texto constante como valor inicial. Texto só vale em ponteiro. Sem valor (`estatico int x;`), a global começa em zero.
- A variável é lida e gravada direto na memória a cada uso.
- `estatico final` é uma constante: vira um número em cada uso. Fora de função o `estatico` é opcional: `final int MAXIMO = 100;` vale o mesmo. O valor pode ser uma chamada de função `final` com argumentos constantes: `estatico final int TAM = quadrado(8);`.
- `estatico Nome x = expressao;` declara um objeto global (veja `espacos.md`).
- `estatico Nome* x;` e `estatico Nome* x = nulo;` declaram um ponteiro global que começa nulo, e que recebe o objeto depois com `=` (veja `espacos.md`).
- `estatico int[N] v;` e `estatico int[N] v = { ... };` declaram um array global; o tamanho pode ser omitido quando há lista (`estatico int[] v = { 1, 2 };`). A lista só aceita números constantes e, em array de `longo`, `@funcao` (veja `tipos.md`). `@alinhado(n)` controla o alinhamento do array.
- `estatico car*[] nomes = { "ana", "bia" };` declara um array global de textos (veja `tipos.md`).
- `estatico Nome[] v = { {1, 2}, {3, 4} };` declara uma tabela global de espaços (veja `tipos.md`).
- `estatico final int[] t = { 1, 2, 3 };` declara uma tabela constante, que as funções `final` leem na compilação (veja Tabelas `final`).
- Campo `estatico` de uma classe é uma global com o nome `Classe.campo`, com as mesmas regras (veja `classes.md`).
- Um parâmetro ou uma variável local com o mesmo nome sombreia a global.
- A inicialização roda antes do primeiro comando de `inicio`. Numa biblioteca, roda quando o `.so` é carregado.

## Armadilhas

- Uma função genérica que ninguém usa não é conferida: os erros do corpo só aparecem quando há uma chamada.
- Não crie uma função com o nome de uma instância (`maior_int`): dá nome repetido.
- Função tipada cujo último comando não é `retorne` (nem `lancar`) é erro, mesmo que todos os caminhos já retornem antes.
- `nulo` sozinho só serve como retorno ou em `nulo*`. Parâmetro `nulo x` é erro.
- `longo... nome` só aceita `longo`. Para outro tipo, use `longo` e converta.
- Passar um objeto por valor a uma função de classe com destrutor exige o método `copiar` (veja `classes.md`). O mesmo vale para devolver um objeto por valor.
- Um método de operador (`somar`, `subtrair`...) não pode devolver espaço por valor: use `Nome*`.
- Chamada por endereço não confere argumentos nem retorno: errar a assinatura não gera erro de compilação.
- Nomes que começam com `.` são internos e não podem ser escritos no código fonte.
- Em `@nua`, o compilador não devolve o controle: se o corpo acabar sem um laço, uma saída ou um desvio, a execução segue para o que estiver depois da função na memória.
- Em `@nua` e `@excecao`, não há `retorne` com valor: ambas são `nulo`.
- Uma função `final` com laço sem fim, ou com recursão profunda demais, só dá erro quando é chamada com argumentos constantes. A declaração em si só confere as restrições de sintaxe.
- Uma chamada `final` com argumento constante é dobrada na compilação e não passa por `bl`: não há como colocar um ponto de parada nela.
- `final` em função não vale para tamanho de array (`int[quadrado(4)] v;` ainda é erro: o tamanho precisa ser um número) nem para métodos de classe.
- `inicio` com 1 parâmetro, ou com mais de 3, é erro. Com 2 ou 3 os tipos não são conferidos: use `int argc, car** argv` (e `car** amb`).
- Um programa sem `inicio` e sem nenhuma função `@exportar` dá o erro "Nenhuma função raiz".
- No topo do arquivo, `final` com um `=` antes do primeiro `(` é uma constante global, e com `(` é uma função `final`.
- Valor padrão é avaliado no escopo de quem chama, a cada chamada: `int f(int x = n)` usa o `n` que estiver visível em cada chamada, não o da função. Prefira literais e constantes `final`.
- Não dá para pular um argumento do meio: `f(1, , 3)` não existe. Quem quiser mudar o último padrão precisa passar também os anteriores.
- Adicionar um valor padrão a um parâmetro de uma função `@exportar` não muda o símbolo: programas já compilados continuam passando o argumento, mas quem chamar de fora sem ele recebe lixo no registrador.
