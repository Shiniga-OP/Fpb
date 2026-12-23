# formato.fpb

O formatador de texto que `escreverf` (`impressao.fpb`) e `Acumulador.addf` (`acumulador.fpb`) usam por baixo. Os marcadores (`%i`, `%l`, `%f`, `%.Nf`, `%h`, `%H`, `%t`, `%c`, `%%`) estão em `impressao.md`.

```
#incluir "~formato.fpb"
```

Inclui `texs.fpb`.

## Funções

| Função | O que faz |
|---|---|
| `nulo formatar(car* fmt, longo* args, nulo* destino, nulo* saida)` | percorre `fmt` e chama `saida(destino, txt, n)` para cada pedaço pronto |
| `nulo formatar_hex(longo num, int digitos, car* txt)` | grava `digitos` dígitos hexadecimais minúsculos em `txt`, sem o 0 final |
| `nulo enviartex(nulo* saida, nulo* destino, car* txt)` | chama `saida` com um texto terminado em 0 |

`args` é o vetor dos argumentos extras, com 8 bytes cada, como em um parâmetro `longo...`. `saida` é o endereço de uma função (`@funcao`) com a forma `nulo f(nulo* destino, car* txt, longo n)`: ela recebe o `destino` que foi passado a `formatar`, o pedaço e o tamanho dele.

```
nulo contar(nulo* destino, car* txt, longo n) {
    longo* total = (longo*)destino;
    total[0] += n;
}

nulo inicio() {
    longo total = 0;
    longo[1] args;
    args[0] = 42;
    formatar("valor %l\n", args, @total, @contar);
}
```

Aqui `total` termina com 9 (`valor ` mais `42` mais a quebra de linha).

## Armadilhas

- A `saida` é chamada por endereço, sem conferência de assinatura: errar a forma não dá erro de compilação.
- `formatar` não confere a quantidade de argumentos: faltar um lê lixo, e sobrar é ignorado.
- Um `%f` espera os 8 bytes de um `dobro` em `args`. `flu` só chega certo se passou por um parâmetro variádico, que o converte antes.
- `formatar_hex` não grava o 0 final: o buffer precisa ter exatamente `digitos` posições, ou mais, e o fim é por conta de quem chama.
- A `saida` pode ser chamada várias vezes por texto (um pedaço antes de cada marcador, o valor, o resto): não assuma uma chamada só. Trechos literais vazios (tamanho 0) são pulados.
