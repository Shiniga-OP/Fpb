# Biblioteca padrão

As bibliotecas que vêm com o `fpbc`. Todas ficam na pasta apontada por `FPB_RAIZ` e são incluídas com `~`:

```
#incluir "~impressao.fpb"
#incluir "~vetores.fpb"
```

| Página | Biblioteca | Assunto |
|---|---|---|
| `impressao.md` | `impressao.fpb` | escrever na tela, `escreverf`, sair do programa |
| `mem.md` | `mem.fpb` | `malocar`, `mliberar`, `mrealocar` |
| `texs.md` | `texs.fpb` | a classe `Texto` e as funções de texto e conversão |
| `vetores.md` | `vetores.fpb` | o modelo `Vetor<T>` |
| `mat.md` | `mat.fpb` | a classe `Mat`: aleatórios, exponencial, raiz, ativações |
| `arquivos.md` | `arquivos.fpb` | a classe `Arquivo`: abrir e ler |
| `threads.md` | `threads.fpb` | linhas de execução e armazenamento local |
| `sischamada.md` | `sischamada.fpb` | os nomes das chamadas de sistema |
| `sistema.md` | `sistema.fpb` | relógio, `dormir`, `pid`, `tid`, escrita bruta |
| `graficos/opengl/egl.md` | `graficos/opengl/egl.fpb` | contexto e superfície de desenho |
| `graficos/opengl/gles.md` | `graficos/opengl/gles.fpb` | funções de desenho (OpenGL ES 2) |

## Quem inclui quem

```
sischamada ← mem ← impressao ← texs
```

`sistema.fpb` só inclui `sischamada.fpb`; nenhuma outra biblioteca o inclui.

Na prática, `mem.fpb`, `impressao.fpb` e `texs.fpb` se incluem entre si. Como o mesmo arquivo vale uma vez só (veja `diretivas.md`), incluir qualquer um deles traz os três, e as funções de todos ficam visíveis. Mesmo assim, inclua explicitamente o que você usa: o código fica mais claro.

## Convenções

- Nomes em português, sem acento nas funções (`escreverl`, `malocar`).
- Funções soltas usam prefixos curtos: `escrever...`, `m...` (memória), `tex...` (texto), `th...` (threads).
- Classes só com métodos `estatico` (`Mat`, `EGL`, `GL20`, `Sistema`) servem como espaço de nomes: não se cria objeto delas.
- Nenhuma biblioteca confere limites de vetor nem trata falta de memória. Quem chama é responsável.
