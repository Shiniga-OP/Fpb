# vetores.fpb

`Vetor<T>`: vetor que cresce sozinho. É um modelo (veja a seção Modelos em `diretivas.md`).

```
#incluir "~vetores.fpb"
```

## Campos e métodos

| Membro | O que é |
|---|---|
| `T* dados` | os elementos (é o `representante`: `v[i]` vale `v.dados[i]`) |
| `int tam` | quantos elementos existem |
| `int cap` | quantos cabem sem crescer |
| `nulo iniciar()` | zera os campos |
| `nulo empurrar(T v)` | acrescenta no fim (é o método `@lista`) |
| `nulo limpar()` | zera `tam`, mantendo a memória |
| `nulo liberar()` | devolve a memória e volta ao estado inicial |

## Uso

```
#incluir "~vetores.fpb"
#incluir "~impressao.fpb"

nulo inicio() {
    Vetor<int> v = { 10, 20, 30 };
    v.empurrar(40);

    por(int i = 0; i < v.tam; i++) {
        escreverint(v[i]);
        escreverl("");
    }
    v.liberar();
}
```

- `Vetor<int> v;` já começa válido: sem construtor, os campos ficam em zero, e isso é um vetor vazio. `iniciar` só é preciso para reaproveitar um vetor com valores antigos; `liberar` já o chama.
- `{ 10, 20, 30 }` chama `empurrar` para cada item.

## Crescimento

Quando `tam` chega a `cap`, a capacidade passa a 8 (se era 0) ou ao dobro, usando `mrealocar`. Os endereços de elementos antigos deixam de valer depois de um `empurrar`.

## Armadilhas

- Não há destrutor: esquecer `liberar` vaza memória.
- `v[i]` não confere limites: `i` precisa estar entre 0 e `tam - 1`.
- `limpar` não libera nada; só `liberar` devolve a memória.
- Copiar um `Vetor<T>` (`b = a`) é cópia rasa: os dois passam a apontar para os mesmos `dados`. Para passar a uma função, use ponteiro: `Vetor<int>* p`.
- `novo Vetor<int>()` ainda não é suportado (veja `diretivas.md`).
- Para `T` de espaço por valor, o parâmetro de `empurrar` segue as regras de cópia de `classes.md`.
