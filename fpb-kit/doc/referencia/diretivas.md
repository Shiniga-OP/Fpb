# Diretivas

Diretivas começam com `#` e são tratadas antes da análise do código (as de macro e condição) ou pelo compilador (as demais). Uma diretiva desconhecida é erro: "diretiva desconhecida '#nome'".

| Diretiva | Para que serve |
|---|---|
| `#incluir` | traz outro arquivo `.fpb` |
| `#macro` ... `#macrofim` | define um nome que vira um trecho de código |
| `#macrorm` | tira uma macro da tabela |
| `#se` `#senaose` `#senao` `#sefim` | compilação condicional |
| `#alvo` | escolhe arquitetura e sistema |
| `#ligar` | liga uma biblioteca do sistema |
| `#espaco` | declara um tipo composto (veja `espacos.md`) |
| `#classe` | declara uma classe (veja `classes.md`) |
| `#interface` | declara uma interface: métodos chamados pela tabela de funções do objeto (veja `classes.md`) |
| `#chamada_sistema` | chama o sistema operacional direto |
| `#instrucao` | emite uma instrução crua da arquitetura |
| `#ler_reg` `#escrever_reg` | lê e escreve um registrador de sistema |

## `#incluir`

```
#incluir "~impressao.fpb"
#incluir "util.fpb"
```

- `"~caminho"` é relativo à raiz das bibliotecas: a variável de ambiente `FPB_RAIZ`, ou a pasta atual se ela não existir.
- Qualquer outro caminho é relativo à pasta do arquivo que tem o `#incluir`.
- O mesmo arquivo incluído mais de uma vez (mesmo por caminhos diferentes) vale uma vez só.
- Uma biblioteca pode incluir outras.
- O `;` no fim é opcional.
- Se o arquivo não existe, o erro aponta para o caminho no `#incluir`.

Funções, espaços e variáveis globais das bibliotecas ficam visíveis no arquivo que incluiu. Nomes repetidos entre arquivos são erro.

## `#macro`

```
#macro MAXIMO
    100
#macrofim

int v = MAXIMO;
```

Cada uso do nome é trocado, antes da análise, pelos tokens do corpo.

- Macros podem usar outras macros. Uma macro que se referencia, direta ou indiretamente, é erro.
- Não pode haver `#macro` dentro de outra macro, e toda macro precisa de `#macrofim`.
- Redefinir uma macro com corpo ou parâmetros diferentes é erro. Repetir a mesma definição é aceito.
- Há uma tabela só: uma macro definida numa biblioteca vale em quem a inclui.
- A troca vale para identificadores, não para o conteúdo de textos.
- Textos adjacentes são unidos: `"a" "b"` vira `"ab"`.

A troca é só de texto. Use parênteses no corpo se ele for uma conta: com `#macro DOBRO 2 * 5`, a expressão `10 - DOBRO` e `DOBRO * 3` funcionam, mas com `#macro SOMA 1 + 2`, `SOMA * 3` vale 7. Escreva `(1 + 2)`.

### Macros com parâmetros

```
#macro DIZER(msg)
    escrever(msg)
#macrofim

#macro DOBRO(x)
    ((x) * 2)
#macrofim

nulo inicio() {
    DIZER("exemplo");
    int v = DOBRO(DOBRO(3));
}
```

Com `(` colado no nome, a macro tem parâmetros. O uso `NOME(a, b)` troca cada parâmetro do corpo pelo argumento, e o resultado é expandido de novo.

- O `(` precisa estar na mesma linha e colado no nome. `#macro SOMA (1 + 2)` tem corpo `(1 + 2)` e nenhum parâmetro, e um `(` na linha de baixo também é corpo. Qualquer coisa que não seja uma lista de nomes entre os parênteses também vira corpo.
- `#macro NOME()` é aceito: a macro não recebe argumentos e é usada como `NOME()`.
- Os argumentos se separam por `,` fora de parênteses: `DOBRO((1, 2))` tem um argumento só. Vírgulas dentro de `{}` ou `[]` separam argumentos.
- Os argumentos são expandidos antes de entrar no corpo, então `DOBRO(DOBRO(3))` vale.
- O resultado é expandido de novo, então um argumento pode ser o nome de outra macro com parâmetros (o padrão "X-macro"):

```
#macro APLICAR(m, a)
    m(a)
#macrofim

APLICAR(DIZER, "ok\n");
```

- Um nome de macro com parâmetros sem `(` depois é só um identificador comum. Isso permite passá-la como argumento, como o `DIZER` acima.
- Número errado de argumentos é erro: "a macro 'X' espera N argumento(s), mas recebeu M".
- Parâmetro repetido na mesma macro é erro: "parâmetro 'x' repetido na macro 'NOME'".
- Os usos de macro dentro das chaves de um `enum` também são expandidos, então uma macro pode gerar constantes.

#### O `;` fica no uso, não no corpo

A troca é só de texto. Se o corpo termina em `;`, o uso `DIZER("a");` vira `escrever("a"); ;`, e o `;` sobrando é erro de sintaxe ("esperado chamada de função"). Deixe o `;` de fora do corpo e escreva no uso.

#### `__TEXTO`

`__TEXTO(a)` no corpo vira um texto com o argumento `a` como foi escrito. O argumento precisa ser um token só, e `__TEXTO` só aceita o nome de um parâmetro da macro.

```
#macro NOME(x)
    __TEXTO(x)
#macrofim

escrever("valor: " NOME(abc) "\n"); // "valor: abc\n"
```

Os textos adjacentes são unidos depois da troca.

### `#macrorm`

```
#macro BUSCAR(n)
    se(texcomp(nome, __TEXTO(n)) == 0) retorne verdade;
#macrofim

bool achar(car* nome) {
    LISTA(BUSCAR)
    retorne falso;
}

#macrorm BUSCAR
```

`#macrorm NOME` tira a macro da tabela. Do ponto em que aparece em diante, `NOME` volta a ser um identificador comum, `#se(NOME)` deixa de valer, e o nome pode ser definido de novo com outro corpo.

- Serve para macros de uso local, que não devem vazar para o resto do arquivo nem para quem o inclui.
- Remover uma macro que não existe é erro: "macro 'X' não está definida".
- Vale a macro com ou sem parâmetros.
- Não pode estar dentro de uma macro, e dentro de um `#se` que não vale ela não roda.
- Como a tabela é única, um `#macrorm` numa biblioteca também vale em quem a inclui.

### Macros do compilador

O compilador define sozinho, com o valor 1, macros que dizem qual é o alvo da compilação. Elas servem para `#se`.

| Macro | Definida quando |
|---|---|
| `__ARM64__` | a arquitetura é `arm64` |
| `__LINUX__` | o sistema é Linux ou Android |
| `__ANDROID__` | o sistema é Android |
| `__WIN__` | o sistema é Windows |

Como `__LINUX__` também vale no Android, teste `__ANDROID__` primeiro quando precisar diferenciar os dois:

```
#se(__ANDROID__)
    #macro CAMINHO
        "/data/local/tmp"
    #macrofim
#senaose(__LINUX__)
    #macro CAMINHO
        "/tmp"
    #macrofim
#sefim
```

## Compilação condicional

```
#macro COMPLETO
    1
#macrofim

#se(COMPLETO)
    #macro TITULO
        "completo"
    #macrofim
#senaose(MEDIO)
    #macro TITULO
        "medio"
    #macrofim
#senao
    #macro TITULO
        "simples"
    #macrofim
#sefim
```

- `#se(NOME)` vale se a macro `NOME` está definida. `#se(!NOME)` vale se **não** está. O valor da macro não importa, só se ela existe.
- `#senaose(NOME)` e `#senao` são opcionais. `#senao` precisa ser o último do bloco.
- Todo `#se` precisa de um `#sefim`.
- Blocos podem ser aninhados.
- O trecho que não vale é descartado: nada nele é analisado, e uma `#macro` dentro dele não é definida.

## `#alvo`

Escolhe o alvo da compilação no formato `arquitetura-sistema`. Fica no arquivo principal e vale mais que a opção `--alvo` da linha de comando.

## `#ligar`

```
#ligar "minhabibli"
```

Pede ao ligador a biblioteca `libminhabibli.so`. Com pelo menos um `#ligar`, o executável é dinâmico. As funções da biblioteca são declaradas como externas, sem corpo (veja `funcoes.md`).

## `#chamada_sistema`

Chama o sistema operacional direto, sem biblioteca.

```
#chamada_sistema 1, 1, "ola\n", 4;
#chamada_sistema 2, 0;
```

Forma: `#chamada_sistema id, arg1, arg2, ...;`

- `id` é um número **da linguagem**, não o da chamada real, e precisa ser constante. Cada arquitetura traduz para o número certo. A biblioteca `sischamada.fpb` dá nome a cada um (veja `sischamada.md`).
- Os demais valores vão na ordem para os argumentos da chamada, no máximo 6.
- Um texto literal vira o endereço dele.

| id | Chamada | Número em ARM64 Linux |
|---|---|---|
| 1 | escrever | 64 |
| 2 | sair | 93 |
| 3 | alocar | 222 |
| 4 | liberar | 215 |
| 5 | aleatório | 278 |
| 6 | abrir | 56 |
| 7 | fechar | 57 |
| 8 | ler | 63 |
| 9 | posicionar | 62 |
| 10 | clone | 220 |
| 11 | futex | 98 |
| 12 | sair em grupo | 94 |
| 13 | relógio | 113 |
| 14 | dormir | 101 |
| 15 | PID | 172 |
| 16 | TID | 178 |
| 17 | ceder | 124 |
| 18 | executar | 221 |
| 19 | esperar | 260 |
| 20 | cano | 59 |
| 21 | duplicar | 24 |
| 22 | remover | 35 |
| 23 | ler link | 78 |
| 24 | pasta atual | 17 |
| 25 | criar pasta | 34 |
| 26 | controlar | 29 |

Para guardar o retorno (sempre 8 bytes), use como valor:

```
nulo* p = #chamada_sistema 3, ...;
longo n = #chamada_sistema 8, ...;
retorne #chamada_sistema 2, 0;
```

`final` não aceita `#chamada_sistema`, porque o valor precisa ser constante.

## `#instrucao`

Emite uma instrução crua da arquitetura, escolhida pelo nome. Serve para código que roda sem sistema operacional (núcleos, tratadores de exceção).

```
#instrucao<ESPERAR_INT>;
#instrucao<BARREIRA_DADOS>;
```

Forma: `#instrucao<NOME>;`. A instrução não recebe operandos e não tem valor, então só vale como comando. O `;` é obrigatório.

| Nome | O que faz |
|---|---|
| `SAIR_EXCECAO` | retorna de uma exceção |
| `ESPERAR_INT` | pausa o processador até uma interrupção |
| `ESPERAR_EVENTO` | pausa o processador até um evento |
| `SINALIZAR_EVENTO` | sinaliza um evento aos outros processadores |
| `NADA` | não faz nada |
| `BARREIRA_INST` | barreira de instruções |
| `BARREIRA_DADOS` | barreira de dados |
| `BARREIRA_MEM` | barreira de memória |
| `LIMPAR_TLB` | invalida a TLB |
| `LIMPAR_ICACHE` | invalida a cache de instruções |
| `SIS_CHAMADA` | chamada ao sistema (nível do núcleo) |
| `HIP_CHAMADA` | chamada ao hipervisor |
| `SEG_CHAMADA` | chamada ao monitor seguro |

Um nome desconhecido é erro.

## `#ler_reg` e `#escrever_reg`

```
longo tls = #ler_reg<TLS>;
#escrever_reg<TLS, tls>;
```

Lê e escreve um registrador de sistema. `#ler_reg<NOME>` vale como valor (8 bytes), e `#escrever_reg<NOME, valor>;` é um comando. O valor escrito tem 8 bytes. No valor de `#escrever_reg`, use parênteses se precisar de um ternário.

Há dois tipos de nome.

**Abstratos** (sem aspas) rodam em qualquer arquitetura:

| Nome | Registrador |
|---|---|
| `TLS` | armazenamento local da linha de execução |
| `SP` | ponteiro de pilha atual |
| `CNTVCT_EL0` | contador (só leitura) |
| `DTB` | endereço do DTB (veja abaixo) |
| `QUADRO_EXCECAO` | estado salvo numa função `@excecao` (veja abaixo) |

**Crus** (entre aspas) são menos portáveis: o nome só existe naquela arquitetura, e o risco é de quem usa.

```
#escrever_reg<"vbar_el1", tabela>;  // ARM64
#escrever_reg<"p15, 0, r0, c12, c0, 0", tabela>;      // ARM32
```

O texto entre aspas vai direto para o montador, que é quem confere o nome.

- ARM64: `x0` a `x30`, ou qualquer registrador de sistema. Se o `fpb-as` não conhecer o nome, use a forma numérica, como `s3_0_c12_c12_5`.
- ARM32: `r0` a `r12`, `lr`, nomes de `mrs`/`msr` como `cpsr` e `cpsr_cx`, ou o `cp15` completo, como `p15, 0, r0, c1, c0, 0`. `sp_usr`, `elr` e `spsr` são emulados pelo compilador.

O compilador também usa os registradores gerais, então o valor deles pode mudar entre um comando e outro.

Um nome desconhecido é erro. Os exemplos abaixo usam os nomes crus do ARM64.

### Contadores e temporizadores

O sistema tem dois temporizadores: o físico (`CNTP_*`) e o virtual (`CNTV_*`). Os dois contam na frequência de `CNTFRQ_EL0`. O contador que se lê é o virtual (`CNTVCT_EL0`). O contador virtual é o físico menos `CNTVOFF_EL2`, então com `CNTVOFF_EL2` em 0 os dois valem o mesmo.

- `*_TVAL_EL0`: contagem regressiva. Escrever um valor arma o temporizador para disparar depois dessa quantidade de batidas. Rearmar também baixa o sinal da interrupção.
- `*_CTL_EL0`: controle. O bit 0 liga o temporizador.
- `*_CVAL_EL0`: valor de comparação absoluto: o temporizador dispara quando o contador chega nele.

Para o nível 1 usar o temporizador e o contador físicos, o nível 2 precisa liberá-los em `CNTHCTL_EL2`. O virtual não precisa dessa liberação.

```
// no nível 2, antes de descer para o nível 1
#escrever_reg<"cnthctl_el2", 3L>;
#escrever_reg<"cntvoff_el2", 0L>;

// temporizador virtual: 1 batida por segundo
longo intervalo = #ler_reg<"cntfrq_el0">;
#escrever_reg<"cntv_tval_el0", intervalo>;
#escrever_reg<"cntv_ctl_el0", 1L>;
```

### DTB

`#ler_reg<DTB>` vale o endereço que a função recebeu como DTB, sem precisar citar o registrador da arquitetura:

| Arquitetura | Registrador |
|---|---|
| ARM64 | `x0` |
| ARM32 | `r2` |

```
longo endereco_dtb;

@nua
nulo entrada() {
    longo dtb = #ler_reg<DTB>;
    endereco_dtb = dtb;
}
```

- Só vale numa função `@nua`, e tem que ser a primeira coisa do corpo, antes de qualquer código que possa sobrescrever o registrador.
- É só de leitura: `#escrever_reg<DTB, ...>` é erro.
- O valor só é o DTB se quem chamou a função o colocou nesse registrador, como no protocolo de inicialização do Linux. No QEMU, um ELF carregado com `-kernel` não recebe o DTB no registrador.
- No ARM32, uma `@nua` não pode passar argumentos: para entregar o endereço a outra função, use uma variável global.

### Quadro de uma exceção

Dentro de uma função `@excecao`, `#ler_reg<QUADRO_EXCECAO>` vale o endereço onde o compilador salvou o estado do código interrompido. Cada posição tem 8 bytes, então o quadro se lê como um array de `longo`:

| Posição | Conteúdo |
|---|---|
| 0 a 30 | `x0` a `x30` |
| 31 | sem uso |
| 32 | `ELR_EL1` (para onde a exceção volta) |
| 33 | `SPSR_EL1` (estado salvo) |

Tudo o que for gravado no quadro vale na volta: no fim do tratador, o compilador restaura os registradores a partir dele. Gravar na posição 0 muda o `x0` que o código interrompido recebe de volta.

```
@excecao
nulo caso_sincrona() {
    longo q = #ler_reg<QUADRO_EXCECAO>;
    longo* quadro = (longo*)q;
    // chamada de sistema no padrão Linux ARM64: número em x8, argumentos em x0 a x5, retorno em x0
    quadro[0] = tratar_chamada(quadro[8], quadro[0], quadro[1]);
}
```

- Só vale dentro de `@excecao`. Em qualquer outra função é erro de compilação.
- É só de leitura: `#escrever_reg<QUADRO_EXCECAO, ...>` é erro.
- O endereço só vale enquanto o tratador roda. Uma função chamada por ele recebe o quadro como parâmetro comum.
- Os registradores de ponto flutuante não fazem parte do quadro.

## Anotações com `@`

| Anotação | Onde | O que faz |
|---|---|---|
| `@exportar` | antes de uma função | exporta a função e a torna raiz de compilação (veja `funcoes.md`) |
| `@exportar` | antes de uma `#classe` | exporta a classe: os métodos que não são `@unico` passam pela tabela de métodos (veja `classes.md`) |
| `@nua` | antes de uma função | função sem prólogo, epílogo nem `ret` (veja `funcoes.md`) |
| `@excecao` | antes de uma função | tratador de exceção: salva o estado e termina em `eret` (veja `funcoes.md`) |
| `@alinhado(n)` | antes de um array global | alinha o array em `n` bytes (veja `tipos.md`) |
| `@sobrepor` | antes de um método | marca a redefinição de um método da base (veja `classes.md`) |
| `@unico` | antes de um método | o método não pode ser sobreposto, e é chamado direto (veja `classes.md`) |
| `@consulta` | antes de um método de `#interface` | método que pergunta por outra interface (veja `classes.md`) |
| `@lista` | antes de um método | marca o método que recebe cada item de `{ a, b }` (veja `classes.md`) |

## Modelos

Uma `#classe` com parâmetros de tipo entre `<` e `>` é um modelo. Cada uso com tipos diferentes gera uma classe nova.

```
#classe Caixa<T> {
    T valor;

    T obter() {
        retorne valor;
    }
}

nulo inicio() {
    Caixa<int> a;
    Caixa<car*> b;
}
```

- `Caixa<int>` vira uma classe chamada `Caixa_int`, e `Caixa<car*>` vira `Caixa_carPtr`.
- Vários parâmetros se separam por vírgula: `Par<A, B>`. Modelos podem usar outros modelos (`Par<Caixa<int>, int>`).
- Cada combinação é gerada uma vez.
- O modelo pode ser declarado numa biblioteca e usado no arquivo principal.
- `Caixa<Caixa<int>>` é aceito: o `>>` que fecha dois modelos é lido como dois `>`.
- Cada tipo usado como argumento aceita no máximo um `*`: `Caixa<car*>` vale, mas `Caixa<int**>` não é lido.
- Um número errado de tipos é erro: "O modelo 'X' espera N tipo(s)".

### `novo` com modelos

`novo Caixa<int>(args)` funciona como o `novo` de uma classe comum: aloca na memória RAM, chama o construtor e devolve um `Caixa_int*`. Libere com `apagar`.

```
Caixa<int>* p = novo Caixa<int>();
p.valor = 3;
apagar p;
```

## Armadilhas

- `#macrorm` não tem volta: para usar a macro de novo, defina-a outra vez.
- `#macro` troca texto, não valores: sem parênteses, a precedência do uso pode mudar o resultado.
- Com parâmetros, use parênteses também em volta de cada parâmetro no corpo: `(x) * 2`, e não `x * 2`, senão `DOBRO(1 + 2)` vira `1 + 2 * 2`.
- O corpo de uma macro não leva `;` no fim se o uso já termina em `;`: o `;` sobrando é erro de sintaxe.
- `#macro NOME (x)` com espaço antes do `(` não declara parâmetro: `(x)` vira o corpo.
- `#se` testa se o nome está definido, não o valor dele: `#se(X)` vale mesmo com `#macro X 0`.
- O nome do parâmetro de tipo (`T`) é trocado em todo o corpo do modelo: não use esse nome para campo, variável ou método.
- Esquecer `#sefim` ou `#macrofim` é erro, e o erro aponta para o início do bloco.
- `#alvo` só é lido no arquivo principal.
- Um caminho `"~..."` sem `FPB_RAIZ` definida é procurado a partir da pasta atual.
- `__LINUX__` vale também no Android: para tratar só o Linux "puro", teste `__ANDROID__` antes.
- `#instrucao` não confere o contexto: usar `SAIR_EXCECAO` ou `SIS_CHAMADA` fora do nível certo trava ou derruba o programa na execução, sem erro de compilação.
- Os registradores de `#ler_reg` e `#escrever_reg` são da arquitetura: o nome precisa existir no alvo escolhido.
- `QUADRO_EXCECAO` não vale fora de `@excecao`, e escrever em posições além de 33 corrompe a pilha do tratador.
