# ponteiros.fpb

`Ptr<T>`: ponteiro dono com cópia profunda. É um modelo (veja a seção Modelos em `diretivas.md`). Serve para quebrar a recursão de tamanho, como uma `Expressao` dentro de outra `Expressao`.

```
#incluir "~ponteiros.fpb"
```

Inclui `mem.fpb`.

## Campos e métodos

| Membro | O que é |
|---|---|
| `T* p` | o objeto apontado (é o `representante`: `p[0]` é o objeto) |
| `nulo criar(T v)` | aloca um `T` novo (`novo T()`) e grava `v` nele |
| `nulo def(T* v)` | libera o objeto atual, se houver, e passa a apontar para `v` |
| `bool vazio()` | `verdade` se não aponta para nada |
| `nulo copiar(Ptr<T>* o)` | cópia profunda: aloca um `T` novo e copia o objeto de `o` (chamado em `b = a`) |
| `nulo liberar()` | apaga o objeto (`apagar`) e volta a `nulo` |

## Uso

```
#incluir "~ponteiros.fpb"

#classe Expressao {
    int valor;
    Ptr<Expressao> esq;
}

nulo inicio() {
    Expressao folha;
    folha.valor = 1;

    Ptr<Expressao> p;
    p.criar(folha);
    se(!p.vazio()) p[0].valor = 2;

    Ptr<Expressao> q = p;
    p.liberar();
    q.liberar();
}
```

- `Ptr<T> p;` já começa vazio: sem construtor, `p` fica em zero.
- Copiar um `Ptr` copia o objeto apontado, então `p` e `q` acima são donos de objetos diferentes.

## Armadilhas

- Não há destrutor: esquecer `liberar` vaza o objeto.
- `criar` e `copiar` não liberam o objeto que o `Ptr` já tinha: chame `liberar` antes, ou use `def`, que libera.
- `def` passa a ser dono de `v`: ele precisa ter vindo de `novo`, e não deve ser apagado por outro lado.
- `p[0]` num `Ptr` vazio não é conferido: use `vazio` antes.
- Como no `Vetor`, `T` aceita no máximo um `*`, e `Ptr<T>` usa `T*` por dentro.
- `liberar` usa `apagar`, que chama `mliberar`: não use os dois no mesmo objeto.
