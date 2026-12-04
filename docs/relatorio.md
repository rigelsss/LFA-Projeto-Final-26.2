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

![Figura 1 — Estados e transições agrupadas por classe de símbolo. As ações de saída estão na tabela da seção Definição formal.](diagrama.png){width=75%}

O diagrama original agrupa os símbolos nas seguintes classes: `r` = barra `/`; `t` = asterisco `*`; `a` = aspas duplas; `v` = barra invertida; `n` = LF; `o` = demais símbolos de `Σ`. A transição para `POCO` ocorre com símbolo inválido, partindo de qualquer estado.

### Percursos de exemplo

**Entrada:**

```text
a/**/b
```

**Percurso:**

```text
q0(CODIGO) → q0(CODIGO) → q1(BARRA) → q3(BLOCO) → q4(ASTERISCO) → q0(CODIGO) → q0(CODIGO)
```

A primeira e a última letras são copiadas. A segunda barra fecha o bloco, o que incrementa a contagem para 1. A saída é `ab`.

**Entrada:**

```text
"a\"b"
```

**Percurso:**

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

O script de testes roda o executável para cada entrada e compara aceitação, texto processado, contagem, lista de comentários por linha, caminho, código de saída e o arquivo gravado, que deve ser igual ao texto processado ou não existir na rejeição. Os 47 casos passaram. Nos cinco obrigatórios, as entradas foram aceitas e a contagem foi 1 em cada caso.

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

As 42 entradas próprias somam 22 aceitações e 20 rejeições. A tabela agrupa os casos por tipo de entrada. Nos exemplos, `\r`, `\t` e `\xNN` indicam bytes de controle ou bytes UTF-8 isolados.

| Grupo | Exemplos de entrada | Esperado | Obtido | Casos |
|---|---|---|---|---:|
| Código, barra e divisão | `a/b`, `x/` | Aceita | Aceita | 8 |
| Comentários de linha e de bloco | `a/***/b`, `/*/*/z` | Aceita | Aceita | 5 |
| Strings e escapes | `/"//"`, `"a\\"//x` | Aceita | Aceita | 4 |
| Quebras CRLF | `a\r⏎b`, `a//b\r⏎c` | Aceita | Aceita | 2 |
| Tabulações (TAB) | `x\ty`, `/*\t*/` | Aceita | Aceita | 2 |
| BOM UTF-8 no início | `\xEF\xBB\xBFa/**/b` | Aceita | Aceita | 1 |
| BOM UTF-8 fora do início | `a\xEF\xBB\xBF` | Rejeita | Rejeita | 1 |
| Quebras CR isoladas | `a\rb`, `a\r` | Rejeita | Rejeita | 2 |
| Blocos abertos | `/*/`, `/**` | Rejeita | Rejeita | 3 |
| Strings abertas | `"a`, `"\` | Rejeita | Rejeita | 2 |
| Símbolos fora de Σ (controles, Unicode não atribuído) | `x\x01y`, U+0378 | Rejeita | Rejeita | 7 |
| UTF-8 malformado | `x\xE2\x82`, `\xED\xA0\x80` | Rejeita | Rejeita | 5 |
| **Total** | | 22 aceitas, 20 rejeitadas | 22 aceitas, 20 rejeitadas | **42** |

A lista completa, com entrada, saída e caminho esperados de cada caso, está em `testes/rodar.py`.

## Limitações e decisões

### Decisões de modelagem

- **Comentário de linha no fim do arquivo.** Um comentário `//` pode terminar com LF ou com o fim da entrada. Quando existe, a quebra é preservada na saída. Por isso `LINHA` é um estado de aceitação.
- **Bloco removido por inteiro.** Um comentário de bloco termina no primeiro `*/` e é descartado inteiro, inclusive suas quebras de linha. Não há aninhamento: `/*` dentro de um bloco é apenas conteúdo.
- **Entradas malformadas são rejeitadas.** Uma string ou um bloco abertos no fim da entrada levam à rejeição, e nenhuma saída é escrita. Como nada é removido de fato, o diagnóstico informa `Comentarios removidos: nenhum (entrada rejeitada)`. Se comentários anteriores foram fechados normalmente, a mensagem diz quantos, como `nenhum (entrada rejeitada; 1 fechado(s) antes do erro)`, e a lista por linha mostra esses comentários.
- **TAB no alfabeto.** O enunciado define Σ como caracteres imprimíveis e quebra de linha. Incluímos o TAB porque ele é usado na indentação de praticamente todo arquivo `.c` real, e rejeitá-lo tornaria o programa inútil para o caso de uso do tema. Os demais caracteres de controle continuam fora de Σ.
- **Quebra de linha dentro de string.** O C não permite uma quebra de linha literal dentro de `"..."`. O autômato a aceita e a copia. A decisão mantém o modelo restrito à tarefa do tema, que é distinguir código, string e comentário, e não validar a sintaxe do C.

### Limitações

- **Tokens colados.** O pré-processador real troca cada comentário por um espaço. Aqui o bloco é removido sem deixar nada, como exige o teste obrigatório `a/**/b → ab`. A consequência é que `int/**/x` vira `intx`.
- **Continuação de linha.** Em C, uma barra invertida no fim de um comentário `//` faz o comentário continuar na linha seguinte. O autômato encerra o comentário na primeira quebra.
- **Literais de caractere.** O tema considera apenas strings entre aspas duplas. Por isso `c = '"';` abre uma string que nunca fecha e a entrada é rejeitada. Tratar esse caso exigiria dois estados novos, um para dentro de `'...'` e outro para o escape dentro dele, espelhando `STRING` e `ESCAPE`.
- **Demais etapas do pré-processador.** Diretivas (`#include`, `#define`), trígrafos e a junção de linhas por `\` ficam fora do modelo.
