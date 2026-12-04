# Removedor de comentários

**Um transdutor a partir de um AFD em C++17**

**Disciplina:** Linguagens Formais e Autômatos  
**Tema:** 19  
**Professor:** Prof. Dr. Leonardo Angelo  
**Curso:** Ciência da Computação  
**Período:** 2026.2

## Integrantes

* Guilherme Parnaíba Nunes
* Rigel Silva de Souza Sales

## O problema

O programa recebe um arquivo `.c`, apresenta o código sem comentários e informa quantos foram removidos. Quando a entrada é aceita, o código limpo também é gravado em um arquivo de saída, por padrão `<nome>_sem_comentarios<extensao>`, ao lado da entrada. Uma barra pode ser divisão ou o primeiro símbolo de um delimitador. A decisão depende do próximo símbolo e do estado em que a barra apareceu.

| Entrada | Saída | Comentários removidos |
|---|---|---:|
| `a / b` | `a / b` | 0 |
| `a/**/b` | `ab` | 1 |
| `"a//b"` | `"a//b"` | 0 |

O executável tem quatro modos. No modo arquivo (`removedor <arquivo> [-o <saida>]`), o código limpo vai para a saída padrão e para o arquivo gravado, e o diagnóstico vai para a saída de erro. Em `--palavra "<texto>"` e `--interativo`, a palavra vem da linha de comando ou do teclado, e o diagnóstico (aceitação, contagem, comentários por linha e caminho de estados) aparece antes do código limpo. Em `--testes`, o próprio executável roda a bateria descrita nas seções de testes.

## O autômato como transdutor

Um autômato finito determinístico tradicional é um **reconhecedor**. Ao ler uma palavra, ele só responde *sim* ou *não*, conforme termine ou não em um estado final. Formalmente, é a 5-tupla $M = (Q, \Sigma, \delta, q_0, F)$, e sua única "saída" é a decisão de pertinência $w \in L(M)$.

Um **transdutor** acrescenta uma saída ao reconhecedor. Além de decidir se aceita a entrada, ele **transforma** a palavra lida em outra palavra. Na **Máquina de Mealy**, a saída está associada às *transições*. Quando o autômato está no estado $q$ e lê o símbolo $\sigma$, ele vai para $\delta(q, \sigma)$ e emite $\lambda(q, \sigma)$.

No modelo clássico de Mealy, cada transição emite exatamente um símbolo. O removedor de comentários precisa de mais flexibilidade. Ao ler `/`, o autômato ainda não sabe se a barra é divisão ou o início de um comentário. Por isso ele emite a palavra vazia $\varepsilon$ e "guarda" a barra no próprio estado (`BARRA`). Só no símbolo seguinte ele decide: emite `/` junto com o novo símbolo, ou descarta os dois porque um comentário começou. Permitir que cada transição emita uma palavra de $\Gamma^*$, e não apenas um símbolo, e acrescentar uma saída emitida no fim da leitura, dá à máquina o nome de **transdutor sequencial** (ou máquina sequencial generalizada). A ideia continua sendo a de Mealy: a saída é produzida nas transições.

### A entrada inteira é uma única palavra

O contexto do problema atravessa linhas. Um comentário `/* ... */` pode ocupar várias linhas, e o comentário de linha termina justamente na quebra. Por isso o arquivo não é processado linha a linha. Ele é uma única palavra $w \in \Sigma^*$, e a quebra de linha (LF) é um símbolo do alfabeto como qualquer outro. O efeito do LF depende do estado: em `LINHA` ele encerra o comentário e é copiado para a saída, em `BLOCO` é descartado e em `STRING` é copiado.

### Saída e aceitação ao mesmo tempo

A cada símbolo, uma única consulta à tabela devolve o próximo estado e a ação de saída. Ao final da leitura vale o critério clássico do AFD. Se o estado alcançado pertence a $F$, a entrada é **aceita**, a saída final é emitida e o texto acumulado é o código sem comentários. Se a leitura termina fora de $F$, a entrada é **rejeitada** e a saída é descartada, porque a transformação parcial de um programa malformado não tem significado. O contador de comentários é uma variável auxiliar de diagnóstico e nunca é consultado para decidir uma transição. O número da linha e a lista de comentários removidos, com a linha inicial, a linha final e o tipo de cada um, também são registros auxiliares: são apenas escritos durante a leitura e nunca são consultados por $\delta$. Por isso o modelo continua sendo um autômato finito.

## Alfabeto e estados

O alfabeto `Σ` contém os caracteres imprimíveis do Unicode 15.1, mais LF e TAB. Entram letras, marcas, números, pontuação, símbolos e o espaço U+0020. Cada ponto de código válido causa uma transição. O leitor decodifica UTF-8 e normaliza CRLF para LF antes de entregar o símbolo ao autômato. Ele também descarta um BOM UTF-8 (`EF BB BF`) no início do arquivo, que não pertence a Σ e não gera transição. Em qualquer outro ponto, esses bytes formam U+FEFF, que leva ao poço.

CR isolado, demais controles, caracteres não atribuídos e sequências UTF-8 malformadas levam ao estado poço, inclusive quando surgem dentro de comentários ou strings.

### O que cada estado guarda sobre o prefixo lido

| $q_i$ | Sigla | Estado | Significado |
|---|---|---|---|
| `q0` | CO | `CODIGO` | A leitura está fora de strings e comentários e nenhuma barra aguarda decisão. |
| `q1` | BA | `BARRA` | Uma barra fora de string ou comentário foi lida. Ela ainda pode ser divisão ou início de delimitador. |
| `q2` | LI | `LINHA` | O delimitador `//` abriu um comentário. A quebra que o encerra ainda não chegou. |
| `q3` | BL | `BLOCO` | O delimitador `/*` abriu um comentário. O corpo está vazio ou o último símbolo do corpo não é um asterisco. |
| `q4` | AS | `ASTERISCO` | Há um bloco aberto e seu último símbolo é `*`. Uma barra agora fecha o comentário. |
| `q5` | ST | `STRING` | Há aspas duplas abertas. A próxima aspa fecha a string se chegar sem escape pendente. |
| `q6` | ES | `ESCAPE` | O último símbolo foi uma barra invertida de escape dentro da string. O próximo será copiado antes da volta a `STRING`. |
| `q7` | PO | `POCO` | Um símbolo inválido já foi lido. Todo símbolo posterior mantém a rejeição. |

### Como o contexto muda a decisão

Uma barra em `BLOCO` é descartada como conteúdo. A mesma barra em `ASTERISCO` fecha o bloco. Em `STRING`, uma aspa pode fechar a string. Em `ESCAPE`, uma aspa é copiada e a string permanece aberta.

## Definição formal

O transdutor é a 8-tupla

$$T = (Q, \Sigma, \Gamma, \delta, \lambda, q_0, F, \rho)$$

em que $(Q, \Sigma, \delta, q_0, F)$ é o AFD subjacente, responsável pela aceitação, e os demais componentes produzem a saída:

- $\Gamma = \Sigma$ é o alfabeto de saída, porque o código limpo é texto do mesmo alfabeto;
- $\lambda : Q \times \Sigma \to \Gamma^*$ é a função de saída nas transições, dada pelas ações da tabela abaixo: **C** emite $\sigma$, **B** emite $/\sigma$, e **G** e **D** emitem $\varepsilon$;
- $\rho : F \to \Gamma^*$ é a saída final, emitida quando a leitura termina em um estado de aceitação: $\rho(\text{CODIGO}) = \rho(\text{LINHA}) = \varepsilon$ e $\rho(\text{BARRA}) = /$.

O AFD subjacente é:

$$M = (Q, \Sigma, \delta, q_0, F)$$

$Q = \{q_0, \ldots, q_7\}$ contém os oito estados da seção **Alfabeto e estados**, com $q_0$ = `CODIGO`, $q_1$ = `BARRA`, $q_2$ = `LINHA`, $q_3$ = `BLOCO`, $q_4$ = `ASTERISCO`, $q_5$ = `STRING`, $q_6$ = `ESCAPE` e $q_7$ = `POCO`. `Σ` é o alfabeto definido na seção **Alfabeto e estados** e o estado inicial é $q_0$ = `CODIGO`. O conjunto de estados finais é:

$$F = \{\text{CODIGO}, \text{BARRA}, \text{LINHA}\}$$

Cada célula da tabela indica **destino / ação**. A coluna de erro estende o comportamento da implementação a símbolos que não pertencem ao domínio `Q × Σ` de `δ`.

**Por que o poço só recebe símbolos fora de Σ.** A função $\delta$ é total sobre $Q \times \Sigma$: para cada estado e cada classe de símbolo do alfabeto existe uma transição definida, e as seis primeiras colunas da tabela não têm células vazias. Isso decorre do próprio problema. Qualquer caractere imprimível pode aparecer em código, em string ou em comentário, então nenhuma combinação de estado e símbolo válido é um erro para o removedor. Os únicos erros detectáveis com símbolos de $\Sigma$ são estruturais, um bloco ou uma string abertos no fim da entrada, e são tratados pelo critério de aceitação: `BLOCO`, `ASTERISCO`, `STRING` e `ESCAPE` não pertencem a $F$. Assim, `POCO` só é alcançável pela coluna *Inválido*, isto é, por símbolos fora de $\Sigma$. Uma vez nele, $\delta(\text{POCO}, \sigma) = \text{POCO}$ para todo $\sigma$, e como `POCO` $\notin F$ a palavra é rejeitada, qualquer que seja o restante da entrada.

| Estado | `/` | `*` | `"` | `\` | LF | Outro | Inválido |
|---|---|---|---|---|---|---|---|
| `CODIGO` | `BA/G` | `CO/C` | `ST/C` | `CO/C` | `CO/C` | `CO/C` | `PO/D` |
| `BARRA` | `LI/D` | `BL/D` | `ST/B` | `CO/B` | `CO/B` | `CO/B` | `PO/D` |
| `LINHA` | `LI/D` | `LI/D` | `LI/D` | `LI/D` | `CO/C+1` | `LI/D` | `PO/D` |
| `BLOCO` | `BL/D` | `AS/D` | `BL/D` | `BL/D` | `BL/D` | `BL/D` | `PO/D` |
| `ASTERISCO` | `CO/D+1` | `AS/D` | `BL/D` | `BL/D` | `BL/D` | `BL/D` | `PO/D` |
| `STRING` | `ST/C` | `ST/C` | `CO/C` | `ES/C` | `ST/C` | `ST/C` | `PO/D` |
| `ESCAPE` | `ST/C` | `ST/C` | `ST/C` | `ST/C` | `ST/C` | `ST/C` | `PO/D` |
| `POCO` | `PO/D` | `PO/D` | `PO/D` | `PO/D` | `PO/D` | `PO/D` | `PO/D` |

### Ações de saída

- **C** copia o símbolo.
- **G** entra em `BARRA` e deixa a barra pendente.
- **B** emite a barra pendente e copia o símbolo.
- **D** descarta.
- **C+1** copia e conta.
- **D+1** descarta e conta.

O sufixo **+1** apenas incrementa o contador de comentários e não emite nada. A saída de **C+1** é a de **C**, e a de **D+1** é a de **D**.

### Aceitação e ações no fim do arquivo

| Estado final da leitura | Resultado |
|---|---|
| `CODIGO` | Aceita sem ação adicional. |
| `BARRA` | Aceita e emite a barra pendente. |
| `LINHA` | Aceita e conta o comentário sem acrescentar uma quebra. |
| `BLOCO` ou `ASTERISCO` | Rejeita porque o bloco ficou aberto. |
| `STRING` ou `ESCAPE` | Rejeita porque a string ficou aberta. |
| `POCO` | Rejeita porque encontrou um símbolo inválido. |

O fim da entrada não é um símbolo de `Σ`. O programa só escreve o texto acumulado quando termina em um estado de aceitação.

## Diagrama do autômato

Os círculos duplos indicam estados de aceitação. A seta que parte do ponto marca `CODIGO` como estado inicial. A transição para `POCO` com um símbolo inválido vale para todo estado.

![Estados e transições agrupadas por classe de símbolo. As ações de saída estão na tabela da seção Definição formal.](diagrama.png){width=75%}

### Percursos de exemplo

**Entrada `a/**/b`:**

```text
q0(CODIGO) → q0(CODIGO) → q1(BARRA) → q3(BLOCO) → q4(ASTERISCO) → q0(CODIGO) → q0(CODIGO)
```

A primeira e a última letras são copiadas. A segunda barra fecha o bloco, o que incrementa a contagem para 1. A saída é `ab`.

**Entrada `"a\"b"`:**

```text
q0(CODIGO) → q5(STRING) → q5(STRING) → q6(ESCAPE) → q5(STRING) → q5(STRING) → q0(CODIGO)
```

A aspa lida em `ESCAPE` é copiada e mantém a string aberta. A aspa final fecha a string. A saída é igual à entrada e a contagem permanece 0.

## Expressão regular equivalente

Usamos `+` para união, justaposição para concatenação, `*` para repetição e `ε` para a palavra vazia. As letras `r`, `t`, `a`, `v` e `n` representam, respectivamente, barra `/`, asterisco, aspas duplas, barra invertida e LF. Cada classe é a união dos símbolos que contém.

| Classe | Símbolos |
|---|---|
| `C` | `Σ` exceto `r` e `a` |
| `D` | `Σ` exceto `r`, `t` e `a` |
| `U` | `Σ` exceto `a` e `v` |
| `V` | `Σ` exceto `t` |
| `W` | `Σ` exceto `t` e `r` |
| `H` | `Σ` exceto `n` |

A expressão regular apresentada é:

```text
S = a(U + vΣ)*a
B = rt(V + tt*W)*tt*r
L = rrH*n

(C + S + B + L + r(D + S))*(ε + r + rrH*)
```

### Relação com os percursos do AFD

Cada alternativa da primeira estrela parte de `CODIGO` e volta a `CODIGO`. `C` cobre um símbolo comum. `S` cobre uma string completa e `vΣ` corresponde ao percurso pelo estado `ESCAPE`. `B` cobre um bloco. Uma sequência de asteriscos seguida por `W` volta a `BLOCO`. Seguida por `r`, ela fecha o comentário. `L` cobre uma linha encerrada por LF. O termo `r(D + S)` cobre a barra de divisão seguida por um símbolo comum ou por uma string.

A parte final corresponde à aceitação. `ε` termina em `CODIGO`, `r` termina em `BARRA` e `rrH*` termina em `LINHA`. Em todo percurso aceito, podemos dividir a entrada nas voltas a `CODIGO` e no trecho final. Cada trecho tem uma alternativa na expressão. As ações de cópia, descarte e contagem permanecem na tabela do transdutor.

## Testes obrigatórios

A bateria `removedor --testes`, embutida no executável, roda os 25 casos de uma vez: os 5 obrigatórios e os 20 próprios. Cada caso usa um fluxo de entrada novo e passa quando aceitação, saída, contagem de comentários e estado final batem com o esperado. Para cada um, a bateria mostra o esperado, o obtido e o caminho de estados. Os 25 casos passaram. Nos cinco obrigatórios, as entradas foram aceitas e a contagem foi 1 em cada caso.

| Entrada | Saída esperada e obtida | Total |
|---|---|---:|
| `int x = 1; // conta` | `int x = 1;·` | 1 |
| `a/**/b` | `ab` | 1 |
| `y = a / b; /* um⏎bloco */ z = 1;` | `y = a / b; ·z = 1;` | 1 |
| `a = "/* nao e comentario */"; /* fim */ b = 2;` | `a = "/* nao e comentario */"; ·b = 2;` | 1 |
| `s = "aspas \" dentro"; // x` | `s = "aspas \" dentro";·` | 1 |

O ponto médio (`·`) marca um espaço visível na tabela e `⏎` marca a quebra de linha da entrada.

**Fonte do enunciado:** Leonardo Angelo, *Autômatos na prática*, trabalho prático de Linguagens Formais e Autômatos, 2026.2, páginas 1, 2 e 17.

## Testes próprios

Os 20 casos próprios, 10 aceitos e 10 rejeitados, foram escolhidos para as bordas pedidas no enunciado: a palavra vazia (A1), as menores palavras aceitas (A2 a A4), palavras com um símbolo a menos que uma aceita (R2, `/*/` diante de `/**/`, e R3) e símbolos fora do alfabeto (R9 e R10). Na tabela, `⏎` marca LF, `\t` marca TAB e `\xNN` marca um byte. Nos aceitos, o número após a vírgula é a contagem de comentários; nos rejeitados, entre parênteses está o motivo (em R8, o primeiro bloco conta como fechado antes do erro). Todos passaram.

| # | Caso | Entrada | Esperado | Obtido |
|----|-------------------------------------|------------------|--------------------|--------------------|
| A1 | palavra vazia | (vazia) | Aceita, 0 | Aceita, 0 |
| A2 | barra sozinha (divisão) | `/` | Aceita, 0 | Aceita, 0 |
| A3 | menor comentário de linha | `//` | Aceita, 1 | Aceita, 1 |
| A4 | menor comentário de bloco | `/**/` | Aceita, 1 | Aceita, 1 |
| A5 | vários asteriscos antes de fechar | `a/***/b` | Aceita, 1 | Aceita, 1 |
| A6 | barra invertida escapada na string | `"\\"` | Aceita, 0 | Aceita, 0 |
| A7 | divisão seguida de string com `/*` | `a/"/*"` | Aceita, 0 | Aceita, 0 |
| A8 | aspas dentro de bloco | `/* " */x` | Aceita, 1 | Aceita, 1 |
| A9 | `/*` dentro de comentário de linha | `// /*⏎x` | Aceita, 1 | Aceita, 1 |
| A10 | tabulação na indentação | `\tint x; // tab` | Aceita, 1 | Aceita, 1 |
| R1 | bloco sem fechamento | `/*` | Rejeita (bloco) | Rejeita (bloco) |
| R2 | um símbolo a menos que `/**/` | `/*/` | Rejeita (bloco) | Rejeita (bloco) |
| R3 | asterisco sem a barra final | `/**` | Rejeita (bloco) | Rejeita (bloco) |
| R4 | aspas escapadas não fecham | `"texto\"` | Rejeita (string) | Rejeita (string) |
| R5 | aspas sozinhas | `"` | Rejeita (string) | Rejeita (string) |
| R6 | escape no fim | `"\` | Rejeita (string) | Rejeita (string) |
| R7 | `/* */` dentro de string aberta | `"/* */` | Rejeita (string) | Rejeita (string) |
| R8 | segundo bloco aberto | `/*ok*/ /*` | Rejeita (bloco) | Rejeita (bloco) |
| R9 | controle fora do alfabeto | `a\x01b` | Rejeita (símbolo) | Rejeita (símbolo) |
| R10 | UTF-8 inválido | `\xff` | Rejeita (símbolo) | Rejeita (símbolo) |

A bateria também processa três arquivos de `testes/arquivos/` com o mesmo leitor do modo arquivo. `programa.c` (5 comentários, com TAB, `#include`, divisão e strings com `/*`, `//` e `\"`) e `notas.txt` (3 comentários) são aceitos e comparados byte a byte com as saídas esperadas. `bloco_aberto.c` é rejeitado e nenhum arquivo é gravado. O script opcional `testes/rodar.py` complementa a bateria com 47 casos de regressão, que cobrem detalhes de UTF-8, BOM e CRLF e conferem o caminho completo de cada caso. Os 47 passaram.

## Limitações e decisões

### Decisões de modelagem

- **Comentário de linha no fim do arquivo.** `//` termina no LF, que é preservado, ou no fim da entrada; por isso `LINHA` é estado de aceitação.
- **Bloco removido por inteiro.** O bloco termina no primeiro `*/` e sai com suas quebras de linha; não há aninhamento, e `/*` interno é só conteúdo.
- **Entradas malformadas.** String ou bloco abertos no fim levam à rejeição, sem saída; o diagnóstico informa só os comentários fechados antes do erro.
- **Quebra de linha dentro de string.** É aceita e copiada, embora o C a proíba, porque o tema é separar código, string e comentário, não validar o C.
- **TAB no alfabeto.** Entra em Σ porque indenta quase todo arquivo `.c` real; os demais controles continuam fora.

### Limitações

- **Tokens colados.** O bloco some sem deixar espaço, como exige `a/**/b → ab`; o pré-processador real poria um espaço, e `int/**/x` vira `intx`.
- **Continuação de linha.** Uma `\` no fim de um `//` não estende o comentário, como faria em C: ele termina na primeira quebra.
- **Literais de caractere.** Só strings com aspas duplas são tratadas, então `c = '"';` abre uma string que não fecha; tratá-los exigiria dois estados novos.
- **Demais etapas do pré-processador.** Diretivas (`#include`, `#define`), trígrafos e a junção de linhas por `\` ficam fora do modelo.
