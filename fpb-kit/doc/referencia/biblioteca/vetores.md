# vetores.fpb

`Vetor<T>`: vetor que cresce sozinho. É um modelo (veja a seção Modelos em `diretivas.md`).

```
#incluir "~vetores.fpb"
```

Inclui `mem.fpb`.

## Campos e métodos

| Membro | O que é |
|---|---|
| `T* dados` | os elementos (é o `representante`: `v[i]` vale `v.dados[i]`) |
| `int tam` | quantos elementos existem |
| `int cap` | quantos cabem sem crescer |
| `nulo iniciar()` | zera os campos |
| `nulo reservar(int n)` | garante capacidade para pelo menos `n` elementos sem mudar `tam` |
| `nulo add(T v)` | acrescenta no fim (é o método `@lista`) |
| `nulo addMover(T* v)` | move `*v` para o fim sem chamar `copiar`; o original fica zerado |
| `nulo rm(int i)` | remove o elemento `i`, deslocando os seguintes; ignora índice inválido |
| `nulo rmRapido(int i)` | remove o elemento `i` trocando pelo último em O(1) (não preserva a ordem); ignora índice inválido |
| `nulo rmFaixa(int de, int ate)` | remove de `de` até `ate` (exclusivo); ajusta limites fora do vetor |
| `bool def(int i, T val)` | troca o elemento `i` por `val`; devolve `falso` se `i` for inválido |
| `nulo trocar(int i, int j)` | troca os elementos das posições `i` e `j`; ignora índice inválido |
| `nulo inverter()` | inverte a ordem dos elementos no lugar |
| `nulo limpar()` | zera `tam`, mantendo a memória |
| `bool vazio()` | `verdade` se `tam` é 0 |
| `T* ultimo()` | o endereço do último elemento, ou `nulo` se vazio |
| `nulo pop()` | remove o último elemento (não faz nada se vazio) |
| `nulo redimensionar(int n)` | muda `tam` para `n`; ao crescer, os elementos novos ficam zerados |
| `nulo inserir(int i, T val)` | insere `val` na posição `i` (de 0 a `tam`), deslocando os seguintes; ignora índice inválido |
| `nulo addTodos(T* origem, int n)` | acrescenta `n` elementos de um array (não serve para `T` de espaço por valor) |
| `nulo addVetor(Vetor<T>* o)` | acrescenta todos os elementos de outro vetor (serve para qualquer `T`) |
| `nulo inserirTodos(int i, T* origem, int n)` | insere `n` elementos de um array na posição `i` (não serve para `T` de espaço por valor) |
| `nulo inserirVetor(int i, Vetor<T>* o)` | insere os elementos de outro vetor na posição `i` (serve para qualquer `T`) |
| `nulo copiar(Vetor<T>* o)` | cópia profunda: zera este vetor e acrescenta cada elemento de `o` (chamado em `b = a` e na passagem por valor) |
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

## Outros métodos

```
Vetor<int> v = { 10, 20, 30 };
int* u = v.ultimo();       // u[0] vale 30
v.pop();                   // tira o 30
v.inserir(0, 5);           // { 5, 10, 20 }
v.redimensionar(5);        // { 5, 10, 20, 0, 0 }

Vetor<int> copia;
copia.addTodos(v.dados, v.tam);   // acrescenta os elementos de v
copia.addVetor(&v);               // o mesmo, e serve para T de espaço

Vetor<int> w = { 1, 2, 3, 4, 5 };
w.rmFaixa(1, 3);                  // { 1, 4, 5 }
int[] meio = { 2, 3 };
w.inserirTodos(1, meio, 2);       // { 1, 2, 3, 4, 5 }
```

- `ultimo` devolve `T*` e não `T`, para servir a qualquer `T`, inclusive espaço por valor (espaço não pode ser retornado por valor). Use `u[0]` para o valor.
- `pop` usa `rm`, então também pode reduzir a capacidade.
- `redimensionar` para menos só muda `tam`: a memória fica reservada. Crescendo, o espaço novo é zerado com `mzerar` (mesmo que já tenha tido elementos antes).
- `addTodos(origem, n)` indexa `origem[i]`. Com `T` de espaço por valor, `origem[i]` indexaria o representante de `T` e não o i-ésimo elemento: nesse caso use `addVetor`.
- `inserirTodos` e `inserirVetor` ignoram índice inválido. A origem não pode ser o próprio vetor. Com `T` de espaço por valor, use `inserirVetor`.
- `rmFaixa` e `rmRapido` não reduzem a capacidade, ao contrário de `rm`.
- `addMover` serve para montar um elemento grande e entregá-lo ao vetor sem cópia: nem `copiar` nem destrutor rodam.
- `copiar` é o que o compilador chama em `b = a` e ao passar um `Vetor` por valor: `b` fica com `dados` próprios, e cada elemento é copiado com o `copiar` dele.
- `copiar` começa com `iniciar`, que **não libera** o que o vetor de destino já tinha: se ele já tem elementos, chame `liberar` antes, senão os `dados` antigos vazam.

## Crescimento e encolhimento

- **Crescer:** quando `tam` chega a `cap`, a capacidade passa a 8 (se era 0) ou ao dobro, usando `mrealocar`. `redimensionar` e `inserirTodos`/`inserirVetor`, quando precisam crescer, ajustam `cap` para o tamanho exato.
- **Encolher:** o `rm` reduz a capacidade à metade quando `cap > 8` e `tam < cap / 4`. Abaixo disso a capacidade não muda, então remover e adicionar em sequência não realoca toda hora.
- Os endereços de elementos antigos deixam de valer depois de qualquer operação que acrescente, insira, remova ou redimensione.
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
- `rm`, `pop`, `rmFaixa` e `redimensionar` não liberam o que os elementos guardam: em `Vetor<Vetor<T>>`, libere antes os que vão sair.
- `rm` e `def` conferem limites e ignoram índice inválido, mas `v[i]` não.
- Copiar um `Vetor<T>` (`b = a`) é cópia profunda (chama `copiar`), e a passagem por valor também copia tudo. Para passar a uma função sem copiar, use ponteiro: `Vetor<int>* p`.
- `novo Vetor<int>()` é suportado (veja `diretivas.md`). Como `Vetor` não tem destrutor, chame `liberar()` antes de `apagar`, senão os `dados` vazam.
- Para `T` de espaço por valor, o parâmetro de `add` segue as regras de cópia de `classes.md`.
- `Vetor` não pode ter destrutor: o compilador exigiria `copiar` para todo `T` que o use por valor (caso de `Vetor<Vetor<int>>`).
- `Vetor<T>` usa `T*` por baixo, e só existe um ponteiro duplo na linguagem (`car**`): `Vetor<car*>` funciona, mas `Vetor<Nome*>` não. Para guardar ponteiros de espaço, use `Vetor<longo>` e converta na leitura.
- O endereço devolvido por `ultimo` vale só até a próxima operação que acrescente, insira, remova ou redimensione.
