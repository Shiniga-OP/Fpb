# texs.fpb

A classe `Texto`, a classe `Numeros` e as funções sobre `car*` (vetores de caracteres terminados em 0).

```
#incluir "~texs.fpb"
```

`texs.fpb` não inclui nenhuma biblioteca, mas `Texto` usa `malocar` e `mliberar`: inclua também `~mem.fpb` (incluir `~impressao.fpb` não basta, ele não traz `mem.fpb`).

## Funções sobre `car*`

| Função | O que faz |
|---|---|
| `int textam(car* txt)` | quantidade de caracteres, sem contar o 0 final |
| `bool texcomp(car* txt1, car* txt2)` | `verdade` se os dois textos são iguais |
| `int caridcs(car* txt, car c)` | quantas vezes `c` aparece |
| `int caridc(car* txt, car c)` | posição da primeira ocorrência de `c`, ou `-1` se não existe |
| `nulo inttex(int numero, car* buffer)` | escreve o número, em decimal, em `buffer` |
| `nulo longotex(longo numero, car* buffer)` | escreve o número de 64 bits, em decimal, em `buffer` |
| `nulo dobrotex(dobro numero, int casas, car* buffer)` | escreve o decimal com `casas` casas |
| `int ler_car()` | lê um byte da entrada padrão; `-1` se não houver |
| `car* ambobter(car** amb, car* nome)` | procura `nome` nas variáveis de ambiente `amb` |

```
int n = textam("ola");         // 3
int p = caridc("ola", 'l');    // 1
bool ok = texcomp("a", "a");   // verdade
car[24] saida;
inttex(-305, saida);           // "-305"
longotex(8100000000, saida);   // "8100000000"
dobrotex(3.14159, 2, saida);   // "3.14"
int c = ler_car();             // próximo byte digitado, ou -1
```

### Conversões

- `inttex` precisa de pelo menos 21 posições; use `car[24]`. Aceita qualquer `int`, inclusive o menor (`-2147483648`).
- `longotex` faz o mesmo para `longo`, inclusive o menor valor, e precisa de pelo menos 23 posições; use `car[24]`.
- `dobrotex` arredonda para `casas` casas (de 0 a 18). `buffer` precisa caber o sinal, a parte inteira (até 19 dígitos), o ponto, as casas e o 0 final; `car[48]` serve para qualquer caso válido. Não trata valores acima do alcance de `longo`.

### `ler_car`

Faz uma chamada `LER` no descritor `0`, pedindo 1 byte. Devolve o byte (0 a 255) ou `-1` quando não veio nada (fim da entrada ou erro). Lê byte a byte, sem buffer: para muitos dados, prefira `arquivos.md`.

### `ambobter`

Procura em um vetor de variáveis de ambiente (cada uma no formato `nome=valor`, e o vetor termina em `0`) a que tem o nome pedido. Devolve o endereço do valor, logo depois do `=`, dentro do próprio vetor (sem cópia), ou `0` se não existe. O vetor vem do terceiro parâmetro de `inicio` (veja `funcoes.md`).

```
nulo inicio(int argc, car** argv, car** env) {
    car* casa = ambobter(env, "HOME");
    se(casa != nulo) escreverl(casa);
}
```

## A classe `Numeros`

Converte texto em número. Os dois métodos são `estatico`: chame por `Numeros.metodo(...)`.

| Método | O que faz |
|---|---|
| `int valorint(car* txt)` | lê um inteiro do começo do texto |
| `dobro valordobro(car* txt)` | lê um decimal do começo do texto |

```
int n = Numeros.valorint("  -42abc");
dobro d = Numeros.valordobro("3.5e2");
```

Aqui `n` vale -42 e `d` vale 350.0.

- `valorint` pula espaços do começo (espaço e os caracteres de 9 a 13), aceita um `+` ou `-` e lê dígitos até o primeiro caractere que não seja dígito. Sem dígitos, vale 0. Não confere estouro.
- `valordobro` aceita `[espaços][+-]dígitos[.dígitos][e[+-]dígitos]` e para no primeiro caractere que não cabe nessa forma. Sem dígitos, vale 0.
- O resultado de `valordobro` é exato quando a mantissa vai até 2^53 e o expoente decimal fica entre -22 e 22. Fora disso, ele pode errar no último bit. Só os 18 primeiros dígitos significativos entram na conta.

## A classe `Texto`

Um texto dono da própria memória: copia o conteúdo ao ser criado e libera ao sair do escopo.

```
#classe Texto {
    representante car* txt;
    longo tam;
}
```

| Membro | O que faz |
|---|---|
| `Texto(car* lit)` | copia `lit` para uma área nova |
| `nulo copiar(Texto* origem)` | usado pela cópia `b = a`; libera o texto anterior antes de copiar |
| `~Texto()` | libera a área |
| `nulo preencher(car* lit)` | copia `lit` para uma área nova (uso interno; não libera a anterior) |
| `Texto* somar(Texto* outro)` | junta os dois, num texto novo |
| `bool igual(Texto* outro)` | compara o conteúdo |

```
Texto nome = "Ana";
Texto sobrenome = "Silva";
Texto completo = nome + sobrenome;
escreverl(completo);
se(nome.igual(sobrenome)) { escreverl("iguais"); }
```

- Por ser `representante`, `t[i]` lê o caractere `i`, e passar `t` onde se espera `car*` entrega `t.txt` (veja `classes.md`).
- `Texto t = "abc";` funciona pela conversão do construtor de 1 parâmetro.
- O campo `tam` é a quantidade de caracteres, sem o 0 final.
- `nome + sobrenome` usa `somar`: o resultado é um temporário que passa para quem recebe, sem cópia.

Para montar um texto em partes, veja `acumulador.md`.

## Armadilhas

- `caridc` e `caridcs` não enxergam o 0 final: `caridc(txt, 0)` dá `-1`. Para o tamanho, use `textam`.
- `texcomp` só diz se são iguais; não ordena.
- `ambobter` compara o nome inteiro, até o `=`: `"HOM"` não acha `HOME`.
- `Texto c;` (sem valor) deixa `txt` e `tam` em zero: pode ser destruído com segurança, mas não pode ser lido.
- `Texto` copia sempre: textos grandes passados por valor são copiados inteiros. Prefira `Texto*` em parâmetros.
- `somar` e `igual` recebem `Texto*`; comparar um `Texto` com um `car*` exige criar antes um `Texto`.
- `Texto` não confere falta de memória: se `malocar` devolver `0`, a cópia escreve em endereço inválido.
- Chamar `preencher` de novo num `Texto` que já tem conteúdo vaza o anterior: use `copiar`, que libera antes.
- `valorint` e `valordobro` não avisam quando não havia número: o texto `"abc"` vale 0.
