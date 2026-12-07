# Biblioteca padrão

As bibliotecas que vêm com o `fpbc`. Todas ficam na pasta apontada por `FPB_RAIZ` e são incluídas com `~`:

```
#incluir "~impressao.fpb"
#incluir "~vetores.fpb"
```

| Página | Biblioteca | Assunto |
|---|---|---|
| `impressao.md` | `impressao.fpb` | escrever na tela, `escreverf`, sair do programa |
| `mem.md` | `mem.fpb` | `malocar`, `mliberar`, `mrealocar`, depuração com `__MEMDEBUG` |
| `texs.md` | `texs.fpb` | a classe `Texto`, as funções de texto e conversão, `ler_car` |
| `acumulador.md` | `acumulador.fpb` | a classe `Acumulador`: buffer de texto que cresce sozinho |
| `vetores.md` | `vetores.fpb` | o modelo `Vetor<T>` |
| `mat.md` | `mat.fpb` | a classe `Mat`: aleatórios, exponencial, raiz, seno, ativações |
| `arquivos.md` | `arquivos.fpb` | a classe `Arquivo`: abrir, ler e operações de pasta |
| `threads.md` | `threads.fpb` | linhas de execução e armazenamento local |
| `sischamada.md` | `sischamada.fpb` | os nomes das chamadas de sistema |
| `sistema.md` | `sistema.fpb` | relógio, `dormir`, `pid`, `tid`, pasta atual, `ioctl`, escrita bruta |
| `graficos/opengl/egl.md` | `graficos/opengl/egl.fpb` | contexto e superfície de desenho |
| `graficos/opengl/gles.md` | `graficos/opengl/gles.fpb` | funções de desenho (OpenGL ES 2) |

## Quem inclui quem

```
impressao → texs
impressao → sischamada
mem       → sischamada
acumulador → mem
acumulador → texs
mem       → impressao   (só com __MEMDEBUG ligado)
```

- `texs.fpb` não inclui nada, mas `Texto` usa `malocar` e `mliberar`, de `mem.fpb`.
- `impressao.fpb` traz `texs.fpb` e `sischamada.fpb`, mas **não** traz `mem.fpb`. Quem usa `Texto` precisa incluir `~mem.fpb` também.
- Com `__MEMDEBUG` ligado, `mem.fpb` e `impressao.fpb` passam a se incluir. Como o mesmo arquivo vale uma vez só (veja `diretivas.md`), isso não causa problema.
- `sistema.fpb` só inclui `sischamada.fpb`; nenhuma outra biblioteca o inclui.

Inclua sempre explicitamente o que você usa: o código fica mais claro e não depende de quem inclui quem.

## Convenções

- Nomes em português, sem acento nas funções (`escreverl`, `malocar`).
- Funções soltas usam prefixos curtos: `escrever...`, `m...` (memória), `tex...` (texto), `th...` (threads).
- Classes só com métodos `estatico` (`Mat`, `EGL`, `GL20`, `Sistema`) servem como espaço de nomes: não se cria objeto delas.
- Só `malocar` avisa falta de memória (devolve `0`). Nenhuma outra biblioteca confere isso, nem os limites de vetor. Quem chama é responsável.
