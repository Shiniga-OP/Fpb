# Diretivas

Diretivas começam com `#` e são tratadas antes da análise do código (as de macro e condição) ou pelo compilador (as demais). Uma diretiva desconhecida é erro: "diretiva desconhecida '#nome'".

| Diretiva | Para que serve |
|---|---|
| `#incluir` | traz outro arquivo `.fpb` |
| `#macro` ... `#macrofim` | define um nome que vira um trecho de código |
| `#se` `#senaose` `#senao` `#sefim` | compilação condicional |
| `#alvo` | escolhe arquitetura e sistema |
| `#ligar` | liga uma biblioteca do sistema |
| `#espaco` | declara um tipo composto (veja `espacos.md`) |
| `#classe` | declara uma classe (veja `classes.md`) |
| `#interface` | declara uma interface: métodos chamados pela tabela de funções do objeto (veja `classes.md`) |
| `#chamada_sistema` | chama o sistema operacional direto |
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

- A macro não tem parâmetros.
- Macros podem usar outras macros. Uma macro que se referencia, direta ou indiretamente, é erro.
- Não pode haver `#macro` dentro de outra macro, e toda macro precisa de `#macrofim`.
- Redefinir uma macro com corpo diferente é erro. Repetir a mesma definição é aceito.
- Há uma tabela só: uma macro definida numa biblioteca vale em quem a inclui.
- A troca vale para identificadores, não para o conteúdo de textos.
- Textos adjacentes são unidos: `"a" "b"` vira `"ab"`.

A troca é só de texto. Use parênteses no corpo se ele for uma conta: com `#macro DOBRO 2 * 5`, a expressão `10 - DOBRO` e `DOBRO * 3` funcionam, mas com `#macro SOMA 1 + 2`, `SOMA * 3` vale 7. Escreva `(1 + 2)`.

### Macros do compilador

O compilador define sozinho, com o valor 1, macros que dizem qual é o alvo da compilação (a arquitetura e o sistema). Elas servem para `#se`.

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

- `id` é um número **da linguagem**, não o da chamada real, e precisa ser constante. Cada arquitetura traduz para o número certo.
- Os demais valores vão na ordem para os argumentos da chamada, no máximo 6.
- Um texto literal vira o endereço dele.

| id | Chamada |
|---|---|
| 1 | escrever |
| 2 | sair |
| 3 | alocar |
| 4 | liberar |
| 5 | aleatório |
| 6 | abrir |
| 7 | fechar |
| 8 | ler |
| 9 | posicionar |
| 10 | clone |
| 11 | futex |

Para guardar o retorno (sempre 8 bytes), use como valor:

```
nulo* p = #chamada_sistema 3, ...;
longo n = #chamada_sistema 8, ...;
retorne #chamada_sistema 2, 0;
```

`final` não aceita `#chamada_sistema`, porque o valor precisa ser constante.

## `#ler_reg` e `#escrever_reg`

```
longo tls = #ler_reg<TLS>;
#escrever_reg<TLS, tls>;
```

Lê e escreve um registrador de sistema. Só existe `TLS` (o registrador de armazenamento local da linha de execução). O valor escrito tem 8 bytes. No valor de `#escrever_reg`, use parênteses se precisar de um ternário.

## Anotações com `@`

| Anotação | Onde | O que faz |
|---|---|---|
| `@exportar` | antes de uma função | exporta a função e a torna raiz de compilação (veja `funcoes.md`) |
| `@sobrepor` | antes de um método | marca a redefinição de um método da base (veja `classes.md`) |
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

- `#macro` troca texto, não valores: sem parênteses, a precedência do uso pode mudar o resultado.
- `#se` testa se o nome está definido, não o valor dele: `#se(X)` vale mesmo com `#macro X 0`.
- O nome do parâmetro de tipo (`T`) é trocado em todo o corpo do modelo: não use esse nome para campo, variável ou método.
- Esquecer `#sefim` ou `#macrofim` é erro, e o erro aponta para o início do bloco.
- `#alvo` só é lido no arquivo principal.
- Um caminho `"~..."` sem `FPB_RAIZ` definida é procurado a partir da pasta atual.
