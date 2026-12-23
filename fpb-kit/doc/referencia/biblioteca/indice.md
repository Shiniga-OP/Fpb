# Biblioteca padrão

As bibliotecas que vêm com o `fpbc`. Todas ficam na pasta apontada por `FPB_RAIZ` e são incluídas com `~`:

```
#incluir "~impressao.fpb"
#incluir "~vetores.fpb"
```

| Página | Biblioteca | Assunto |
|---|---|---|
| `impressao.md` | `impressao.fpb` | escrever na tela e na saída de erro, `escreverf`, sair do programa |
| `formato.md` | `formato.fpb` | o formatador (`%i`, `%t`...) usado por `escreverf` e `Acumulador.addf` |
| `mem.md` | `mem.fpb` | `malocar`, `mliberar`, `mrealocar`, `mzerar`, `mcopiar`, `mmover`, `mcomparar`, modo arena (`__ARENA`), depuração com `__MEMDEBUG` |
| `texs.md` | `texs.fpb` | a classe `Texto`, a classe `Numeros`, a classe `Car`, as funções de texto, busca (`texacha`, `texcontem`, `texcomeca`, `textermina`), cópia (`texduplicar`) e conversão (inclusive número para `Texto` com `Texto.converter`), `ler_car` |
| `acumulador.md` | `acumulador.fpb` | a classe `Acumulador`: buffer de texto que cresce sozinho, com chamadas encadeáveis e busca |
| `algoritmo.md` | `algoritmo.fpb` | a classe `Algo`: algoritmos genéricos (`procurar`, `min`, `max`, `limitar`, `trocar`) |
| `vetores.md` | `vetores.fpb` | o modelo `Vetor<T>` |
| `ponteiros.md` | `ponteiros.fpb` | o modelo `Ptr<T>`: ponteiro dono com cópia profunda |
| `mapa.md` | `mapa.fpb` | o modelo `Mapa<K, V>`: tabela de espalhamento (chave genérica, modo texto) |
| `mat.md` | `mat.fpb` | a classe `Mat`: aleatórios, exponencial, raiz, seno, ativações, bits de flutuantes |
| `arquivos.md` | `arquivos.fpb` | a classe `Arquivo`: abrir, ler, escrever e operações de pasta |
| `caminho.md` | `caminho.fpb` | a classe `Caminho`: operações sobre o texto de um caminho (pasta, nome sem extensão) |
| `threads.md` | `threads.fpb` | linhas de execução e armazenamento local |
| `sischamada.md` | `sischamada.fpb` | os nomes das chamadas de sistema |
| `sistema.md` | `sistema.fpb` | relógio, `dormir`, `pid`, `tid`, pasta atual, `ioctl`, escrita bruta, `executar` (roda um comando) |
| `graficos/opengl/egl.md` | `graficos/opengl/egl.fpb` | contexto e superfície de desenho |
| `graficos/opengl/gles.md` | `graficos/opengl/gles.fpb` | funções de desenho (OpenGL ES 2) |

## Quem inclui quem

```
impressao -> texs
impressao -> formato
impressao -> sischamada
formato -> texs
mem -> sischamada
mem -> impressao (só com __MEMDEBUG ligado)
acumulador -> mem
acumulador -> texs
acumulador -> formato
sistema -> sischamada
arquivos -> mem
arquivos -> texs
arquivos -> sischamada
caminho -> arquivos
caminho -> acumulador
mapa -> mem
mapa -> texs
vetores -> mem
ponteiros -> mem
```

- `algoritmo.fpb` não inclui nada.
- `texs.fpb` não inclui nada, mas `Texto` usa `malocar` e `mliberar`, de `mem.fpb`.
- `impressao.fpb` traz `texs.fpb`, `formato.fpb` e `sischamada.fpb`, mas **não** traz `mem.fpb`. Quem usa `Texto` precisa incluir `~mem.fpb` também.
- Com `__MEMDEBUG` ligado, `mem.fpb` passa a incluir `impressao.fpb`. O caminho contrário não existe: `impressao.fpb` nunca inclui `mem.fpb`, então não há ciclo.
- `sistema.fpb` só inclui `sischamada.fpb`; nenhuma outra biblioteca o inclui. Como `sischamada.fpb` define macros (`PID`, `LER`, `SAIR`...), quem inclui `sistema.fpb`, `impressao.fpb` ou `mem.fpb` recebe esses nomes e não pode usá-los para outra coisa.

Inclua sempre explicitamente o que você usa: o código fica mais claro e não depende de quem inclui quem.

## Convenções

- Nomes em português, sem acento nas funções (`escreverl`, `malocar`).
- Funções soltas usam prefixos curtos: `escrever...`, `m...` (memória), `tex...` (texto), `th...` (threads).
- Classes só com métodos `estatico` (`Mat`, `EGL`, `GL20`, `Sistema`, `Numeros`, `Car`, `Caminho`, `Algo`) servem como espaço de nomes: não se cria objeto delas.
- Só `malocar` avisa falta de memória (devolve `0`). Nenhuma outra biblioteca confere isso, nem os limites de vetor. Quem chama é responsável.
