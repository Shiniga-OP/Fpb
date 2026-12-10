# caminho.fpb

A classe `Caminho`: operações sobre o **texto** de um caminho de arquivo. Não abre nem confere nada no disco (para isso, veja `arquivos.md`).

```
#incluir "~caminho.fpb"
```

Inclui `arquivos.fpb` (para usar `Arquivo.separador`) e `acumulador.fpb`. Os métodos são `estatico`: chame por `Caminho.metodo(...)`.

## Métodos

| Método | O que faz |
|---|---|
| `estatico Acumulador* Caminho.pasta(car* caminho)` | a pasta do caminho, num `Acumulador` novo |
| `estatico nulo Caminho.addNomeBase(Acumulador* destino, car* caminho)` | acrescenta a `destino` o nome do arquivo, sem a pasta e sem a última extensão |

```
Acumulador* p = Caminho.pasta("a/b/c.fpb");   // "a/b"
escreverl(p.texto());
apagar p;

Acumulador saida;
Caminho.addNomeBase(@saida, "a/b/c.fpb");     // saida vira "c"
saida.add_tex(".s");                          // "c.s"
```

- `pasta`: `"a/b/c.fpb"` dá `"a/b"`; sem pasta (`"c.fpb"`) dá `"."`; arquivo na raiz (`"/c.fpb"`) dá `"/"`.
- `addNomeBase`: só tira a **última** extensão (`"a.tar.gz"` dá `"a.tar"`). Um ponto no começo do nome não conta: `".bashrc"` continua `".bashrc"`.

## Armadilhas

- `pasta` devolve um `Acumulador*` alocado com `novo`: libere com `apagar`.
- `addNomeBase` não confere se `destino` é nulo.
- Um caminho terminado em separador (`"a/b/"`) tem nome vazio: `pasta` dá `"a/b"` e `addNomeBase` não acrescenta nada.
- Só reconhece `Arquivo.separador` (`/` em Linux; `\` em Windows): não trata os dois ao mesmo tempo.
- Não normaliza: `"a//b"`, `"./a"` e `"../a"` são tratados como texto comum.
