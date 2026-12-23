# algoritmo.fpb

A classe `Algo`, com algoritmos genéricos sobre valores e sequências de espaços.

```
#incluir "~algoritmo.fpb"
```

`algoritmo.fpb` não inclui nenhuma biblioteca.

## A classe `Algo`

Os métodos são `estatico`: chame por `Algo.metodo<...>(...)`, sempre escrevendo os tipos.

| Método | O que faz |
|---|---|
| `E procurar<E, V>(E p, E u, V* v)` | percorre de `p` até `u` (sem incluir `u`) e devolve o primeiro `p` que é igual a `v`, ou `u` se nenhum for |
| `T min<T>(T a, T b)` | devolve o menor entre `a` e `b` |
| `T max<T>(T a, T b)` | devolve o maior entre `a` e `b` |
| `T limitar<T>(T valor, T minimo, T maximo)` | devolve `valor` preso ao intervalo `[minimo, maximo]` |
| `nulo trocar<T>(T* a, T* b)` | troca os conteúdos apontados por `a` e `b` |

`E` é o tipo do percurso e `V` é o tipo do elemento. O percurso avança com `++p` e para quando `p == u`, então `E` precisa ser um `Nome*` de espaço ou classe, em que `++p` anda um corpo inteiro (veja `operadores.md`).

```
#espaco Ponto {
    int x, y;
}

nulo inicio() {
    Ponto* pontos = novo Ponto;
    Ponto* alvo = pontos + 2;
    Ponto* achado = Algo.procurar<Ponto*, Ponto>(pontos, pontos + 4, alvo);
    se(achado != pontos + 4) {
        escreverl("achou");
    }
}
```

Aqui `E` é `Ponto*` e `V` é `Ponto`. O resultado é `alvo`, porque é o corpo da posição 2.

## Armadilhas

- A comparação em `procurar` é `p == v`, entre **endereços**: ela procura o corpo que mora naquele endereço, e não um elemento com o mesmo conteúdo. Para comparar o conteúdo, escreva o laço com `p[i]` e compare os campos (textos, com `texcomp`).
- O resultado de `procurar` é o próprio `p` (um ponteiro), e não um índice. Quando não acha, devolve `u`: compare com `u`, e não com `-1`.
- `E` precisa ser `Nome*`. Com `int*`, `car*` e os outros ponteiros de valor, `++p` soma 1 **byte**, e o percurso não anda por elementos.
- Se a classe de `E` tem o método `somar`, `p + n` chama o método em vez de avançar o ponteiro, e `u` costuma não ser calculável assim: monte `u` de outro jeito, ou use `p[i]`.
- `p` e `u` precisam apontar para o mesmo bloco, com `u` depois de `p`: se `u` ficar antes, o laço só termina fora do bloco.
- Os tipos são sempre escritos na chamada: `Algo.procurar(a, b, c)` não existe. Se a instância não é usada, o erro do corpo nem aparece (veja `funcoes.md`).
