# acumulador.fpb

A classe `Acumulador`: um buffer de texto que cresce sozinho, para montar um texto em partes.

```
#incluir "~acumulador.fpb"
```

Inclui `mem.fpb`, `texs.fpb` e `formato.fpb`.

## Campos e métodos

| Membro | O que é |
|---|---|
| `car* dados` | o texto (é o `representante`: `a[i]` vale `a.dados[i]`) |
| `longo tam` | quantos caracteres existem, sem o 0 final |
| `longo cap` | quantos bytes estão reservados |
| `nulo iniciar()` | zera os campos |
| `nulo liberar()` | devolve a memória e volta ao estado inicial |
| `nulo limpar()` | zera `tam`, mantendo a memória |
| `nulo reservar(longo extra)` | garante espaço para `extra` bytes mais o 0 final |
| `Acumulador* add(car* txt, longo n)` | acrescenta os `n` primeiros caracteres de `txt` (usa `mcopiar`) |
| `Acumulador* add_car(car c)` | acrescenta um caractere |
| `Acumulador* add_tex(car* txt)` | acrescenta um texto terminado em 0 |
| `Acumulador* add_linha(car* txt)` | acrescenta um texto terminado em 0 seguido de `'\n'` |
| `Acumulador* add_int(int n)` | acrescenta um inteiro em decimal |
| `Acumulador* add_longo(longo n)` | acrescenta um inteiro de 64 bits em decimal |
| `Acumulador* add_dobro(dobro n, int casas)` | acrescenta um decimal com `casas` casas |
| `Acumulador* addf(car* fmt, longo... args)` | acrescenta com formato, com os mesmos marcadores de `escreverf` (veja `impressao.md` e `formato.md`) |
| `car* texto()` | devolve o texto terminado em 0 |
| `longo acha(car* txt)` | posição da primeira ocorrência de `txt`, ou `-1`; um `txt` vazio acha na posição 0 |
| `longo acha_car(car c)` | posição da primeira ocorrência do caractere, ou `-1` |
| `bool contem(car* txt)` | `verdade` se `txt` aparece |
| `bool comeca(car* txt)` | `verdade` se o texto começa com `txt` |
| `bool termina(car* txt)` | `verdade` se o texto termina com `txt` |
| `bool igual(car* txt)` | `verdade` se o conteúdo é igual a `txt` |
| `nulo tirarUltimo()` | remove o último caractere (não faz nada se vazio) |
| `Acumulador* sub(longo inicio, longo n)` | um `Acumulador` novo com `n` caracteres a partir de `inicio` (corta no fim do texto) |

`saidaacumulador` é a função que `addf` entrega ao formatador: detalhe de implementação, não chame diretamente.

## Uso

```
#incluir "~acumulador.fpb"
#incluir "~impressao.fpb"

nulo inicio() {
    Acumulador a;
    a.add_tex("total: ");
    a.add_int(42);
    a.add_car('\n');
    a.addf("%t=%i\n", "x", 7);
    escrever(a.texto());
    a.liberar();
}
```

- `Acumulador a;` já começa válido: sem construtor, os campos ficam em zero, e isso é um acumulador vazio.
- Depois de `liberar`, o acumulador pode ser usado de novo.
- Tem destrutor: um `Acumulador` por valor (variável local ou campo de uma classe) libera a memória sozinho no fim do escopo. Chamar `liberar` antes também vale: ele volta ao estado inicial, e o destrutor não tem mais o que liberar.

## Encadeamento

Os métodos `add...` e `addf` devolvem o próprio acumulador, então podem ser encadeados, em comando ou em expressão:

```
Acumulador a;
a.add_tex("ldr ").add_tex("x0").add_car(',').add_int(42).addf(" #%i", 7);
```

## Consultas e pedaços

```
se(a.comeca("ldr ") && a.contem("x0")) { }
longo p = a.acha("42");           // posição, ou -1
Acumulador* nome = a.sub(4, 2);   // "x0", num acumulador novo
escreverl(nome.texto());
apagar nome;                      // sub devolve um objeto novo: libere com apagar
```

## Crescimento

- A primeira reserva é de 64 bytes, e depois a capacidade dobra até caber o pedido (`mrealocar`).
- O 0 final é mantido depois de cada `add`, então `dados` sempre é um texto válido.
- `add` copia os bytes com `mcopiar`; `add_car` e `texto()` só chamam `reservar` quando não há espaço livre.
- `limpar` não devolve memória: só `liberar` faz isso.
- `texto()` em um acumulador vazio reserva os 64 bytes iniciais, para poder devolver um texto válido (vazio).

## Armadilhas

- O destrutor não roda quando um `lancar` desfaz a pilha (veja `comandos.md`): libere o acumulador antes de lançar. Se a mensagem do erro vem de `texto()`, registre o erro primeiro, chame `liberar` e só então lance.
- Um `Acumulador*` criado com `novo` não é liberado sozinho: use `apagar`.
- O endereço devolvido por `texto()` (e `dados`) vale só até a próxima alteração: um `add` pode realocar.
- `add` não confere `n` nem `txt`: um `n` maior que o texto lê memória além dele.
- Não confere falta de memória: se `mrealocar` devolver `0`, a escrita seguinte usa um endereço inválido.
- Como tem destrutor e não tem `copiar`, copiar um `Acumulador` (`b = a`, ou passar por valor a uma função) é erro de compilação: a cópia rasa liberaria os mesmos `dados` duas vezes. Para passar a uma função, use `Acumulador*`.
- Os campos `tam` e `cap` são `longo`, e não `int` como no `Vetor`.
- `sub` devolve um `Acumulador*` alocado com `novo`: quem recebe libera com `apagar` (o destrutor libera os `dados`). Com `inicio` fora do texto o resultado é um acumulador vazio.
- `acha` e `acha_car` devolvem `longo`: compare com `-1`.
- `igual` usa `texto()`, então reserva os 64 bytes iniciais se o acumulador estiver vazio.
