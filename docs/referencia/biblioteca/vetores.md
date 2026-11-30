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
| `nulo add(T v)` | acrescenta no fim (é o método `@lista`) |
| `nulo rm(int i)` | remove o elemento `i`, deslocando os seguintes; ignora índice inválido |
| `bool def(int i, T val)` | troca o elemento `i` por `val`; devolve `falso` se `i` for inválido |
| `nulo limpar()` | zera `tam`, mantendo a memória |
| `nulo liberar()` | devolve a memória e volta ao estado inicial |

## Uso

```
#incluir "~vetores.fpb"
#incluir "~impressao.fpb"

nulo inicio() {
    Vetor<int> v = { 10, 20, 30 };
    v.add(40);
    v.rm(0);

    por(int i = 0; i < v.tam; i++) {
        escreverint(v[i]);
        escreverl("");
    }
    v.liberar();
}
```

- `Vetor<int> v;` já começa válido: sem construtor, os campos ficam em zero, e isso é um vetor vazio. `iniciar` só é preciso para reaproveitar um vetor com valores antigos; `liberar` já o chama.
- `{ 10, 20, 30 }` chama `add` para cada item.

## Crescimento e encolhimento

- **Crescer:** quando `tam` chega a `cap`, a capacidade passa a 8 (se era 0) ou ao dobro, usando `mrealocar`.
- **Encolher:** o `rm` reduz a capacidade à metade quando `cap > 8` e `tam < cap / 4`. Abaixo disso a capacidade não muda, então remover e adicionar em sequência não realoca toda hora.
- Os endereços de elementos antigos deixam de valer depois de um `add` ou `rm`.
- Esvaziar o vetor com `rm` não devolve a memória; só `liberar` faz isso.

## Vetor de vetores

`Vetor<Vetor<int>>` funciona, mas a liberação é de dentro para fora:

```
Vetor<Vetor<int>> m;
Vetor<int> linha = { 1, 2, 3 };
m.add(linha);

por(int i = 0; i < m.tam; i++) {
    m.dados[i].liberar();
}
m.liberar();
```

`m.add(linha)` guarda uma cópia rasa: `linha` e `m.dados[0]` apontam para os mesmos `dados`. Libere só uma das duas, e não use `linha` depois, pois o `tam` e o `cap` dela ficam dessincronizados do elemento guardado.

## Armadilhas

- Não há destrutor: esquecer `liberar` vaza memória.
- `v[i]` não confere limites: `i` precisa estar entre 0 e `tam - 1`.
- `limpar` não libera nada; só `liberar` devolve a memória. Em `Vetor<Vetor<T>>`, `limpar` sozinho vaza os vetores internos.
- `rm` e `def` conferem limites e ignoram índice inválido, mas `v[i]` não.
- Copiar um `Vetor<T>` (`b = a`) é cópia rasa: os dois passam a apontar para os mesmos `dados`. Para passar a uma função, use ponteiro: `Vetor<int>* p`.
- `novo Vetor<int>()` é suportado (veja `diretivas.md`). Como `Vetor` não tem destrutor, chame `liberar()` antes de `apagar`, senão os `dados` vazam.
- Para `T` de espaço por valor, o parâmetro de `add` segue as regras de cópia de `classes.md`.
- `Vetor` não pode ter destrutor: o compilador exigiria `copiar` para todo `T` que o use por valor (caso de `Vetor<Vetor<int>>`).