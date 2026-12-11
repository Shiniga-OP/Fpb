# Classes

Este arquivo também cobre `#interface` (veja a seção Interfaces).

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

Dentro de um método, um nome solto é resolvido nesta ordem: variável local ou parâmetro, campo de instância de `este`, campo estático da classe. O nome solto só vale para campo estático escalar (`int`, `longo`, `flu`, `dobro`, `car*`...); para ponteiro de espaço, array e espaço por valor, use `Classe.campo`.

Uma chamada sem receptor, como `somar(1)`, também é resolvida pela classe: se `somar` não é variável local nem parâmetro e existe como método de instância da classe (ou de uma base), a chamada vale `este.somar(1)`. Um método chamado assim segue as regras de qualquer chamada de método, inclusive a tabela de métodos quando ele é sobreposto. Método `estatico` não entra: use `Classe.metodo()`.

## Campos

- Campo de instância: `tipo nome;` ou `tipo a, b;`. Segue as mesmas regras de disposição de um espaço (veja `espacos.md`).
- Campo de instância também pode ser **outro espaço ou classe por valor** (`Nome campo;`): ele mora dentro do objeto, é construído junto com ele e destruído junto com ele (veja `espacos.md`). O construtor e o destrutor do campo rodam sozinhos, nesta ordem: os campos internos são construídos antes do corpo do construtor da classe, e destruídos depois do corpo do destrutor.
- Campo estático: `estatico tipo nome [= valor];`. É uma declaração igual à de uma global de topo (veja `funcoes.md`), com o nome `Classe.campo`. Não entra no corpo do objeto. Acesso por `Classe.campo` ou por um objeto.
- Vale qualquer tipo que uma global aceita: escalares (`int`, `longo`, `flu`, `dobro`, `car*`...), `Nome*`, `Nome` por valor e array (`estatico int[4] v;`). O valor inicial segue as regras das globais: número, texto constante em `car*`, ou `novo Nome(...)` em ponteiro de espaço. Sem valor, o escalar começa em zero e o ponteiro começa nulo.
- A inicialização roda antes do primeiro comando de `inicio`. Numa biblioteca, roda quando o `.so` é carregado.
- `Classe.campo = valor;` grava na global. Em campo por valor, o conteúdo antigo é liberado e o novo é copiado (ou construído, se o valor não for do mesmo espaço). Array não pode ser atribuído, só os elementos: `Classe.v[i] = x;`.
- `@Classe.campo` dá o endereço da global.
- Constante: `estatico final tipo nome = valor;` vira um número em cada uso, sem variável global. O valor precisa ser um número constante.
- `final` em campo de instância não é suportado. Um campo não pode ser estático e de instância ao mesmo tempo. `#interface` não aceita campo estático.

```
#classe Limites {
    estatico final int MAXIMO = 100;
    estatico int usados = 0;
}

#classe Tempo {
    estatico longo ultimo;
    estatico flu dt = 0.0f;

    estatico flu att() {
        longo agora = Sistema.nano();
        se(Tempo.ultimo == 0) Tempo.ultimo = agora;
        longo d = agora - Tempo.ultimo;
        Tempo.ultimo = agora;
        Tempo.dt = (flu)d / 1000000000.0;
        retorne Tempo.dt;
    }
}
```

## Métodos

Sintaxe: `[@sobrepor] [@unico] [estatico] tipoRetorno nome(parametros) { corpo }`

```
c.somar(5);
int v = c.ler();
Limites.contar();
```

- `x.metodo(args)` chama `Classe_metodo(x, args)`.
- Dentro de um método de instância, `metodo(args)` equivale a `este.metodo(args)`.
- `Classe.metodo(args)` chama um método `estatico`, que não recebe `este`.
- Métodos `estatico` não recebem `este` e nunca passam pela tabela de métodos.
- O receptor pode ser qualquer expressão que resulte em um objeto: `a.b.metodo()` e `lista[i].metodo()`.

### Chamada direta e tabela de métodos

Uma classe só paga o custo da chamada virtual quando precisa dela. Há duas formas de chamar um método de instância:

- **Chamada direta:** o compilador chama `Classe_metodo` diretamente, pelo tipo declarado da variável. É a forma usada por padrão.
- **Pela tabela de métodos:** o objeto guarda, nos 8 primeiros bytes, o endereço de uma tabela com os métodos da classe real, e a chamada lê o endereço dali. O método executado é o da **classe real** do objeto, não o do tipo declarado da variável.

A tabela existe (e o cabeçalho de 8 bytes é acrescentado ao objeto, empurrando os campos para a posição 8) quando a hierarquia da classe tem **algum `@sobrepor`**, ou quando a classe é `@exportar`. Todas as classes da mesma hierarquia (a base e as derivadas) passam a ter o cabeçalho, para um `Base*` poder apontar para qualquer uma.

Quando a tabela existe, todo método de instância que não é `@unico` é chamado por ela. Se `x` é declarado como `Base*` mas aponta para uma `Derivada` que sobrepõe o método, roda o da `Derivada`. Métodos `@unico` continuam sendo chamados direto.

Construtor e destrutor **nunca** passam pela tabela: são sempre chamados direto, pelo tipo declarado (veja Construtor e Destrutor).

Uma chamada pela tabela é uma chamada por endereço, e vale o mesmo limite das chamadas por endereço: no máximo 8 argumentos inteiros e 8 flutuantes, **contando o `este`**, que é o primeiro argumento inteiro. Na prática, um método chamado pela tabela tem no máximo 7 parâmetros inteiros além do `este`.

Sem `@sobrepor` e sem `@exportar`, não há tabela: o objeto não tem cabeçalho, a chamada é direta, e não existe custo extra. Ou seja, só há comportamento "virtual" onde o programa o pede.

### `@exportar` em uma classe

```
@exportar
#classe Plugin {
    int valor;

    int obter() {
        retorne valor;
    }
}
```

`@exportar` antes de `#classe` força a tabela de métodos nessa classe e na hierarquia dela, de modo que um código de fora (outra biblioteca, outro idioma) possa chamar os métodos pela tabela, como em uma `#interface`. Os métodos `@unico` ficam de fora da tabela e são chamados direto.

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
- Com tabela de métodos, o construtor grava o endereço da tabela da classe real no cabeçalho antes de rodar o corpo.
- O construtor é sempre chamado direto, nunca pela tabela. Cada classe constrói o próprio objeto: não existe construtor "virtual".

Sem construtor, a lista `{ a, b }` dá um valor por campo, como em um espaço.

## Destrutor

`~Nome() { corpo }`. Não recebe parâmetros.

- Roda automaticamente no fim do escopo de toda variável por valor da classe, em ordem inversa à da declaração. Vale também para parâmetros por valor.
- Roda também antes de um `retorne`.
- Em uma atribuição `x = y` de variável por valor, o conteúdo antigo de `x` é liberado antes de receber o novo.
- Para objetos alocados na memória RAM (`Nome*`), nada é automático: use `apagar p;`, que chama o destrutor e devolve a memória (exige `mliberar` da biblioteca de memória).
- Com herança, o destrutor da classe roda primeiro e depois o de cada base.
- O destrutor nunca passa pela tabela de métodos, e `apagar` usa o **tipo declarado** do ponteiro: `apagar` em um `Base*` que aponta para uma `Derivada` roda só os destrutores de `Base` (e das bases dela). O destrutor da `Derivada` **não** roda, e o que ele liberaria vaza. Apague pelo tipo real (`Derivada*`) quando a classe tem destrutor.
- Os destrutores **não** rodam quando uma exceção (`lancar`) desfaz a pilha (veja `comandos.md`).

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
- Uma classe com o método `somar` muda o sentido de `p + n` quando `p` é `Nome*`: chama `somar` em vez de avançar o ponteiro (veja `operadores.md`).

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
- Como `Cao` tem um `@sobrepor`, a hierarquia ganha a tabela de métodos: `Animal` e `Cao` passam a ter o cabeçalho de 8 bytes, e `obterIdade` é chamado pela tabela (veja Métodos).
- `@sobrepor` é **obrigatório** ao redefinir um método que já existe em uma base, e é **erro** se nenhuma base tem o método. Construtor e destrutor não precisam dele.
- A base precisa existir, não pode haver herança circular, e um campo não pode repetir o nome de um campo da base.

### Construtor da base

Se a base tem construtor, ele roda **sozinho**, antes do corpo do construtor da derivada. Não há como passar argumentos a ele: o construtor da base só pode ter o `este`, sem parâmetros. Uma base cujo construtor tem parâmetros é erro de compilação na derivada.

```
#classe Animal {
    int idade;

    Animal() {
        idade = 1;
    }
}

#classe Cao herda Animal {
    int latidos;

    Cao() {
        latidos = 0;
    }
}
```

Aqui, ao construir um `Cao`, o construtor de `Animal` roda primeiro (`idade` vale 1) e depois o de `Cao`. Para dar um valor diferente à base, atribua os campos dela no corpo do construtor da derivada.

### `@unico`

Todo método de instância pode ser sobreposto por uma classe derivada. `@unico` impede isso: marca o método como definitivo, e ele é chamado direto, sem passar pela tabela de métodos.

```
#classe Ser {
    nulo info() {
        escreverf("Categoria: %t\n", este.categ());
    }

    @unico
    car* categ() {
        retorne "Ser";
    }
}

#classe Humano herda Ser {
    @sobrepor
    nulo info() {
        escreverf("Humano, categoria: %t\n", este.categ());
    }
}
```

Na classe `Humano`, `@sobrepor car* categ() { ... }` seria erro de compilação, porque `categ` é `@unico`; já `info` pode ser sobreposto.

- `@unico` vai antes do método, como `@sobrepor`.
- Sobrepor um método `@unico` de uma base é **erro de compilação**.
- Um método que sobrepõe outro (`@sobrepor`) também pode ser `@unico`, para travar a cadeia daquele ponto em diante.
- Marcar como `@unico` os métodos que nunca serão sobrepostos é a forma de manter a chamada direta (mais rápida) em uma classe que tem tabela de métodos.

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

## Interfaces

Uma `#interface` é uma lista de métodos sem corpo. Serve para chamar um objeto cujo código vem de fora (como uma biblioteca em outra linguagem) pela **tabela de funções** dele.

```
#interface Leitor {
    iid 0x1122334455667788, 0x99AABBCCDDEEFF00;

    int ler(car* destino, int tamanho);
    nulo fechar();
    @consulta nulo* obterInterface(nulo* iid, nulo* destino);
}

nulo usar(Leitor* l) {
    car[64] buf;
    int n = l.ler(buf, 64);
    l.fechar();
}
```

Como funciona:

- O objeto é um `Interface*`. Os primeiros 8 bytes dele (`obj[0]`) guardam o endereço da tabela de funções, e a posição de cada método na tabela é a **ordem de declaração** na interface. Quem cria o objeto monta a tabela: a linguagem só lê. Uma classe `@exportar` monta uma tabela desse mesmo formato (veja Métodos).
- `obj.metodo(args)` lê a tabela, pega a função da posição do método e chama por endereço, passando `obj` como primeiro argumento (o `este`). No máximo 8 argumentos inteiros e 8 flutuantes, contando o `obj`.
- Não há conferência de assinatura em tempo de execução: a tabela precisa bater com a declaração.
- Um método com retorno pode ser usado como valor. Um método `nulo` não.

Regras:

- Só métodos comuns, sem corpo, terminados em `;`. Campo, construtor, destrutor, `estatico`, `final`, `@sobrepor`, `@lista` e `representante` são erro, e `#interface` não herda de outra classe.
- Não se declara variável por valor (`Leitor l;`), nem `novo Leitor`, nem lista `{ ... }`: use sempre `Leitor*`.
- `Leitor*` pode ser parâmetro, variável local ou global, como qualquer ponteiro de espaço.

### `iid`

`iid n1, n2;` dentro da interface dá a ela um identificador de 16 bytes (dois números de 8 bytes). `Leitor.iid` vale o endereço de um array de 2 `longo` com esse valor, emitido uma vez por interface.

### `@consulta`

Marca o método que pergunta a um objeto se ele também implementa outra interface. Só vale em `#interface` e exige exatamente 2 parâmetros: `(iid, destino)`.

```
Leitor* l = ...;
Escritor* e = l.obterInterface(Escritor);
se(e != nulo) { e.escrever("ola"); }
```

Em `obj.obterInterface(Tipo)`, o compilador passa o `iid` de `Tipo` e um buffer de 8 bytes zerado, e devolve o ponteiro já como `Tipo*` (0 se a chamada falhou). `Tipo` precisa ter `iid` e não pode ser o nome de uma variável.

Essa forma só vale quando há **um único argumento**, que é um identificador, nome de uma interface com `iid`, e que não é o nome de uma variável local. Em qualquer outro caso, a chamada é tratada como uma chamada comum pela tabela, com os argumentos passados como estão.

## Armadilhas

- Sobrepor um método marcado `@unico` é erro.
- Método estático com `@sobrepor` é erro.
- `@lista` não vale em estático, construtor nem destrutor.
- Chamar um método em algo que não é um objeto dá erro ("não é um espaço, não tem métodos").
- Dentro de uma classe, `nome()` procura nesta ordem: variável local (ponteiro de função), método da classe ou das bases, função global. Um método com o mesmo nome de uma função global esconde a global dentro da classe: para chamar a global, só renomeando uma das duas.
- Em `#interface`, a ordem dos métodos é a posição na tabela de funções: reordenar a declaração quebra a compatibilidade com quem criou o objeto.
- Sem `@sobrepor` na hierarquia e sem `@exportar`, os métodos **não** são virtuais: chamar pelo tipo declarado da variável chama o método desse tipo.
- Construtor e destrutor nunca são virtuais, nem quando a hierarquia tem tabela. `apagar` em um `Base*` que aponta para uma `Derivada` roda só o destrutor de `Base`: o da `Derivada` não roda.
- O construtor da base roda sozinho e só pode ter o `este`: uma base com construtor que recebe parâmetros é erro.
- O limite de 8 argumentos inteiros e 8 flutuantes vale também para métodos chamados pela tabela (`@sobrepor`, `@exportar`), e o `este` conta como um dos inteiros.
- Um objeto de uma hierarquia com tabela tem 8 bytes a mais: o `bytes(Classe)` já os conta, mas qualquer conta feita à mão sobre os campos erra por 8.
- Nomes que começam com `.` (como `.criar` e `.liberar`, os nomes internos do construtor e do destrutor) não podem ser escritos no código fonte.
