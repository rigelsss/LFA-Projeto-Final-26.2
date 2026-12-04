# Tema 19 — Removedor de comentários

Trabalho prático de Linguagens Formais e Autômatos, semestre 2026.2, Prof. Dr. Leonardo Angelo.

O programa lê um arquivo `.c` e usa um autômato finito determinístico com ações de saída para remover e contar comentários. Ele preserva barras de divisão, quebras de linha que encerram `//` e delimitadores de comentário dentro de strings, inclusive quando há aspas escapadas. Comentários `/* ... */` terminam no primeiro `*/` e são removidos por inteiro.

## Integrantes

- Guilherme Parnaíba Nunes
- Rigel Silva de Souza Sales

## Arquivos da entrega

| Caminho | Conteúdo |
| --- | --- |
| [`src/`](src/) | Código C++17, com a tabela de transições e o leitor UTF-8. |
| [`testes/exemplo.c`](testes/exemplo.c) | Arquivo `.c` de exemplo para o modo arquivo. |
| [`testes/arquivos/`](testes/arquivos/) | Casos em arquivo da bateria `--testes` (`.c` e `.txt`), com as saídas esperadas em `esperado/`. |
| [`testes/rodar.py`](testes/rodar.py) | Bateria estendida opcional, com 47 casos de regressão. |
| [`docs/relatorio.pdf`](docs/relatorio.pdf) | Modelagem, definição formal, expressão regular equivalente e resultados. |
| [`docs/diagrama.png`](docs/diagrama.png) | Diagrama dos estados e das transições. |

## Compilar, rodar e testar

Use um compilador C++17 (`g++` nos exemplos). O Python 3.8 ou posterior é opcional: só a bateria estendida `testes/rodar.py` precisa dele. Execute os comandos na raiz da pasta que contém este README.

### Windows PowerShell

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic src/*.cpp -o removedor.exe
.\removedor.exe testes/exemplo.c
.\removedor.exe --testes
```

### Linux ou macOS

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic src/*.cpp -o removedor
./removedor testes/exemplo.c
./removedor --testes
```

O exemplo preserva a expressão `12 / 3`, informa `Comentarios removidos: 2` e grava o código limpo em `testes/exemplo_sem_comentarios.c`. Para testar outro arquivo, `.c` ou `.txt`, passe seu caminho no lugar de `testes/exemplo.c`. Use aspas em caminhos com espaços.

No modo arquivo, o código limpo também é gravado em disco, só quando a entrada é aceita e com o mesmo conteúdo enviado à saída padrão. Sem `-o`, o arquivo fica ao lado da entrada, com o nome `<nome>_sem_comentarios<extensao>` (`notas.txt` vira `notas_sem_comentarios.txt`). Com `-o`, o caminho é escolhido por você:

```sh
./removedor testes/exemplo.c -o testes/exemplo_limpo_sem_comentarios.c
```

Se a entrada for rejeitada, nenhum arquivo é gravado e o diagnóstico informa `Arquivo de saida nao gerado: entrada rejeitada`. Os arquivos `*_sem_comentarios.*` estão no `.gitignore`; por isso o exemplo de `-o` usa um nome que termina assim.

## Testes

### Bateria principal: `--testes`

Execute na raiz do projeto, depois de compilar:

```powershell
.\removedor.exe --testes
```

```sh
./removedor --testes
```

A bateria roda só com o executável, sem Python. Para cada caso, ela mostra a entrada, o esperado, o obtido, o caminho de estados e `PASSOU` ou `FALHOU`. São três grupos:

- as 5 palavras obrigatórias do enunciado;
- 10 palavras próprias aceitas e 10 rejeitadas, escolhidas nas bordas: palavra vazia, menores palavras aceitas, um símbolo a menos que `/**/`, strings e blocos abertos e símbolos fora do alfabeto;
- 3 arquivos de `testes/arquivos/`: `programa.c` e `notas.txt`, aceitos, e `bloco_aberto.c`, rejeitado.

Um caso passa quando aceitação, saída, número de comentários e estado final batem com o esperado. Os arquivos são lidos como no modo arquivo. O código limpo de cada um é gravado em `testes/saidas/<nome>_sem_comentarios<extensao>` e comparado com a saída esperada de mesmo nome em `testes/arquivos/esperado/`. No arquivo rejeitado, a bateria confere que nada foi gravado. A pasta `testes/saidas/` está no `.gitignore`. No fim aparece o resumo:

```
Obrigatorios: 5/5 | Proprios aceitos: 10/10 | Proprios rejeitados: 10/10 | Total: 25/25 | Arquivos: 3/3
```

O código de retorno é `0` se tudo passar e `1` se algum caso falhar. Fora da raiz, a pasta `testes/arquivos` não é encontrada: a seção de arquivos é pulada com um aviso, sem falhar os demais casos. Para usar outra pasta de testes, passe `--testes <pasta>`.

### Bateria estendida (opcional, Python 3.8+)

```powershell
python testes/rodar.py .\removedor.exe
```

```sh
python3 testes/rodar.py ./removedor
```

O `rodar.py` complementa a bateria principal com 47 casos de regressão: os cinco obrigatórios e 42 próprios, com 22 aceitações e 20 rejeições. Ele cobre detalhes de UTF-8 (caracteres de vários bytes, sequências truncadas, representações longas, substitutos), BOM, `CR` isolado e `CRLF`, e confere o caminho completo de cada caso. Cada execução usa o modo arquivo com `-o` em uma pasta temporária e confere que o arquivo gravado é igual à saída padrão, ou que nada foi gravado na rejeição. Para cada entrada, o script mostra o esperado, o obtido e se os resultados coincidem.

## Teste ao vivo

Além do modo arquivo, o programa analisa palavras digitadas no terminal. Sem argumentos, ou com argumentos inválidos, ele mostra a ajuda e retorna `2`.

```
removedor <arquivo> [-o <saida>] modo arquivo; grava o codigo limpo em <saida>
removedor --palavra "<texto>"    analisa o texto passado, sem interpretar escapes
removedor --interativo           le palavras do teclado, uma apos a outra
removedor --testes [pasta]       roda a bateria de testes (padrao: testes)
```

Em `--palavra` e `--interativo`, tudo vai para a saída padrão, nesta ordem: aceitação, contagem, comentários por linha, caminho e, só se a palavra for aceita, o código limpo entre duas linhas `---`, para que espaços no fim fiquem visíveis.

Em `--palavra`, o texto é analisado exatamente como chega: `\n`, `\"` e `\\` continuam sendo dois caracteres. No Linux ou macOS, aspas simples evitam que o shell mexa no texto:

```sh
./removedor --palavra 'a/**/b'
./removedor --palavra 's = "aspas \" dentro"; // x'
```

Em `--interativo`, o programa mostra `palavra> ` e junta as linhas digitadas até uma linha vazia, com `LF` entre elas. Assim dá para digitar palavras com quebra de linha. Uma linha vazia logo de cara analisa a palavra vazia. `:sair` ou EOF (`Ctrl+Z` e Enter no Windows, `Ctrl+D` no Linux) encerra. Cada palavra é analisada de forma independente, e o código de retorno do modo interativo é sempre `0`.

```powershell
.\removedor.exe --interativo
```

No Windows, o recomendado é o `--interativo`: no Windows PowerShell 5.1, aspas duplas dentro do argumento de `--palavra` são removidas ao chamar um `.exe`, e o teste com `\"` deixa de ser o que foi digitado. O programa configura o console para UTF-8, mas entradas só com ASCII são as mais seguras no modo interativo, porque nem todo console entrega acentos em UTF-8.

## Entrada e saída

- O programa aceita caracteres imprimíveis em UTF-8, tabulação e quebras `LF` ou `CRLF`. Um BOM UTF-8 no início do arquivo é descartado pelo leitor, como o `CR` do `CRLF`, e não conta como símbolo. Em `--interativo` vale a mesma regra: um BOM no início da entrada padrão, como o que o Windows PowerShell 5.1 põe antes do texto enviado por pipe (`"a/**/b" | .\removedor.exe --interativo`), é descartado; nas palavras seguintes, não. Os demais controles, `CR` isolado e UTF-8 inválido levam ao poço. Strings e blocos abertos no fim do arquivo são rejeitados.
- No modo arquivo, a saída padrão recebe o código limpo quando a entrada é aceita. A saída de diagnóstico apresenta aceitação ou rejeição, contagem, a lista dos comentários removidos com a linha e o tipo de cada um e o caminho desde `q0(CODIGO)`, com os estados numerados de `q0` a `q7` (por exemplo, `q0(CODIGO) -> q1(BARRA) -> q3(BLOCO)`), com uma transição por símbolo após normalizar `CRLF` para `LF`.
- O código de retorno é `0` para aceitação, `1` para rejeição e `2` para erro de uso ou leitura. Em `--testes`, é `0` quando todos os casos passam e `1` quando algum falha.

