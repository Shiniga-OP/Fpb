# mem.fpb

Alocação de memória. É a biblioteca que `novo`, `apagar`, `Vetor` e `Texto` usam por baixo.

```
#incluir "~mem.fpb"
```

Inclui `sischamada.fpb`. Só inclui `impressao.fpb` quando `__MEMDEBUG` está ligado (veja abaixo).

## Funções

| Função | O que faz |
|---|---|
| `nulo* malocar(longo bytes)` | reserva `bytes` bytes, zerados, e devolve o endereço, ou `0` se o sistema recusar |
| `bool mliberar(nulo* ptr)` | devolve o bloco; `verdade` se deu certo |
| `nulo* mrealocar(nulo* ptr, longo bytes)` | muda o tamanho, copiando o conteúdo |

```
int* v = malocar(10 * bytes(int));
v[0] = 7;
v = mrealocar(v, 20 * bytes(int));
mliberar(v);
```

`marena`, `mgrande` e `mpequeno` são detalhes de implementação: não chame diretamente.

### Utilitários de bytes

Quatro funções que trabalham com qualquer região de memória (não precisam ter vindo de `malocar`):

| Função | O que faz |
|---|---|
| `nulo mzerar(nulo* destino, longo n)` | zera `n` bytes |
| `nulo mcopiar(nulo* destino, nulo* origem, longo n)` | copia `n` bytes; as regiões não podem se sobrepor |
| `nulo mmover(nulo* destino, nulo* origem, longo n)` | copia `n` bytes, mesmo com as regiões sobrepostas |
| `int mcomparar(nulo* a, nulo* b, longo n)` | compara `n` bytes como números sem sinal: `-1`, `0` ou `1` |

```
car[8] a;
car[8] b;
mzerar(a, 8);
mcopiar(b, a, 8);
se(mcomparar(a, b, 8) == 0) { }
```

`mcopiar` e `mzerar` andam de 8 em 8 bytes e terminam byte a byte, como o `mrealocar`.

## Como funciona

Cada bloco tem um cabeçalho de 16 bytes antes do endereço devolvido:

```
| tamanho pedido (8 bytes) | classe (8 bytes) | dados ... |
^ início do bloco                               ^ endereço devolvido
```

- Até 64 KB (cabeçalho incluído), o bloco sai de uma arena de 1 MB pedida ao sistema (`ALOCAR`). O tamanho é arredondado para a potência de 2 seguinte (mínimo 32 bytes), e a classe é o índice dessa potência (0 a 11).
- `mliberar` de um bloco pequeno o põe numa lista livre da sua classe, e o próximo `malocar` da mesma classe o reaproveita. A memória não volta ao sistema.
- Acima de 64 KB, cada reserva é uma região própria do sistema (classe `-1`), devolvida ao sistema no `mliberar`.
- A memória devolvida por `malocar` vem sempre zerada, inclusive a reaproveitada.
- Quando a arena atual não tem espaço, uma nova é pedida. A sobra da anterior é descartada (no máximo 64 KB por arena).
- Um bloco liberado guarda o próximo da lista livre nos 8 primeiros bytes da área do usuário (`bruto[2]`).

Por isso `mliberar` e `mrealocar` só aceitam endereços que vieram de `malocar`.

Reservas pequenas são baratas: na maioria dos casos é só somar um ponteiro.

## Modo arena: `__ARENA`

Com a macro `__ARENA` definida (antes do `#incluir`), os blocos pequenos passam a sair de um alocador que só avança um ponteiro:

```
#macro __ARENA
    1
#macrofim
#incluir "~mem.fpb"
```

- `malocar` de bloco pequeno (até 64 KB com o cabeçalho) só soma ao ponteiro da arena. O tamanho é arredondado para múltiplo de 16 (não para potência de 2), e a classe gravada no cabeçalho é sempre 0.
- `mliberar` de bloco pequeno não faz nada e devolve `verdade`. A memória só volta ao sistema para blocos acima de 64 KB.
- `mrealocar` estende o bloco no lugar quando ele é o último da arena e há espaço. Senão, copia como no modo normal.
- Serve para programas que alocam muito e liberam tudo no fim, como um compilador. `novo`, `Texto`, `Vetor` e `Acumulador` ganham isso sem mudar o código.
- A memória ainda vem zerada: a arena é pedida zerada ao sistema e nunca é reaproveitada.

## `mrealocar`

- Com `ptr` igual a `0`, equivale a `malocar(bytes)`.
- Com `bytes` igual a `0`, libera `ptr` e devolve `0`.
- Nos outros casos, reserva um bloco novo, copia `min(tamanho antigo, bytes)` bytes, libera o antigo e devolve o novo. O endereço antigo deixa de valer.
- O tamanho antigo é o tamanho **pedido**, não o arredondado: `mrealocar` nunca reaproveita a folga do bloco.
- Se a nova reserva falhar, devolve `0` e `ptr` continua válido. Não escreva `v = mrealocar(v, n)` se precisar de `v` após uma falha.
- A cópia é feita de 8 em 8 bytes, e o que sobra, byte a byte.
- No modo arena, o bloco pode crescer no lugar, e então o endereço devolvido é o mesmo (veja acima).

## Depuração: `__MEMDEBUG`

Com a macro `__MEMDEBUG` ligada, `mem.fpb` inclui `impressao.fpb` e escreve uma linha a cada reserva e a cada liberação:

```
bytes alocados: 56
bytes liberados: 56
```

O número é `bytes + 16` (o tamanho pedido mais o cabeçalho), não o tamanho arredondado da classe. `mrealocar` mostra as linhas da reserva nova e da liberação da antiga.

## Armadilhas

- `malocar` devolve `0` quando o sistema recusa a memória, mas nenhuma outra biblioteca confere isso: `Vetor`, `Texto`, `novo` e `mrealocar` seguem adiante com o `0`.
- `mliberar(0)` não é aceito: ele lê o cabeçalho 16 bytes antes do endereço e falha. Confira antes de liberar.
- Liberar duas vezes põe o mesmo bloco duas vezes na lista livre, e dois `malocar` seguintes devolvem o mesmo endereço. Liberar um endereço que não veio de `malocar` dá comportamento indefinido.
- Não é seguro entre threads: duas threads chamando `malocar` ou `mliberar` ao mesmo tempo corrompem a arena e as listas livres. Hoje a biblioteca não tem trava.
- O consumo de memória nunca diminui para blocos pequenos: o que foi liberado só serve para novas reservas (de tamanho na mesma classe). Só blocos acima de 64 KB voltam ao sistema.
- Blocos pequenos de classes diferentes não se reaproveitam entre si: liberar muitos blocos de 40 bytes não ajuda uma reserva de 200.
- `apagar p;` chama `mliberar` (veja `classes.md`): não use os dois no mesmo objeto.
- Não há memória "de lixo coletado": quem reserva libera.
- No modo arena (`__ARENA`), liberar um bloco pequeno não devolve nada, e liberar duas vezes é inofensivo, mas o consumo só cresce. As listas livres e a regra de classes das armadilhas acima valem só fora do modo arena.
- `mcopiar` com regiões que se sobrepõem dá resultado errado: use `mmover`. Nenhuma das quatro confere `n` nem os endereços.
