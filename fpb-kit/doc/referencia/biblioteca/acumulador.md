# acumulador.fpb

A classe `Acumulador`: um buffer de texto que cresce sozinho, para montar um texto em partes.

```
#incluir "~acumulador.fpb"
```

Inclui `mem.fpb` e `texs.fpb`.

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
| `nulo add(car* txt, longo n)` | acrescenta os `n` primeiros caracteres de `txt` |
| `nulo add_car(car c)` | acrescenta um caractere |
| `nulo add_tex(car* txt)` | acrescenta um texto terminado em 0 |
| `nulo add_int(int n)` | acrescenta um inteiro em decimal |
| `nulo add_longo(longo n)` | acrescenta um inteiro de 64 bits em decimal |
| `nulo add_dobro(dobro n, int casas)` | acrescenta um decimal com `casas` casas |
| `car* texto()` | devolve o texto terminado em 0 |

## Uso

```
#incluir "~acumulador.fpb"
#incluir "~impressao.fpb"

nulo inicio() {
    Acumulador a;
    a.add_tex("total: ");
    a.add_int(42);
    a.add_car('\n');
    escrever(a.texto());
    a.liberar();
}
```

- `Acumulador a;` já começa válido: sem construtor, os campos ficam em zero, e isso é um acumulador vazio.
- Depois de `liberar`, o acumulador pode ser usado de novo.

## Crescimento

- A primeira reserva é de 64 bytes, e depois a capacidade dobra até caber o pedido (`mrealocar`).
- O 0 final é mantido depois de cada `add`, então `dados` sempre é um texto válido.
- `limpar` não devolve memória: só `liberar` faz isso.

## Armadilhas

- Não há destrutor: esquecer `liberar` vaza memória.
- O endereço devolvido por `texto()` (e `dados`) vale só até a próxima alteração: um `add` pode realocar.
- `add` não confere `n` nem `txt`: um `n` maior que o texto lê memória além dele.
- Não confere falta de memória: se `mrealocar` devolver `0`, a escrita seguinte usa um endereço inválido.
- Copiar um `Acumulador` (`b = a`) é cópia rasa: os dois passam a apontar para os mesmos `dados`. Para passar a uma função, use `Acumulador*`.
- Os campos `tam` e `cap` são `longo`, e não `int` como no `Vetor`.
