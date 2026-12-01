# Classes

Uma `#classe` é um `#espaco` (os campos) mais funções associadas (os métodos). Internamente, cada método `metodo` da classe `Nome` vira uma função chamada `Nome_metodo`, com um parâmetro `este` (do tipo `Nome*`) na frente.

## Declaração

```
#classe Contador {
    int valor;

    Contador(int inicial) {
        valor = inicial;
    }

    nulo somar(int n) {
        valor += n;
    }

    int ler() {
        retorne valor;
    }
}
```

Dentro de um método, um nome solto é resolvido nesta ordem: variável local ou parâmetro, campo de instância de `este`, campo estático da classe.

## Campos

- Campo de instância: `tipo nome;` ou `tipo a, b;`. Segue as mesmas regras de disposição de um espaço (veja `espacos.md`).
- Campo estático: `estatico tipo nome = constante;`. É uma variável global, não entra no corpo do objeto. O valor inicial é sempre uma constante inteira (0 se omitido). Acesso por `Classe.campo` ou por um objeto.
- Constante: `estatico final tipo nome = valor;` vira um número em cada uso, sem variável global. É o único jeito de ter `flu` ou `dobro` estáticos.
- `final` em campo de instância não é suportado. Um campo não pode ser estático e de instância ao mesmo tempo.

```
#classe Limites {
    estatico final int MAXIMO = 100;
    estatico int usados = 0;
}
```

## Métodos

Sintaxe: `[@sobrepor] [estatico] tipoRetorno nome(parametros) { corpo }`

```
c.somar(5);
int v = c.ler();
Limites.contar();
```

- `x.metodo(args)` chama `Classe_metodo(x, args)`.
- `Classe.metodo(args)` chama um método `estatico`, que não recebe `este`.
- O método é procurado na classe do **tipo declarado** da variável, e depois nas bases. O método nunca é escolhido pela classe real do objeto: se `x` é declarado como `Base*` mas aponta para uma `Derivada`, o método chamado é o da `Base`.
- O receptor pode ser qualquer expressão que resulte em um objeto: `a.b.metodo()` e `lista[i].metodo()`.

## Construtor

`Nome(parametros) { corpo }`. Tem retorno `nulo` e não aceita `estatico`, `final` nem `@sobrepor`.

```
Contador a = { 10 };
Contador b = novo Contador(10);
Contador c;
Contador* d = novo Contador(10);
```

- `Contador a = { 10 };` chama o construtor com os valores da lista como argumentos.
- `Contador b = novo Contador(10);` constrói direto na variável, sem alocar na memória RAM nem copiar.
- `Contador c;` chama o construtor sem argumentos (só `este`), se existir. Senão, zera os campos.
- `novo Contador(10)` aloca na memória RAM, chama o construtor e devolve o ponteiro. Também vale como valor inicial de uma global: `estatico Contador* g = novo Contador(10);` (a construção roda quando o programa inicia), e `estatico Contador g = novo Contador(10);` para a global por valor.
- `Contador x = valor;`, quando `valor` não é um `Contador`, chama o construtor com 1 parâmetro. Serve como conversão: com uma classe `Texto` que tem `Texto(car* origem)`, `Texto t = "abc";` funciona.

Sem construtor, a lista `{ a, b }` dá um valor por campo, como em um espaço.

## Destrutor

`~Nome() { corpo }`. Não recebe parâmetros.

- Roda automaticamente no fim do escopo de toda variável por valor da classe, em ordem inversa à da declaração. Vale também para parâmetros por valor.
- Roda também antes de um `retorne`.
- Em uma atribuição `x = y` de variável por valor, o conteúdo antigo de `x` é liberado antes de receber o novo.
- Para objetos alocados na memória RAM (`Nome*`), nada é automático: use `apagar p;`, que chama o destrutor e devolve a memória (exige `mliberar` da biblioteca de memória).
- Com herança, o destrutor da classe roda primeiro e depois o de cada base.

## Cópia e transferência

`Contador b = a;` e `b = a;` copiam o objeto:

- Se a classe tem um método `copiar(origem)` (um parâmetro além de `este`), ele é chamado.
- Se não tem `copiar` nem destrutor, a cópia é rasa, campo a campo.
- Se tem destrutor e não tem `copiar`, é erro de compilação: a cópia rasa liberaria o mesmo buffer duas vezes.

Quando a origem é um **temporário** (o resultado de um operador, por exemplo), o conteúdo é transferido: os campos são copiados, só a memória alocada do temporário é devolvida e o destino vira o dono. Nenhum `copiar` nem destrutor roda sobre o temporário.

Parâmetro por valor (`nulo f(Contador c)`) recebe uma cópia feita pelo chamador, com as mesmas regras.

## Operadores

Se o operando da esquerda é um objeto da classe, `a + b` chama o método `somar`. Os métodos de cada operador estão na tabela de `tipos.md`.

```
#classe Vetor2 {
    int x, y;

    Vetor2* somar(Vetor2 outro) {
        Vetor2* r = { x + outro.x, y + outro.y };
        retorne r;
    }
}
```

Regras:

- O método precisa ter exatamente um parâmetro além de `este`, e não pode ser `nulo`.
- Se o retorno é `Nome*`, o resultado é um temporário na memória RAM. Ele é transferido para quem o recebe, ou liberado (destrutor e `mliberar`) no fim do comando.
- Se o parâmetro é um espaço por valor, o operando da direita vira uma cópia. Se o operando da direita é de outro tipo (como um texto literal), é construído um temporário pelo construtor de 1 parâmetro.
- Exige `malocar` e `mliberar`, ou seja, a biblioteca de memória.

## Herança

```
#classe Animal {
    int idade;

    int obterIdade() {
        retorne idade;
    }
}

#classe Cao herda Animal {
    int latidos;

    @sobrepor
    int obterIdade() {
        retorne idade + 1;
    }
}
```

- Os campos da base vêm primeiro na disposição, então um `Cao*` serve onde se espera um `Animal*`.
- Métodos são procurados subindo a cadeia de bases.
- `@sobrepor` é **obrigatório** ao redefinir um método que já existe em uma base, e é **erro** se nenhuma base tem o método. Construtor e destrutor não precisam dele.
- A base precisa existir, não pode haver herança circular, e um campo não pode repetir o nome de um campo da base.
- O método não é escolhido pela classe real do objeto (veja Métodos).

## `@lista`

Marca o método que recebe cada item de uma lista `{ a, b, c }`. Precisa de exatamente um parâmetro além de `este`.

```
#classe Soma {
    int total;

    @lista
    nulo adicionar(int n) {
        total += n;
    }
}

nulo inicio() {
    Soma s = { 1, 2, 3 };
}
```

O objeto começa como em `Soma s;` (construtor sem argumentos, ou campos zerados), e `s.adicionar(item)` é chamado para cada item. Um item `{ ... }` aninhado vira uma variável oculta do tipo do parâmetro do método (que precisa ser um espaço por valor), construída do mesmo jeito.

## `representante`

Marca um campo ponteiro como o "valor" da classe. Só pode haver um por classe, e só em campos `T*`.

```
#classe Texto {
    representante car* dados;
    int tamanho;
}
```

Com isso:

- `t[i]` indexa o campo representante: vale `t.dados[i]`.
- Onde se espera um `car*`, um `Texto` vale o campo `dados`, não o objeto. Passar `t` para uma função que recebe `car*` entrega `t.dados`.

## Armadilhas

- Método estático com `@sobrepor` é erro.
- `@lista` não vale em estático, construtor nem destrutor.
- Chamar um método em algo que não é um objeto dá erro ("não é um espaço, não tem métodos").
- Nomes que começam com `.` (como `.criar` e `.liberar`, os nomes internos do construtor e do destrutor) não podem ser escritos no código fonte.
