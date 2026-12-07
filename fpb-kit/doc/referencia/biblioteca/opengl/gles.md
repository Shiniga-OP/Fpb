# opengl/gles.fpb

Desenho com OpenGL ES 2. A biblioteca liga `libGLESv2` (`#ligar "GLESv2"`) e precisa de um contexto criado antes (veja `egl.md`).

```
#incluir "~opengl/gles.fpb"
```

Há dois níveis: as funções `gl...` declaradas como externas (`glClear`, `glDrawArrays`...), com os nomes originais da biblioteca, e a classe `GL20`, que dá a elas nomes em português. As duas formas fazem a mesma coisa.

## Limpar a tela

```
GL20.limparCor(0.1, 0.1, 0.2, 1.0);
GL20.limpar(GL20.COR_BUFFER_BIT | GL20.PROF_BUFFER_BIT);
```

| Constante | Valor de OpenGL |
|---|---|
| `COR_BUFFER_BIT` | `GL_COLOR_BUFFER_BIT` |
| `PROF_BUFFER_BIT` | `GL_DEPTH_BUFFER_BIT` |
| `ESTENCIL_BUFFER_BIT` | `GL_STENCIL_BUFFER_BIT` |

## Shaders e programas

| Método | Função |
|---|---|
| `criarShader(tipo)` | `glCreateShader` |
| `fonteShader(shader, qtd, fontes, tams)` | `glShaderSource` |
| `compilarShader(shader)` | `glCompileShader` |
| `obterShaderIV(shader, nome, params)` | `glGetShaderiv` |
| `obterShaderInfo(shader, max, tam, log)` | `glGetShaderInfoLog` |
| `apagarShader(shader)` | `glDeleteShader` |
| `criarPrograma()` | `glCreateProgram` |
| `anexarShader(programa, shader)` | `glAttachShader` |
| `ligarPrograma(programa)` | `glLinkProgram` |
| `obterProgramaIV(programa, nome, params)` | `glGetProgramiv` |
| `obterProgramaInfo(programa, max, tam, log)` | `glGetProgramInfoLog` |
| `usarPrograma(programa)` | `glUseProgram` |
| `apagarPrograma(programa)` | `glDeleteProgram` |

Constantes: `SHADER_VERTICES`, `SHADER_FRAGMENTO`, `STATUS_COMPILACAO`, `LIGAR_STATUS`.

`fonteShader` recebe um vetor de endereços de texto (`longo*`), e `tams` pode ser `(int*)0` quando os textos terminam em 0:

```
int compilar(int tipo, car* fonte) {
    int sh = GL20.criarShader(tipo);
    longo[1] fontes;
    fontes[0] = (longo)fonte;
    GL20.fonteShader(sh, 1, fontes, (int*)0);
    GL20.compilarShader(sh);

    int[1] ok;
    GL20.obterShaderIV(sh, GL20.STATUS_COMPILACAO, ok);
    se(ok[0] == 0) {
        car[512] log;
        GL20.obterShaderInfo(sh, 512, (int*)0, log);
        escreverl(log);
    }
    retorne sh;
}
```

## Desenho

| Método | Função |
|---|---|
| `visualizacao(x, y, largura, altura)` | `glViewport` |
| `habilitar(capacidade)` | `glEnable` |
| `desabilitar(capacidade)` | `glDisable` |
| `localAtributo(programa, nome)` | `glGetAttribLocation` |
| `localUniforme(programa, nome)` | `glGetUniformLocation` |
| `uniforme1f(local, valor)` | `glUniform1f` |
| `uniforme2f(local, x, y)` | `glUniform2f` |
| `uniforme4f(local, x, y, z, w)` | `glUniform4f` |
| `uniforme1i(local, valor)` | `glUniform1i` |
| `habilitarAtributo(indice)` | `glEnableVertexAttribArray` |
| `ponteiroAtributo(indice, tam, tipo, normalizar, passo, dados)` | `glVertexAttribPointer` |
| `desenharVetores(modo, inicio, qtd)` | `glDrawArrays` |
| `lerPixels(x, y, largura, altura, formato, tipo, dados)` | `glReadPixels` |

Constantes: `TESTE_PROFUNDIDADE`, `TRIANGULOS`, `FLUTUANTE`, `RGBA`, `BYTE_SEM_SINAL`.

Ciclo típico de um quadro:

```
flu[6] pontos = { 0.0f, 0.5f, -0.5f, -0.5f, 0.5f, -0.5f };

GL20.visualizacao(0, 0, ctx.largura(), ctx.altura());
GL20.limparCor(0.0, 0.0, 0.0, 1.0);
GL20.limpar(GL20.COR_BUFFER_BIT);
GL20.usarPrograma(programa);

int pos = GL20.localAtributo(programa, "posicao");
GL20.habilitarAtributo(pos);
GL20.ponteiroAtributo(pos, 2, GL20.FLUTUANTE, 0, 0, pontos);
GL20.desenharVetores(GL20.TRIANGULOS, 0, 3);

ctx.trocarBuffers();
```

## 2D e transparência

| Método | Função |
|---|---|
| `funcaoMistura(origem, destino)` | `glBlendFunc` |

Constantes: `MISTURA` (a capacidade a ligar com `habilitar`), `SRC_ALFA` e `UM_MENOS_SRC_ALFA` (os fatores).

```
GL20.habilitar(GL20.MISTURA);
GL20.funcaoMistura(GL20.SRC_ALFA, GL20.UM_MENOS_SRC_ALFA);
```

Com isso, a cor desenhada se mistura com o que já está na tela pelo valor alfa (a quarta componente da cor).

## Texturas

| Método | Função |
|---|---|
| `gerarTextura(qtd, ids)` | `glGenTextures` |
| `apagarTextura(qtd, ids)` | `glDeleteTextures` |
| `ligarTextura(alvo, id)` | `glBindTexture` |
| `unidadeTextura(unidade)` | `glActiveTexture` |
| `paramTextura(alvo, nome, valor)` | `glTexParameteri` |
| `imagem2D(alvo, nivel, formatoInterno, largura, altura, borda, formato, tipo, dados)` | `glTexImage2D` |

Constantes: `TEXTURA_2D`, `TEXTURA0`, `FILTRO_MAG`, `FILTRO_MIN`, `ENVOLTORIO_S`, `ENVOLTORIO_T`, `MAIS_PROXIMO`, `LINEAR`, `BORDA_FIXA`.

```
int[1] ids;
GL20.gerarTextura(1, ids);
GL20.unidadeTextura(GL20.TEXTURA0);
GL20.ligarTextura(GL20.TEXTURA_2D, ids[0]);
GL20.paramTextura(GL20.TEXTURA_2D, GL20.FILTRO_MAG, GL20.LINEAR);
GL20.paramTextura(GL20.TEXTURA_2D, GL20.FILTRO_MIN, GL20.LINEAR);
GL20.paramTextura(GL20.TEXTURA_2D, GL20.ENVOLTORIO_S, GL20.BORDA_FIXA);
GL20.paramTextura(GL20.TEXTURA_2D, GL20.ENVOLTORIO_T, GL20.BORDA_FIXA);
GL20.imagem2D(GL20.TEXTURA_2D, 0, GL20.RGBA, 64, 64, 0, GL20.RGBA, GL20.BYTE_SEM_SINAL, pixels);

// no desenho: o shader lê a unidade 0
GL20.uniforme1i(GL20.localUniforme(programa, "tex"), 0);
```

## Armadilhas

- Só as funções listadas existem. Não há objetos de buffer, matrizes nem uniformes além de `1f`, `2f`, `4f` e `1i`: os dados dos vértices vêm direto da memória, por `ponteiroAtributo`.
- `normalizar` é um `int` (`0` ou `1`), não `bool`.
- Funções de OpenGL não funcionam sem contexto ativo: chame `ContextoEGL.iniciar` antes.
- `lerPixels` com `RGBA` e `BYTE_SEM_SINAL` precisa de `largura * altura * 4` bytes em `dados`.
- Uma textura só fica completa com os filtros definidos: sem `FILTRO_MIN` e `FILTRO_MAG` (e com tamanho que não é potência de 2), o desenho sai preto.
- `uniforme1i` do sampler recebe o número da unidade (`0` para `TEXTURA0`), não o id da textura.
- Nada confere erros: `glGetError` não está declarada aqui.
