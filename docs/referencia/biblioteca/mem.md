# mem.fpb

Alocação de memória RAM. É a biblioteca que `novo`, `apagar`, `Vetor` e `Texto` usam por baixo.

```
#incluir "~mem.fpb"
```

## Funções

| Função | O que faz |
|---|---|
| `nulo* malocar(longo bytes)` | reserva `bytes` bytes e devolve o endereço |
| `bool mliberar(nulo* ptr)` | devolve a memória ao sistema; `verdade` se deu certo |
| `nulo* mrealocar(nulo* ptr, longo bytes)` | muda o tamanho, copiando o conteúdo |

```
int* v = malocar(10 * bytes(int));
v[0] = 7;
v = mrealocar(v, 20 * bytes(int));
mliberar(v);
```

## Como funciona

Cada `malocar` pede ao sistema uma região nova (`ALOCAR`) com 16 bytes a mais. Os primeiros 8 desses 16 guardam o tamanho pedido, e o endereço devolvido é o que vem depois deles. Por isso `mliberar` e `mrealocar` só aceitam endereços que vieram de `malocar`.

```
| tamanho (8 bytes) | reservado (8 bytes) | dados ... |
^ início da região                        ^ endereço devolvido
```

- A memória nova vem zerada do sistema.
- Cada reserva é uma região própria: não há reaproveitamento. Muitas reservas pequenas são lentas e gastam memória; prefira reservar de uma vez (é o que `Vetor` faz, dobrando a capacidade).

## `mrealocar`

- Com `ptr` igual a `0`, equivale a `malocar(bytes)`.
- Reserva uma região nova, copia `min(tamanho antigo, bytes)` bytes, libera a antiga e devolve a nova. O endereço antigo deixa de valer.
- A cópia é feita byte a byte.

## Armadilhas

- `malocar` não confere falha: sem memória, o endereço devolvido é inválido.
- Liberar duas vezes, ou liberar um endereço que não veio de `malocar`, dá comportamento indefinido.
- `apagar p;` chama `mliberar` (veja `classes.md`): não use os dois no mesmo objeto.
- Não há memória "de lixo coletado": quem reserva libera.
