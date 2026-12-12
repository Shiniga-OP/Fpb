# algoritmo.fpb

A classe `Algo`, com algoritmos genéricos sobre vetores.

```
#incluir "~algoritmo.fpb"
```

`algoritmo.fpb` não inclui nenhuma biblioteca.

## A classe `Algo`

Os métodos são `estatico`: chame por `Algo.metodo<T>(...)`, sempre escrevendo o tipo.

| Método | O que faz |
|---|---|
| `int procurar<T>(T* v, int tam, T valor)` | índice do primeiro elemento de `v` igual a `valor`, ou `-1` se não existe |

```
int[4] v = { 10, 20, 30, 20 };
int a = Algo.procurar<int>(v, 4, 20);   // 1
int b = Algo.procurar<int>(v, 4, 50);   // -1
```

Com um `Vetor<T>`, passe o campo `dados` e o campo `tam`:

```
int i = Algo.procurar<Texto>(nomes.dados, nomes.tam, nome);
```

## Armadilhas

- O resultado é um **índice**, não um ponteiro: compare com `-1`.
- `tam` é a quantidade de elementos. Ele não é conferido contra o tamanho real do vetor.
- A comparação é o `==` do tipo `T`. Com `car*`, ele compara endereços, não o conteúdo: para textos, use `texcomp`.
