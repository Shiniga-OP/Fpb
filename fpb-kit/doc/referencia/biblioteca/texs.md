# texs.fpb

A classe `Texto`, a classe `Numeros`, a classe `Car` e as funções sobre `car*` (vetores de caracteres terminados em 0).

```
#incluir "~texs.fpb"
```

`texs.fpb` inclui `mat.fpb`, mas `Texto` usa `malocar` e `mliberar`: inclua também `~mem.fpb` (incluir `~impressao.fpb` não basta, ele não traz `mem.fpb`).

## Funções sobre `car*`

| Função | O que faz |
|---|---|
| `int textam(car* txt)` | quantidade de caracteres, sem contar o 0 final |
| `bool texcomp(car* txt1, car* txt2)` | `verdade` se os dois textos são iguais |
| `int caridcs(car* txt, car c)` | quantas vezes `c` aparece |
| `int caridc(car* txt, car c)` | posição da primeira ocorrência de `c`, ou `-1` se não existe |
| `int texacha(car* txt, car* trecho)` | posição da primeira ocorrência de `trecho` em `txt`, ou `-1`; um `trecho` vazio acha na posição 0 |
| `bool texcontem(car* txt, car* trecho)` | `verdade` se `trecho` aparece em `txt` |
| `bool texcomeca(car* txt, car* prefixo)` | `verdade` se `txt` começa com `prefixo` |
| `bool textermina(car* txt, car* sufixo)` | `verdade` se `txt` termina com `sufixo` |
| `car* texduplicar(car* txt)` | devolve uma cópia nova de `txt`, alocada com `malocar`: libere com `mliberar` |
| `nulo inttex(int numero, car* buffer)` | escreve o número, em decimal, em `buffer` |
| `nulo longotex(longo numero, car* buffer)` | escreve o número de 64 bits, em decimal, em `buffer` |
| `nulo dobrotex(dobro numero, int casas, car* buffer)` | escreve o decimal com `casas` casas |
| `int ler_car()` | lê um byte da entrada padrão; `-1` se não houver |
| `car* ambobter(car** amb, car* nome)` | procura `nome` nas variáveis de ambiente `amb` |
| `car* texjuntar(car* a, car* b)` | junta os dois num texto novo (com `mcopiar`), alocado com `malocar`: libere com `mliberar` |

```
int n = textam("ola");         // 3
int p = caridc("ola", 'l');    // 1
bool ok = texcomp("a", "a");   // verdade
int q = texacha("bananas", "nas"); // 4
se(texcontem("bananas", "ana")) { }  // verdade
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
nulo inicio(int argc, car** argv, car** amb) {
    car* casa = ambobter(amb, "HOME");
    se(casa != nulo) escreverl(casa);
}
```

## A classe `Numeros`

Converte texto em número. Os métodos são `estatico`: chame por `Numeros.metodo(...)`.

| Método | O que faz |
|---|---|
| `int valorInt(car* txt)` | lê um inteiro do começo do texto |
| `dobro valorDobro(car* txt)` | lê um decimal do começo do texto |
| `longo valorLongo(car* txt, int base)` | lê um inteiro de 64 bits na base dada (2 a 36), ou decide pelo prefixo se a base for `0` |

```
int n = Numeros.valorInt("  -42abc");
dobro d = Numeros.valorDobro("3.5e2");
```

Aqui `n` vale -42 e `d` vale 350.0.

- `valorInt` pula espaços do começo (espaço e os caracteres de 9 a 13), aceita um `+` ou `-` e lê dígitos até o primeiro caractere que não seja dígito. Sem dígitos, vale 0. Não confere estouro.
- `valorDobro` aceita `[espaços][+-]dígitos[.dígitos][e[+-]dígitos]` e para no primeiro caractere que não cabe nessa forma. Sem dígitos, vale 0.
- O resultado de `valorDobro` é exato quando a mantissa vai até 2^53 e o expoente decimal fica entre -22 e 22. Fora disso, ele pode errar no último bit. Só os 18 primeiros dígitos significativos entram na conta.

- `valorLongo` pula espaços, aceita `+` ou `-` e lê dígitos (`0`-`9`, `a`-`z`, `A`-`Z`) até o primeiro que não pertence à base. Com base `0`: `0x` ou `0X` é hexadecimal, um `0` na frente é octal, senão é decimal. Com base `16`, o prefixo `0x` também é aceito. Sem dígitos, vale 0. Não confere estouro.

```
longo a = Numeros.valorLongo("  -123abc", 10);  // -123
longo b = Numeros.valorLongo("0x1F", 0);         // 31
longo c = Numeros.valorLongo("017", 0);          // 15 (octal)
longo d = Numeros.valorLongo("1011", 2);         // 11
```

## A classe `Texto`

Um texto dono da própria memória: copia o conteúdo ao ser criado e libera ao sair do escopo.

```
#classe Texto {
    representante car* dados;
    longo tam;
}
```

| Membro | O que faz |
|---|---|
| `Texto(car* lit)` | copia `lit` para uma área nova |
| `nulo copiar(Texto* origem)` | usado pela cópia `b = a`; libera o texto anterior antes de copiar (ignora `a = a`) |
| `~Texto()` | libera a área |
| `nulo preencher(car* lit)` | copia `lit` para uma área nova; com `lit` nulo, deixa o texto vazio (uso interno; não libera a anterior) |
| `Texto* somar(Texto* outro)` | junta os dois (com `mcopiar`), num texto novo |
| `bool igual(Texto* outro)` | compara o conteúdo |
| `estatico Texto converter<T>(T n)` | converte um número em `Texto` |

```
Texto nome = "Ana";
Texto sobrenome = "Silva";
Texto completo = nome + sobrenome;
escreverl(completo);
se(nome.igual(sobrenome)) { escreverl("iguais"); }
```

- Por ser `representante`, `t[i]` lê o caractere `i`, e passar `t` onde se espera `car*` entrega `t.dados` (veja `classes.md`).
- `Texto t = "abc";` funciona pela conversão do construtor de 1 parâmetro.
- O campo `tam` é a quantidade de caracteres, sem o 0 final.
- Como tem `dados` e `tam`, um `Texto` pode ser percorrido com `por(car c : t) { ... }` (veja `comandos.md`).
- `nome + sobrenome` usa `somar`: o resultado é um temporário que passa para quem recebe, sem cópia.

### `converter`

```
Texto a = Texto.converter<longo>(-42);    // "-42"
Texto b = Texto.converter<dobro>(3.14);   // "3.140000"
```

- O tipo é sempre escrito na chamada.
- `flu` e `dobro` saem sempre com 6 casas decimais, arredondadas.
- Não trata o menor valor de um tipo inteiro, nem decimais cujo valor vezes 1000000 passe do alcance de `longo`.

Para montar um texto em partes, veja `acumulador.md`.

## A classe `Car`

Classificação e conversão de caracteres, **só ASCII**. Todos os métodos são `estatico`: chame por `Car.metodo(...)`.

| Método | O que faz |
|---|---|
| `bool Car.ehDigito(car c)` | `0` a `9` |
| `bool Car.ehLetra(car c)` | `a` a `z` e `A` a `Z` (sem acentos) |
| `bool Car.ehLetraOuDigito(car c)` | letra ou dígito |
| `bool Car.ehMaiuscula(car c)` / `ehMinuscula(car c)` | letra maiúscula / minúscula |
| `bool Car.ehHex(car c)` | `0`-`9`, `a`-`f`, `A`-`F` |
| `bool Car.ehEspaco(car c)` | espaço e os caracteres de 9 a 13 |
| `car Car.minuscula(car c)` / `maiuscula(car c)` | converte uma letra; qualquer outro caractere volta igual |
| `int Car.valorHex(car c)` | valor de um dígito hexadecimal (0 a 15), ou `-1` se não for |

```
se(Car.ehDigito(c)) soma = soma * 10 + Car.valorHex(c);
car m = Car.minuscula('Q');   // 'q'
```

## Armadilhas

- `caridc` e `caridcs` não enxergam o 0 final: `caridc(txt, 0)` dá `-1`. Para o tamanho, use `textam`.
- `texcomp` só diz se são iguais; não ordena.
- `texacha` e `texcontem` buscam em textos terminados em 0: não enxergam bytes 0 no meio. Para buscar em um `Acumulador`, use `acha` e `contem` dele.
- `ambobter` compara o nome inteiro, até o `=`: `"HOM"` não acha `HOME`.
- `Texto c;` (sem valor) deixa `dados` e `tam` em zero: pode ser copiado e destruído com segurança, mas não pode ser lido nem passado a funções de `car*` (`textam`, `texcomp`...).
- Para comparar o conteúdo, não use `==` nem `!=`: use `texcomp(t, "abc")` ou `t.igual(outro)`.
- `Texto` copia sempre: textos grandes passados por valor são copiados inteiros. Prefira `Texto*` em parâmetros.
- `somar` e `igual` recebem `Texto*`. Para comparar um `Texto` com um `car*`, use `texcomp`.
- `Texto` não confere falta de memória: se `malocar` devolver `0`, a cópia escreve em endereço inválido.
- `a = a` com `Texto` (copiar para si mesmo) é ignorado com segurança por `copiar`.
- Chamar `preencher` de novo num `Texto` que já tem conteúdo vaza o anterior: use `copiar`, que libera antes.
- `valorInt` e `valorDobro` não avisam quando não havia número: o texto `"abc"` vale 0.
- `valorLongo` exige a base como argumento (não há argumento padrão): passe `10` para decimal comum.
- `Car` só conhece ASCII: um byte de 128 a 255 (parte de uma letra acentuada em UTF-8) não é letra, nem maiúscula, nem minúscula.
