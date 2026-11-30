# threads.fpb

Linhas de execução (threads) que dividem a mesma memória, e 8 posições de armazenamento local para cada uma.

```
#incluir "~threads.fpb"
```

## Funções

| Função | O que faz |
|---|---|
| `Thread* thcriar(nulo* funcao, longo arg)` | cria a thread, que roda `funcao(arg)`; devolve `0` se falhar |
| `nulo thesperar(Thread* th)` | espera a thread terminar, sem liberar nada |
| `nulo thliberar(Thread* th)` | libera a memória da thread; só depois de `thesperar` |
| `nulo thjuntar(Thread* th)` | `thesperar` e depois `thliberar` |
| `int thid(Thread* th)` | o identificador da thread no sistema (vira `0` quando ela termina) |
| `Thread* thatual()` | o bloco da thread que está rodando; `0` na thread principal |
| `longo thtlsler(int indice)` | lê o slot `indice` (0 a 7) da thread atual |
| `nulo thtlsgravar(int indice, longo valor)` | grava o slot `indice` da thread atual |

`thpelapilha` e `thentrada` são internas: não chame.

## Exemplo

```
#incluir "~threads.fpb"
#incluir "~impressao.fpb"

nulo trabalho(longo numero) {
    escreverf("thread %i\n", numero);
}

nulo inicio() {
    Thread* a = thcriar(@trabalho, 1);
    Thread* b = thcriar(@trabalho, 2);
    se(a == nulo || b == nulo) {
        escreverl("falhou");
        retorne;
    }
    thjuntar(a);
    thjuntar(b);
}
```

A função da thread recebe um `longo` e não devolve nada. Para passar um endereço ou um objeto, converta para `longo` na criação e de volta dentro da função: `thcriar(@f, (longo)dados)`. A ordem das mensagens entre threads não é definida.

## Armazenamento local

Cada thread criada por `thcriar` tem 8 slots de `longo`, todos começando em zero, que só ela vê.

```
nulo trabalho(longo numero) {
    thtlsgravar(0, numero * 10);
    longo v = thtlsler(0);   // numero * 10
}
```

Fora de uma thread criada por `thcriar` (na thread principal, por exemplo), `thtlsler` devolve `0` e `thtlsgravar` não faz nada.

## O espaço `Thread`

```
#espaco Thread {
    longo funcao;  longo arg;  longo bruto;
    longo tls0; ... longo tls7;
    int tid;
}
```

É o bloco de controle da thread, guardado no topo da pilha dela. Os campos `funcao`, `arg` e `bruto` são do uso interno; leia só `tid` (por `thid`).

## Como funciona

- `thcriar` reserva `THPILHA * 2` bytes (4 MiB), alinha dentro da região uma pilha de `THPILHA` (2 MiB) e põe o bloco `Thread` no topo, ocupando `THBLOCO` (128) bytes. A pilha da thread tem cerca de 2 MiB.
- A criação usa `CLONE` com as marcas de `THMARCAS`, que fazem a thread dividir memória, arquivos abertos e tratadores de sinais com quem criou.
- O sistema grava o `tid` no bloco ao criar e o zera ao terminar. `thesperar` dorme em `FUTEX` até o `tid` virar `0`.
- O bloco é ligado à thread pelo registrador TLS (`#ler_reg` e `#escrever_reg`, veja `diretivas.md`).
- Quando a função retorna, a thread se encerra sozinha com `SAIR`, que termina só ela.

## Armadilhas

- Não há exclusão mútua nem operações atômicas: duas threads mexendo na mesma variável sem coordenação dão resultado imprevisível.
- A função não é conferida: `thcriar(@f, 0)` aceita qualquer endereço, e uma função com outra assinatura não dá erro de compilação.
- `thliberar` com a thread ainda rodando apaga a pilha dela. Sempre `thesperar` antes (ou use `thjuntar`).
- Espere as threads terminarem antes de `inicio` acabar: `sair` encerra só quem o chama, e o resultado de sair da thread principal com outras vivas não é garantido.
- A pilha é de 2 MiB e não cresce: recursão profunda ou arrays grandes locais estouram.
- `thcriar` devolve `0` ao falhar, e o `Thread*` válido nunca deve ser usado depois de `thliberar`.
