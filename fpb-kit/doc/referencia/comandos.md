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

Operadores compostos: `+=`, `-=`, `*=`, `/=`, `%=`, `&=`, `|=`, `^=`, `<<=`, `>>=`. Além deles, `++` e `--`. `a += e` equivale a `a = a + e`, e `a++` equivale a `a = a + 1`.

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

Uma função só pode ser chamada se foi declarada ou veio de uma biblioteca incluída com `#incluir`. Senão é erro: "Função 'nome' não foi declarada (faltou #incluir a biblioteca correta?)". Chamadas de método estão em `classes.md`.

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
- O passo precisa ser uma atribuição (`i = i + 1`, `i += 1`, `i++`, `p.n++`) e pode ficar vazio. Uma chamada de função não serve como passo.
- A condição é obrigatória.
- A variável declarada no início só existe dentro do `por`.

O `por` é uma forma curta de `inicio; enquanto(condicao) { corpo; passo; }`.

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

Sai do laço mais interno (`enquanto` ou `por`) e continua no comando seguinte a ele. Funciona de dentro de `se`/`senao` aninhados no laço, e em laços aninhados só sai do que o contém.

- Em um `por`, o `pare` pula o passo: `i` fica com o valor que tinha.
- Antes de sair, os destrutores das variáveis de classe declaradas dentro do corpo do laço rodam, igual ao `retorne` faz com o escopo da função. A variável declarada no início do `por` continua viva até o fim do `por`, que é onde ela é liberada.
- Fora de um laço é erro: "'pare' só vale dentro de um laço". Um `se` sozinho não conta como laço.
- O `;` final é opcional, como nos outros comandos.

Não existe comando para pular para a próxima volta. Para sair de dentro de uma função, use `retorne`.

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
- Uma função só pode devolver espaço por ponteiro (`Ponto* f()`).

## `apagar`

`apagar p;` libera um objeto alocado com `novo`. Veja `classes.md`.

## Armadilhas

- `&&`, `||` e comparações também valem como valor, com 1 ou 0: `int ok = a == b;`. Dentro de outra comparação use parênteses: `(a == b) == 1`.
- `!x` fora de uma condição é aceito e vale 1 se `x` for zero, e 0 caso contrário.
- Sem `{ }`, só o comando seguinte pertence ao `se`, ao `senao` ou ao laço.
- A variável do início do `por` não existe depois dele.
- Em `se(x = 5)`, a condição não é uma atribuição: não use `=` onde queria `==`.
- `pare` dentro de um `se` sem `{ }` precisa ser o comando do `se`: em `se(x) a = 1; pare;`, o `pare` roda sempre.
- `pare` é palavra reservada: não dá pra usar como nome de variável ou função.
