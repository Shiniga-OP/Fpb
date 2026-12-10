# Início

FPB (Fácil Programação Baixo nível) é uma linguagem de programação de baixo nível com sintaxe em português. O compilador `fpbc` traduz o código para linguagem de montagem do alvo, monta com `as` e liga com `ld`, e entrega um executável.

- Sem coletor de lixo: a memória é gerenciada à mão, com `novo` e `apagar`.
- Tipos de tamanho fixo (`int` tem 4 bytes, `longo` tem 8), ponteiros, espaços e classes.

## Primeiro programa

Crie o arquivo `ola.fpb`:

```
#incluir "~impressao.fpb"

nulo inicio() {
    escreverl("Ola, mundo!");
}
```

- `inicio` é o ponto de entrada. Quando ele termina, o programa sai com código 0.

Compile e rode:

```
fpbc ola.fpb
./ola
```

O executável é criado na pasta atual, com o nome do arquivo sem a extensão.

## Usando o `fpbc`

```
fpbc <arquivo.fpb> [opcoes]
```

| Opção | O que faz |
|---|---|
| `-s saida` | caminho do executável final |
| `-asm` | mantém o arquivo `.asm` gerado |
| `--alvo arquitetura-sistema` | escolhe o alvo. O `#alvo` do fonte vale mais |
| `-O0` / `-O1` | nível de otimização. O padrão é `-O0` (nenhuma). Veja `otimizacoes.md` |
| `-otimi-info` | mostra no `stderr` o que cada otimização alterou |
| `-base endereco` | endereço do `.text` no executável (o `-Ttext` do `ld`) |
| `-pie` | gera executável de posição independente. É ligado sozinho quando o programa usa `#ligar` e o alvo é Android (ou o ligador dinâmico é o `linker` do Android) |
| `-interp caminho` | ligador dinâmico do executável. O padrão é o do próprio `fpbc` |
| `-rota pasta` | pasta de bibliotecas, usada na ligação e gravada no executável |
| `-diag` | só imprime os diagnósticos, sem montar nem ligar |
| `--arquivo caminho` | caminho real do fonte, para resolver os `#incluir` quando a entrada vem da entrada padrão |
| `-v` | mostra a versão, a arquitetura e o sistema |

Se o arquivo de entrada for `-`, o código vem da entrada padrão e, sem `-s`, o programa é compilado, executado e apagado em seguida; o código de saída dele vira o do `fpbc`. Com um arquivo normal, o executável fica no disco.

O alvo tem o formato `arquitetura-sistema` (por exemplo `arm64-linux`). Hoje só existe a arquitetura `arm64`; outra dá o erro "Arquitetura desconhecida".

O `-base` serve para programas que não rodam sobre um sistema operacional (como um núcleo): ele define o endereço onde o `.text` é carregado. O ponto de entrada é o símbolo `inicio` (`-e inicio` no `ld`).

```
fpbc nucleo.fpb -base 0x80000
```

Precisam estar na lista de programas do sistema: o montador `as` e o ligador `ld`. A variável `FPB_RAIZ` aponta para a pasta das bibliotecas usadas nos `#incluir "~..."`.

### Erros

Os erros mostram o trecho do código com um sublinhado (exemplo ilustrativo, o formato exato pode variar um pouco):

```
erro semântico: Variável 'x' não foi declarada
 --> [arquivo principal] ola.fpb:4:5
```

O compilador tenta seguir depois de um erro, então vários podem aparecer de uma vez.

Com `-diag`, cada erro sai em uma linha `linha:colunaInicial:colunaFinal:E:mensagem`, com posições começando em 0, pensado para editores. Detalhes dessa saída:

- Só saem os erros do arquivo principal: os de arquivos incluídos não aparecem.
- Uma nota que acompanha o erro vem entre parênteses, no fim da mensagem.
- Um erro sem posição (que não aponta para um ponto do código) sai na linha 0.

## Estrutura de um arquivo

Um arquivo `.fpb` é uma sequência de:

- diretivas: `#incluir`, `#alvo`, `#ligar`, `#macro`... (veja `referencia/diretivas.md`);
- tipos: `#espaco`, `#classe` e `#interface` (veja `referencia/espacos.md` e `referencia/classes.md`);
- enumerações: `enum Nome { A, B }` (veja `referencia/tipos.md`);
- variáveis globais: `estatico int x = 0;`;
- funções (veja `referencia/funcoes.md`).

Um programa precisa de `inicio`. Sem ele, o arquivo é compilado como biblioteca (`.so`). Se não há nenhuma função raiz (`inicio` ou `@exportar`), o compilador dá o erro "Nenhuma função raiz".

Comentários: `// até o fim da linha` e `/* em bloco */`.

## Mapa da documentação

| Página | Assunto |
|---|---|
| `referencia/tipos.md` | tipos, literais, conversões, arrays, constantes e `enum` |
| `referencia/operadores.md` | operadores e precedência |
| `referencia/comandos.md` | `se`, `escolher`, `enquanto`, `por`, `pare`, `continue`, atribuição, `retorne`, `tentar` e `lancar` |
| `referencia/funcoes.md` | funções, parâmetros, retorno, globais, `@nua` e `@excecao` |
| `referencia/espacos.md` | tipos compostos |
| `referencia/classes.md` | classes, construtores, herança, interfaces |
| `referencia/diretivas.md` | `#incluir`, macros, condicionais, chamadas de sistema, instruções e registradores |
| `referencia/otimizacoes.md` | `-O1` e as otimizações da IR |

## Palavras reservadas

| Grupo | Palavras |
|---|---|
| Tipos | `nulo` `int` `longo` `curto` `byte` `car` `bool` `flu` `dobro` |
| Valores | `verdade` `falso` |
| Controle | `se` `senao` (ou `senão`) `escolher` `caso` `enquanto` (ou `enq`) `por` `pare` `continue` `retorne` |
| Exceções | `tentar` `pegar` `lancar` |
| Memória | `novo` `apagar` |
| Declaração | `final` `estatico` `enum` `herda` `representante` |
| Reservada, sem uso hoje | `sem_sinal` |

`bytes` não é uma palavra reservada, mas `bytes(...)` é tratado de forma especial (veja `referencia/tipos.md`).
