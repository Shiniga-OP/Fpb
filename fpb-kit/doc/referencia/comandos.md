# Comandos

Os comandos que ficam dentro do corpo de uma função e as condições usadas por eles.

## Blocos e escopo

Um bloco é uma sequência de comandos entre `{` e `}`. Onde a linguagem espera um bloco (`se`, `senao`, `enquanto`, `por`), também vale um único comando sem chaves.

```
se(x > 0) {
    y = 1;
    z = 2;
}
se(x > 0) y = 1;
```

Uma variável declarada dentro de um bloco só existe até o fim dele. No fim do bloco, os destrutores das variáveis de classe declaradas ali rodam, em ordem inversa à da declaração (veja `classes.md`).

Comentários: `// até o fim da linha` e `/* em bloco */`.

## Declaração de variável

```
int a = 10;
car* texto = "ola";
int[4] notas;
Ponto p = { 1, 2 };
final int MAXIMO = 100;
```

Os tipos e as formas de inicialização estão em `tipos.md`, `espacos.md` e `classes.md`.

## Atribuição

```
a = 5;
a += 2;
p.x = 3;
notas[1] = 8;
q.lista[i].valor = 1;
```

Os destinos válidos são uma variável, um campo (`p.x`), uma posição (`v[i]`) e combinações como `a.b[i].c`.

Operadores compostos: `+=`, `-=`, `*=`, `/=`, `%=`, `&=`, `|=`, `^=`, `<<=`, `>>=`. Além deles, `++` e `--`, tanto posfixos (`i++`) quanto prefixos (`++i`), que como comando fazem a mesma coisa. `a += e` equivale a `a = a + e`, e `a++` equivale a `a = a + 1`.

Em um destino com chamada de função dentro (como `v[f()] += 1` ou `v[f()]++`), os compostos e `++`/`--` são erro, porque o destino seria avaliado duas vezes. Use uma variável auxiliar.

Uma atribuição também pode ser usada como valor, e associa à direita:

```
a = b = c = 0;
```

`++x` e `--x` valem o valor novo. `x++` e `x--` valem o valor antigo.

Uma variável `final` não pode ser alterada.

## Chamada de função

```
escreverl("ola");
c.somar(5);
Limites.contar();
```

Uma função só pode ser chamada se foi declarada ou veio de uma biblioteca incluída com `#incluir`. Senão é erro: "Função 'nome' não foi declarada (faltou #incluir a biblioteca correta?)". Chamadas de método estão em `classes.md`. Dentro de um método, `metodo()` sem receptor chama o método de `este`.

## `se` e `senao`

```
se(nota >= 7) {
    escreverl("aprovado");
} senao se(nota >= 5) {
    escreverl("recuperacao");
} senao {
    escreverl("reprovado");
}
```

Forma: `se(condicao) bloco` e, opcionalmente, `senao bloco` ou `senao se(...)`. A palavra `senão` com acento também é aceita.

## `escolher` e `caso`

Escolhe um corpo pelo valor de uma expressão, sem precisar encadear `se`/`senao`.

```
escolher(dia) {
    caso 1, 7:
        fim = verdade;
    caso 2:
        escreverl("segunda");
    senao:
        fim = falso;
}
```

- `caso a, b:` aceita vários valores separados por vírgula. O corpo roda se o valor for igual a qualquer um deles.
- `senao:` é o corpo para quando nenhum `caso` bateu, e só pode haver um por `escolher`.
- **Não há queda** entre os casos: terminado o corpo de um `caso`, o `escolher` acaba. Não existe um comando para passar ao caso seguinte.
- O valor do `escolher` é avaliado **uma vez**, mesmo que haja vários `caso`.
- Só valem valores numéricos (inteiros, caracteres, constantes, `enum`) e ponteiros. Flutuante e espaço por valor são erro.
- Cada corpo tem escopo próprio: uma variável declarada em um `caso` não existe nos outros nem depois do `escolher`.
- O `escolher` não é um laço: ele é expandido para `se`/`senao`. Por isso `pare` e `continue` dentro dele valem para o laço de fora, e sem laço de fora são erro. O `pare` **não** sai do `escolher`.

## `enquanto`

```
int i = 0;
enquanto(i < 10) {
    i++;
}
```

Repete o bloco enquanto a condição for verdadeira, e a condição é avaliada de novo a cada volta. `enq` é uma forma abreviada de `enquanto`.

## `por`

```
por(int i = 0; i < 10; i++) {
    soma += i;
}
```

Forma: `por(inicio; condicao; passo) bloco`.

- O início pode ser uma declaração ou uma atribuição, e pode ficar vazio.
- O passo precisa ser uma atribuição (`i = i + 1`, `i += 1`, `i++`, `++i`, `--i`, `p.n++`) ou uma chamada de método (`it.proximo()`), e pode ficar vazio. Uma chamada de função comum não serve como passo.
- A condição é obrigatória.
- A variável declarada no início só existe dentro do `por`.

O `por` é uma forma curta de `inicio; enquanto(condicao) { corpo; passo; }`.

### `por` sobre um objeto

```
Vetor<int> v = { 3, 5, 8 };
por(int x : v) {
    soma += x;
}

Vetor<Ponto> pontos;
por(Ponto p : pontos) {
    p.x += 1;
}
```

Forma: `por(Tipo nome : objeto) { corpo }`. Percorre os elementos do primeiro ao último, e funciona em qualquer objeto que tenha os campos `dados` (o endereço dos elementos) e `tam` (quantos são), como `Vetor<T>`, `Acumulador` e `Texto`. Por dentro é reescrito para um `por` comum:

```
por(longo $iN = 0; $iN < v.tam; $iN++) { int x = v.dados[$iN]; corpo }
```

- Quando o tipo é o nome de um espaço sem `*` (`Ponto p`), `p` não é uma cópia: é o endereço do elemento dentro do vetor (por dentro vira `Ponto* p = v.dados + $iN`). `p.x = 1` altera o elemento, e não há `copiar` nem destrutor envolvidos.
- Em qualquer outro tipo (`int x`, `car* s`, `Ponto* q`...), `x` é uma cópia do valor do elemento. Alterá-lo não muda o vetor.
- `pare` e `continue` valem como em qualquer `por`.
- O objeto precisa ser uma variável ou campos encadeados (`v`, `a.b`, `a.b.c`), porque aparece no teste e no corpo a cada volta. Uma chamada (`f()`) é erro.
- O corpo precisa estar entre chaves.
- Não adicione nem remova elementos do vetor dentro da volta: `tam` é lido a cada passo, mas `add` pode mover os `dados`.
- `Vetor`, `Acumulador` e `Texto` servem. O `Mapa` não tem `dados` e `tam` com esse sentido: use `proximo`/`chaveEm`/`valorEm` (veja `mapa.md`).

### `por` sobre um array

```
car*[] nomes = { "ana", "bia", "caio" };
por(car* n : nomes) {
    escreverl(n);
}
```

Um array declarado com tamanho (`int[4] v`) ou com o tamanho pela lista (`car*[] nomes = { ... }`) também serve como objeto. O array não tem `tam` nem `dados`, então o `por` usa o tamanho da declaração e lê `nomes[$iN]`:

```
por(longo $iN = 0; $iN < 3; $iN++) { car* n = nomes[$iN]; corpo }
```

- O array precisa estar declarado antes, em um escopo que ainda esteja aberto no `por`: na mesma função, ou como `estatico` global. Um array de outro bloco já fechado não vale.
- Se uma variável que não é array tem o mesmo nome e foi declarada depois, vale ela. Parâmetro e campo de espaço não entram nessa conta: não use um com o mesmo nome de um array visível.
- Um ponteiro (`int* p`) não serve, porque o tamanho não é conhecido: use o `por` comum.
- Num array global de espaços (`estatico Ponto[] pontos`), `Ponto p` é o endereço do elemento, como no vetor.
- As regras do objeto (variável ou campos encadeados, corpo entre chaves, `pare` e `continue`) são as mesmas.

## `pare`

```
enquanto(verdade) {
    int c = ler();
    se(c == 0) pare;
    processar(c);
}

por(int i = 0; i < n; i++) {
    se(v[i] == alvo) {
        achou = i;
        pare;
    }
}
```

Sai do laço mais interno (`enquanto` ou `por`) e continua no comando seguinte a ele. Funciona de dentro de `se`/`senao` e de `escolher` aninhados no laço, e em laços aninhados só sai do que o contém.

- Em um `por`, o `pare` pula o passo: `i` fica com o valor que tinha.
- Antes de sair, os destrutores das variáveis de classe declaradas dentro do corpo do laço rodam, igual ao `retorne` faz com o escopo da função. A variável declarada no início do `por` continua viva até o fim do `por`, que é onde ela é liberada.
- Fora de um laço é erro: "'pare' só vale dentro de um laço". Um `se` ou um `escolher` sozinho não conta como laço.
- O `;` final é opcional, como nos outros comandos.
- Dentro de um `tentar` que está no laço, o `pare` também desfaz o contexto da exceção (veja `tentar`).

Para pular para a próxima volta sem sair do laço, use `continue`. Para sair de dentro de uma função, use `retorne`.

## `continue`

```
por(int i = 0; i < n; i++) {
    se(v[i] < 0) continue;
    soma += v[i];
}

int i = 0;
enquanto(i < n) {
    i++;
    se(v[i - 1] == 0) continue;
    processar(v[i - 1]);
}
```

Pula o resto do corpo do laço mais interno (`enquanto` ou `por`) e começa a próxima volta. Funciona de dentro de `se`/`senao` e de `escolher` aninhados no laço, e em laços aninhados só afeta o que o contém.

- Em um `enquanto`, o `continue` volta direto para a condição, que é avaliada de novo. Atenção: se a variável da condição só muda no fim do corpo, o `continue` pula essa mudança e o laço pode nunca terminar.
- Em um `por`, o `continue` **executa o passo** antes de testar a condição. Isso é o contrário do `pare`, que pula o passo. No primeiro exemplo acima, o `i++` roda mesmo quando o `continue` é executado.
- Antes de pular, os destrutores das variáveis de classe declaradas dentro do corpo do laço rodam, igual ao `pare`. A variável declarada no início do `por` continua viva, porque o `por` ainda não terminou.
- Fora de um laço é erro: "'continue' só vale dentro de um laço". Um `se` ou um `escolher` sozinho não conta como laço.
- O `;` final é opcional, como nos outros comandos.
- Dentro de um `tentar` que está no laço, o `continue` também desfaz o contexto da exceção (veja `tentar`).

## `tentar`, `pegar` e `lancar`

Tratamento de exceções: `lancar` interrompe o fluxo normal, e o `pegar` do `tentar` ativo mais próximo continua dali.

```
#classe Erro {
    int codigo;
}

nulo dividir(int a, int b) {
    se(b == 0) {
        Erro* e = novo Erro;
        e.codigo = 7;
        lancar e;
    }
}

nulo inicio() {
    tentar {
        dividir(1, 0);
        escreverl("não chega aqui");
    } pegar(Erro* e) {
        escreverf("erro %d\n", e.codigo);
        apagar e;
    }
}
```

Formas:

- `tentar { ... } pegar(Nome* e) { ... }`: o bloco do `pegar` roda se algo for lançado dentro do `tentar` (inclusive em funções chamadas por ele). `e` é a variável que recebe o valor lançado, e só existe dentro do `pegar`.
- `lancar expressao;`: lança um ponteiro para um objeto de um espaço ou classe (`Nome*`). Uma variável por valor é erro: lance o ponteiro, como `novo Erro`. A palavra é só `lancar`, sem acento.

Regras:

- O `pegar` captura **qualquer** valor lançado, qualquer que seja o tipo: o `Nome*` só diz como `e` é visto dentro do bloco. Não há vários `pegar` por `tentar`, nem escolha pelo tipo.
- Quem aloca o objeto lançado é o dono dele: o `pegar` precisa liberar com `apagar e;` quando for o caso.
- **Nenhum destrutor roda** ao desfazer a pilha até o `pegar`: variáveis de classe declaradas entre o `tentar` e o `lancar` não são destruídas. Libere recursos antes de lançar, ou guarde-os em ponteiros que o `pegar` possa liberar.
- `tentar` pode ser aninhado, e o `lancar` vai para o `pegar` mais interno ativo. Para repassar, lance de novo dentro do `pegar`.
- Um `lancar` sem nenhum `tentar` ativo encerra o programa com código de saída 1.
- `retorne`, `pare` e `continue` dentro de um `tentar` saem do bloco desfazendo o contexto da exceção, então o `tentar` deixa de estar ativo.
- Uma função que tem `tentar` não usa registradores para as variáveis dela: tudo fica na pilha, para o valor ser o mesmo depois do desvio. O custo é só de velocidade.
- Em `-O1`, a propagação de constantes esquece o que sabe na entrada do `pegar` (veja `otimizacoes.md`).

Por dentro, o `tentar` guarda um contexto de 112 bytes (a pilha e os registradores salvos `x29` e `x19` a `x27`) numa lista ligada pelas globais `_excecao_topo` e `_excecao_atual`; o `lancar` restaura o contexto do topo e pula para o `pegar`.

## Condições

A condição de `se`, `enquanto` e `por` aceita:

| Forma | Significado |
|---|---|
| `a == b`, `a != b` | igual, diferente |
| `a < b`, `a > b`, `a <= b`, `a >= b` | menor, maior, menor ou igual, maior ou igual |
| `expressao` | verdadeira se for diferente de zero |
| `c1 && c2` | as duas verdadeiras |
| `c1 \|\| c2` | pelo menos uma verdadeira |
| `!c` | nega a condição |
| `( c )` | agrupamento |

```
se(p != nulo && p.valor > 0) { }
se(!(a == 1 || b == 2)) { }
enquanto(texto[i]) { i++; }
```

- `&&` tem precedência sobre `||`.
- `&&` e `||` avaliam da esquerda para a direita e param assim que o resultado está decidido. Em `p != nulo && p.valor > 0`, o campo só é lido se `p` não for nulo. Chamadas de função no lado direito só executam quando necessário.
- Dos dois lados de uma comparação vale uma expressão aritmética (veja `tipos.md`). Se um lado for `flu` ou `dobro`, o lado inteiro é convertido.
- `!` aplicado a uma condição inverte o operador (`==` vira `!=`, `<` vira `>=`) e troca `&&` por `||`.

## Operador ternário

```
int maior = a > b ? a : b;
int sinal = x < 0 ? -1 : (x > 0 ? 1 : 0);
```

Forma: `condicao ? valor1 : valor2`. A condição aceita tudo o que a condição de um `se` aceita, inclusive `&&` e `||`. Associa à direita: `a ? b : c ? d : e` lê-se `a ? b : (c ? d : e)`.

Dentro de uma comparação, um ternário precisa de parênteses: `(a ? b : c) == 1`.

## `retorne`

```
#incluir "~impressao.fpb"

int dobrar(int x) {
    retorne x * 2;
}

nulo avisar() {
    escreverl("oi");
    retorne;
}
```

- Em uma função `nulo`, use `retorne;` sem valor. Dar um valor é erro.
- Em uma função com tipo de retorno, `retorne` precisa de um valor. O valor é convertido para o tipo declarado.
- Antes de sair, os destrutores das variáveis de classe ainda vivas rodam, e os temporários são liberados.
- Uma função devolve espaço por ponteiro (`Ponto* f()`) ou por valor (`Ponto f()`, veja `funcoes.md`). No retorno por valor, o valor de `retorne` precisa ser do mesmo espaço.

## `apagar`

`apagar p;` libera um objeto alocado com `novo`. Veja `classes.md`.

## Armadilhas

- `&&`, `||` e comparações também valem como valor, com 1 ou 0: `int ok = a == b;`. Dentro de outra comparação use parênteses: `(a == b) == 1`.
- `!x` fora de uma condição é aceito e vale 1 se `x` for zero, e 0 caso contrário.
- Sem `{ }`, só o comando seguinte pertence ao `se`, ao `senao` ou ao laço.
- A variável do início do `por` não existe depois dele.
- Em `se(x = 5)`, a condição não é uma atribuição: não use `=` onde queria `==`.
- `pare` dentro de um `se` sem `{ }` precisa ser o comando do `se`: em `se(x) a = 1; pare;`, o `pare` roda sempre.
- `continue` dentro de um `se` sem `{ }` tem o mesmo cuidado do `pare`: em `se(x) a = 1; continue;`, o `continue` roda sempre.
- `++x` e `--x` valem como comando e como passo do `por`. O valor é descartado, então `++i` e `i++` são equivalentes nesses lugares.
- Em um `enquanto`, o `continue` não executa nenhum passo. Se o avanço da variável da condição fica depois dele, o laço pode ficar preso. No `por` isso não acontece, porque o passo sempre roda.
- `pare` dentro de um `escolher` não sai do `escolher`: ele sai do laço de fora. Para encerrar só o `escolher`, basta terminar o corpo do `caso`, porque não há queda.
- `pare`, `continue`, `escolher`, `caso`, `tentar`, `pegar` e `lancar` são palavras reservadas: não dá pra usar como nome de variável ou função.
- `lancar` não roda destrutores: um objeto de classe com destrutor, declarado por valor entre o `tentar` e o `lancar`, vaza o que ele guardava.
- `lancar` de uma variável por valor é erro: só vale um ponteiro de objeto (`Nome*`).
- O `pegar` pega tudo, inclusive o que não é do tipo declarado: lance sempre o mesmo tipo de ponteiro para o `pegar` poder usá-lo.
- Esquecer o `pegar` depois de um `tentar` é erro de sintaxe, e um `lancar` fora de qualquer `tentar` ativo derruba o programa com código 1.
