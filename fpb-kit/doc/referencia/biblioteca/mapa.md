# mapa.fpb

`Mapa<K, V>`: tabela de espalhamento de chave `K` para valor `V`. É um modelo (veja a seção Modelos em `diretivas.md`).

```
#incluir "~mapa.fpb"
```

Inclui `mem.fpb` e `texs.fpb`.

## Campos e métodos

| Membro | O que é |
|---|---|
| `int tam` | quantas chaves existem |
| `int cap` | quantas posições a tabela tem (0 se ainda não existe) |
| `nulo reservar(int n)` | pré-aloca espaço para pelo menos `n` chaves sem precisar ficar redimensionando |
| `nulo def(K chave, V valor)` | grava o valor da chave em passada única; cria a chave se não existir |
| `V* obter(K chave)` | o endereço do valor, ou `nulo` se a chave não existe |
| `V obterOu(K chave, V padrao)` | o valor da chave, ou `padrao` se ela não existir |
| `bool tem(K chave)` | `verdade` se a chave existe |
| `bool rm(K chave)` | remove a chave; `falso` se ela não existia |
| `nulo limpar()` | remove tudo, mantendo a memória (zera os estados com `mzerar`) |
| `nulo liberar()` | devolve a memória e volta ao estado inicial (o modo da chave é mantido) |
| `nulo modoTexto()` | para `K = car*`: compara o conteúdo do texto e guarda uma cópia da chave |
| `nulo defFuncoes(nulo* hash, nulo* igual)` | funções próprias de espalhamento e igualdade (veja abaixo) |
| `int proximo(int i)` | primeira posição ocupada a partir de `i`, ou `-1` |
| `K* chaveEm(int i)` | a chave da posição `i` (`nulo` se a posição está livre) |
| `V* valorEm(int i)` | o valor da posição `i` (`nulo` se a posição está livre) |

`iniciar` existe mas não precisa ser chamado: `Mapa<int, int> m;` já começa válido (campos em zero).

## Uso

```
#incluir "~mapa.fpb"
#incluir "~impressao.fpb"

nulo inicio() {
    Mapa<int, int> m;
    m.def(5, 50);
    m.def(7, 70);

    int* p = m.obter(5);
    se(p != nulo) escreverint(p[0]);       // 50
    int v = m.obterOu(9, -1);              // -1 (não existe)
    se(m.tem(7)) m.rm(7);

    int soma = m.obter(5)[0] + 1;           // 51: vale indexar o resultado de obter

    m.liberar();
}
```

## Como a chave é comparada

Há três modos, escolhidos antes do primeiro `def`:

- **Padrão (pelos bytes):** a chave é espalhada e comparada pelos `bytes(K)` bytes dela. Serve para `int`, `longo`, `car`, `bool` e ponteiros (compara o endereço, não o conteúdo).
- **`modoTexto()`:** para `K = car*`. Compara o **conteúdo** do texto (`"ab"` num buffer e `"ab"` em outro são a mesma chave) e o mapa guarda uma cópia da chave, liberada em `rm`, `limpar` e `liberar`. Mudar ou liberar o texto original depois do `def` não afeta o mapa.
- **`defFuncoes(@hash, @igual)`:** para qualquer outro `K`. As duas funções recebem o **endereço** do espaço onde a chave está guardada:

```
longo hash(nulo* chave)             // devolve o espalhamento
longo igual(nulo* a, nulo* b)       // devolve 1 se iguais, 0 se diferentes
```

```
Mapa<car*, int> contagem;
contagem.modoTexto();
contagem.def("ana", 3);
```

## Percorrer

```
por(int i = m.proximo(0); i >= 0; i = m.proximo(i + 1)) {
    int* c = m.chaveEm(i);
    int* v = m.valorEm(i);
    escreverf("%i -> %i\n", c[0], v[0]);
}
```

A ordem não é a de inserção. Não use `def` nem `rm` no meio da volta.

## Como funciona

- Tabela de espalhamento com sondagem linear. A capacidade é uma potência de 2, começa em 8 e dobra quando mais de 3/4 das posições estão em uso. Cada posição tem um estado: vazia, ocupada ou removida.
- `def` faz o cálculo de hash e a sondagem em uma única passada: atualiza no lugar se a chave já existe, ou reutiliza a primeira posição removida encontrada.
- `rm` marca a posição como removida (e reaproveita-a em um `def` seguinte). Posições removidas contam como usadas até a próxima reconstrução da tabela; se houver muitas, `def` reconstrói a tabela sem dobrar.
- O array de chaves tem uma posição a mais, que o mapa usa como espaço de trabalho para guardar a chave procurada (assim `K` não precisa ter endereço). Essa posição nunca guarda uma chave de verdade.
- Chaves e valores são movidos por cópia de bytes ao reconstruir a tabela.

## Armadilhas

- O endereço devolvido por `obter` (e por `chaveEm` e `valorEm`) vale só até o próximo `def`, `rm`, `limpar` ou `liberar`: a tabela pode ser reconstruída.
- Não há destrutor: esquecer `liberar` vaza a tabela (e, no modo texto, as cópias das chaves).
- Escolha o modo antes do primeiro `def`. Trocar de modo com chaves dentro deixa as chaves antigas sendo comparadas do jeito errado.
- No modo padrão, uma chave `car*` compara o **endereço**: use `modoTexto()` para textos.
- No modo padrão, as chaves são comparadas por todos os `bytes(K)` bytes: um espaço com campos que não são sempre iguais (preenchimento com lixo, por exemplo) pode não achar a própria chave. Para isso, use `defFuncoes`.
- Como no `Vetor`, `K` e `V` aceitam no máximo um `*`, e o mapa usa `K*` e `V*` por dentro: só existe um ponteiro duplo na linguagem (`car**`). `Mapa<car*, int>` funciona, mas `Mapa<car*, Nome*>` não. Para guardar ponteiros de espaço, use `V = longo` e converta na leitura.
- `obter` devolve `V*`, e não `V`, para servir também a `V` de espaço por valor: leia com `p[0]`. `obterOu` devolve por valor e serve para tipos simples.
- Copiar um `Mapa` (`b = a`) é cópia rasa: os dois apontam para as mesmas tabelas. Passe `Mapa<K, V>*` a funções.
- Não é seguro entre threads, e não confere falta de memória (como as outras bibliotecas, depende de `malocar`).
