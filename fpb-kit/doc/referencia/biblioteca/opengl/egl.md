# opengl/egl.fpb

Liga o desenho à tela: escolhe a configuração, cria a superfície e o contexto. Vem antes de qualquer chamada de `gles.fpb`.

```
#incluir "~opengl/egl.fpb"
```

A biblioteca liga `libEGL` (`#ligar "EGL"`), então o executável é dinâmico (veja `diretivas.md`). Ela inclui `~mem.fpb`.

## `ContextoEGL`

A forma curta: uma classe que faz todo o preparo.

```
ContextoEGL ctx;
se(!ctx.iniciar((nulo*)0, janela)) {
    escreverl("sem configuração compatível");
    retorne;
}
int l = ctx.largura();
int a = ctx.altura();
```

| Membro | O que faz |
|---|---|
| `ContextoEGL()` | construtor: chama `padrao()` |
| `nulo padrao()` | põe os valores iniciais dos campos abaixo |
| `int vermelho, verde, azul` | bits por cor pedidos (começam em 8) |
| `int profundidade` | bits de profundidade (começa em 16) |
| `int versao` | versão do cliente (começa em 2) |
| `nulo* tela, superficie, ctx` | preenchidos por `iniciar` |
| `bool iniciar(nulo* idTela, nulo* janelaNativa)` | prepara tudo; `falso` se nenhuma configuração serve |
| `int consultar(int atributo)` | lê um atributo da superfície |
| `int largura()` / `int altura()` | tamanho da superfície em pixels |
| `nulo trocarBuffers()` | mostra o quadro desenhado |

Como `ContextoEGL ctx;` já chama o construtor, os campos começam com os valores acima. Ajuste-os antes de `iniciar` se quiser outros. `iniciar` usa uma superfície de janela, tira o contexto como atual e pede a troca a cada atualização do vídeo (`trocarIntervalo(tela, 1)`).

Para `idTela`, passe `(nulo*)0` (a tela padrão).

## A classe `EGL`

Métodos `estatico` que embrulham as funções da biblioteca, para quem precisa de mais controle:

| Método | Função embrulhada |
|---|---|
| `obterTela(id)` | `eglGetDisplay` |
| `iniciar(tela, maior, menor)` | `eglInitialize` |
| `vincularAPI(api)` | `eglBindAPI` |
| `escolherConfig(tela, atribs, configs, tam, num)` | `eglChooseConfig` |
| `criarSuperficieJanela(tela, config, janela, atribs)` | `eglCreateWindowSurface` |
| `criarSuperficieOffscreen(tela, config, atribs)` | `eglCreatePbufferSurface` |
| `criarCtx(tela, config, compart, atribs)` | `eglCreateContext` |
| `defAtual(tela, sup, leitura, ctx)` | `eglMakeCurrent` |
| `trocarBuffers(tela, superficie)` | `eglSwapBuffers` |
| `trocarIntervalo(tela, ms)` | `eglSwapInterval` |
| `consultarSuperficie(tela, sup, atrib, valor)` | `eglQuerySurface` |

### Constantes

| Nome | Uso |
|---|---|
| `NENHUM` | termina uma lista de atributos |
| `TIPO_SUPERFICIE`, `PBUFFER_BIT`, `JANELA_BIT` | tipo de superfície |
| `TIPO_RENDER`, `GLES2_BIT` | tipo de desenho |
| `VERMELHO`, `VERDE`, `AZUL`, `PROFUNDIDADE` | bits de cada canal |
| `LARGURA`, `ALTURA` | atributos da superfície |
| `VERSAO_CLIENTE` | versão pedida ao criar o contexto |
| `API_GLES` | argumento de `vincularAPI` |

As listas de atributos são vetores de `int` em pares nome-valor, terminados em `EGL.NENHUM`.

## Armadilhas

- `ContextoEGL` não tem destrutor: a tela, a superfície e o contexto não são destruídos sozinhos.
- `iniciar` não confere falhas de `eglInitialize`, da superfície nem do contexto; só confere se existe configuração.
- A janela nativa vem do sistema de janelas e não é criada por esta biblioteca.
- O contexto vale para a thread que chamou `iniciar`.
