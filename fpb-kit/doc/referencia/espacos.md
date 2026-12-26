# Espaços

Um `#espaco` é um tipo composto só com campos. Para ter construtor, destrutor e métodos, use uma `#classe` (veja `classes.md`): ela é um espaço com funções associadas.

## Declaração

```
#espaco Ponto {
    int x;
    int y;
}
```

Vários campos do mesmo tipo podem ser declarados juntos:

```
#espaco Ponto {
    int x, y;
}
```

Um campo pode ser de qualquer tipo de valor, um ponteiro (`car*`, `int*`...), `nulo*`, `Outro*` (ponteiro para outro espaço), `Outro**` (ponteiro de ponteiro) ou `Outro` (outro espaço **por valor**, veja abaixo).

Erros de declaração: nome de espaço repetido (inclusive vindo de uma biblioteca incluída) e nome de campo repetido no mesmo espaço.

## Campo array

Um campo pode ser um array: `tipo[N] nome;`. Os `N` elementos moram dentro do próprio objeto.

```
#espaco Faixas {
    int[16] celulas;
    longo[16] inicio, fim;
}

nulo inicio() {
    Faixas f;
    f.celulas[0] = 2;
    int* p = f.celulas;
}
```

- O tipo do elemento é um tipo de valor ou um ponteiro de valor. Espaço por valor e `Nome*` não valem.
- `N` é um número maior que zero, numa única dimensão. `tipo[]` não vale em campo.
- `f.celulas` vale o endereço do primeiro elemento (`int*`, no exemplo), e `@f.celulas` vale o mesmo. Dentro de um método, `celulas` e `celulas[i]` também valem.
- Só os elementos podem ser atribuídos: `f.celulas = p` é erro.
- Não aceita valor padrão, `representante` nem lista `{ ... }` como valor do campo.
- Copiar o objeto copia todos os elementos.
- Em um método, `bytes(celulas)` vale o tamanho do array inteiro (64, no exemplo).
- Zerar e copiar geram uma instrução por elemento, então arrays muito grandes aumentam bastante o código.

## Valor padrão de campo

Um campo pode ter um valor padrão: `tipo nome = valor;`. Em `tipo a = 1, b = 2;` cada nome tem o seu próprio valor.

```
#espaco Config {
    int largura = 80;
    int altura = 24, margem = 2;
    car* titulo = "sem titulo";
    int cor;
}
```

- O padrão é gravado em todo objeto novo (`Config c;`, `novo Config`, global, temporário), depois de zerar os campos e **antes** do construtor, que enxerga os valores e pode sobrescrevê-los.
- Com herança, os padrões da base são gravados primeiro.
- O campo sem padrão começa em zero.
- Vale qualquer expressão, mas ela é calculada a cada criação, na função que cria o objeto: prefira números, textos, constantes e globais.
- Campo de espaço por valor (`Outro campo;`) não aceita padrão.
- Cópia (`b = a`, argumento por valor, retorno) não regrava os padrões: vale o conteúdo copiado.
- Numa tabela global de espaços (`estatico Nome[] ...`), o campo que a lista não cobre fica zero, sem o padrão.

## `enum` dentro de espaço

Um `enum` pode ser declarado dentro de um `#espaco` ou de uma `#classe`. Ele não cria campo nem ocupa espaço no objeto: só define constantes.

```
#classe Luz {
    enum Estado { APAGADA, ACESA = 5 }
    int estado = Estado.APAGADA;
}

nulo inicio() {
    Luz.Estado e = Luz.Estado.ACESA;
}
```

- Dentro do próprio espaço vale `Estado.APAGADA`. Fora dele, `Luz.Estado.APAGADA`.
- O nome solto (`APAGADA`) não vale.
- Enums de espaços diferentes podem ter o mesmo nome.
- O nome do enum só vale como tipo `int` dentro do espaço que o declara (fora dele, escreva `Espaco.Nome`). Um `enum Nome` em outro espaço é uma declaração nova, não um uso do primeiro.
- `Estado` (dentro) e `Luz.Estado` (fora) valem como o tipo `int`.

## Disposição na memória

Os campos ficam na ordem em que foram declarados. Cada campo é alinhado à própria largura (um `int` começa numa posição múltipla de 4, um `longo` numa múltipla de 8; um campo array usa o alinhamento do elemento e ocupa `N` vezes a largura dele), então pode haver espaço vazio entre campos. O tamanho total é arredondado para o maior alinhamento entre os campos.

```
#espaco Exemplo {
    car a;
    int b;
}
```

Aqui `a` fica na posição 0, `b` na posição 4, e o tamanho total é 8. Use `bytes(Exemplo)` para obter o tamanho sem fazer a conta.

Em uma classe cuja hierarquia tem **tabela de métodos** (veja `classes.md`), os primeiros 8 bytes do objeto guardam o endereço da tabela, e os campos começam depois, na posição 8. Um espaço (`#espaco`) nunca tem esse cabeçalho.

## Por valor e por ponteiro

| Forma | O que é |
|---|---|
| `Ponto p;` | o corpo mora na pilha da função, e `p` guarda o endereço dele |
| `Ponto* p;` | um ponteiro para um espaço que mora em outro lugar |
| `Ponto** p;` | um ponteiro para vários `Ponto*`: `p[i].x` lê o campo do `i`-ésimo, e `p.x` é erro |

O acesso aos campos é igual nos dois casos: `p.x`.

## Espaço dentro de espaço

Um campo `Nome campo;` guarda o corpo de outro espaço dentro do espaço que o declara. O acesso encadeia como sempre (`a.b.c`).

```
#espaco Cor {
    int r, g, b;
}

#espaco Pixel {
    int x, y;
    Cor cor;
}

nulo inicio() {
    Pixel p;
    p.cor.r = 255;
}
```

- O espaço interno entra no tamanho e no alinhamento do externo.
- `Pixel p;` já zera (ou constrói) o interno. Se o interno é uma classe com construtor, ele é chamado sem argumentos; com destrutor, ele roda quando `p` sai do escopo ou é apagado com `apagar`. Isso vale também quando o externo é um `#espaco` simples.
- Copiar o externo (`b = a`) copia também o interno, com as mesmas regras de cópia de uma classe (`copiar`, ou cópia rasa se não há destrutor).
- Um espaço não pode conter a si mesmo por valor, direta ou indiretamente: é erro de compilação. Para uma estrutura que se repete (lista, árvore), use `Nome*`.

## Inicialização

```
Ponto a;
Ponto b = { 1, 2 };
Ponto c = b;
```

- `Ponto a;` zera todos os campos. Os que têm valor padrão recebem o padrão.
- `{ 1, 2 }` dá um valor para cada campo, na ordem de declaração. A quantidade precisa ser igual à de campos, senão é erro.
- `Ponto c = b;` copia o conteúdo campo a campo. Os dois precisam ser do mesmo espaço.

Se o espaço é uma classe com construtor, as regras são outras: veja `classes.md`.

## Acesso a campos

```
Ponto p = { 1, 2 };
p.x = 10;
p.y += 5;
int soma = p.x + p.y;
```

`++`, `--` e os operadores compostos (`+=`, `-=`, `*=`, `&=`, `<<=` etc.) funcionam em campos.

Um campo do tipo `Outro*` permite encadear: `a.b.c`, onde `b` é um campo `Outro*` de `a` e `c` é um campo de `Outro`.

`@p.x` é o endereço do campo `x` dentro de `p`.

## Espaços na memória RAM

```
Ponto* q = { 3, 4 };
Ponto* r = novo Ponto;
apagar q;
```

- `Ponto* q = { ... };` e `novo Ponto` alocam o corpo na memória RAM. Exigem a função `malocar`, ou seja, incluir a biblioteca de memória.
- Sem construtor, `novo Ponto` zera os campos. Passar argumentos a `novo` sem ter construtor é erro.
- Quem aloca é o dono, e libera com `apagar`. Não há liberação automática no fim do escopo para `Nome*`.

## Vetores de espaços

Um ponteiro para espaço indexa de corpo em corpo: `p[i]` é o espaço que mora em `p + i * bytes(Ponto)`.

```
int soma = p[2].x + p[3].y;
p[1] = outro;
```

`p[1] = outro` copia o corpo de `outro` para a posição 1, e `outro` precisa ser do mesmo espaço (ou de um que herda dele).

A soma `p + n` também anda por corpos: com `Ponto* p`, ela soma `n * bytes(Ponto)` bytes e o resultado continua `Ponto*`, então pode ser guardado direto em outro ponteiro de espaço:

```
Ponto* q = p + 2;
int x = q[0].x;
```

Os ponteiros de valor (`int*`, `car*`...) andam do mesmo jeito, por elementos: `p + n` soma `n * tamanho do elemento` bytes (veja `operadores.md`). Se o espaço é uma classe com o método `somar`, `p + n` chama o método em vez de avançar: use `p[i]`.

Comparar dois `Nome*` com `==` ou `!=` compara os **endereços**. Nos ponteiros de valor a comparação é pelo conteúdo, e o `@` força o endereço (veja `operadores.md`).

## Como parâmetro e retorno

- `nulo f(Ponto p)`: a função recebe uma **cópia**. Alterar `p` dentro da função não afeta o original.
- `nulo f(Ponto* p)`: a função recebe o endereço, e alterações valem para o original.
- `Ponto f()`: a função devolve o objeto por valor. Quem chama reserva o corpo do resultado, e o `retorne` copia o valor para lá (veja `funcoes.md`).
- `Ponto* f()`: a função devolve o endereço de um objeto que mora em outro lugar.

## Variáveis globais

- `estatico Ponto p;` e `estatico Ponto p = expressao;` declaram um espaço global por valor. O corpo é alocado na memória RAM quando o programa inicia. Lista de inicialização `{ ... }` ainda não é suportada em um espaço global único; em um array global de espaços ela vale (veja `tipos.md`).
- `estatico Ponto* p;` e `estatico Ponto* p = nulo;` declaram um ponteiro global, que começa nulo. Depois ele recebe o objeto com `=`, em qualquer função: `p = novo Ponto;`.
- `estatico Ponto* p = novo Ponto;` também vale: o objeto é alocado e construído quando o programa inicia, e `p` já começa apontando para ele. Com construtor, os argumentos podem usar outras globais declaradas antes: `estatico No* n = novo No(contador);`. Exige a biblioteca de memória, como qualquer `novo`.
- O ponteiro global é lido da memória a cada uso, então uma função enxerga a troca feita por outra. Funcionam `p.x`, `p.x = e`, `p.metodo()`, `p[i]` e `apagar p`.
- Lista `{ ... }` como valor inicial de `estatico Ponto* p` é erro: use `novo` ou atribua dentro de uma função.
- Atribuir a um ponteiro global um ponteiro de outro espaço é erro. Um `Derivada*` serve onde se espera `Base*`, mas o contrário não.

## Armadilhas

- Uma variável de espaço por valor só pode receber um espaço do mesmo tipo. Um `Derivada*` serve onde se espera `Base*`, mas o contrário não.
- Atribuição de espaço por valor só vale como comando: não pode ser usada como valor dentro de uma expressão (`a = (b = c)` com espaços é erro).
- `apagar` em variável por valor é erro: o destrutor, se houver, já roda no fim do escopo.
- Array dentro de função (`tipo[N]`) só aceita tipos de valor, não espaços. Para vários espaços seguidos use um ponteiro e `p[i]`. Só o array global aceita espaços (veja `tipos.md`).
- Um espaço com destrutor e sem método `copiar` não pode ser copiado: a cópia rasa liberaria o mesmo buffer duas vezes.
- Um espaço que se contém por valor (`#espaco No { No filho; }`) é erro: use `No* filho;`.
- O tamanho de uma classe com tabela de métodos inclui os 8 bytes do cabeçalho: não some `bytes` de campos à mão.
- `p + n` anda `n` elementos em qualquer ponteiro: `n` corpos em `Nome*`, `n * tamanho do elemento` bytes em `int*`, `car*` etc.
- `==` entre dois `Nome*` compara endereços, mas entre dois `int*` (ou outro ponteiro de valor) compara o conteúdo: não confunda os dois.
