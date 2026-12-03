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
| [`testes/`](testes/) | Arquivo `.c` de exemplo e script com todas as entradas de teste. |
| [`docs/relatorio.pdf`](docs/relatorio.pdf) | Modelagem, definição formal, expressão regular equivalente e resultados. |
| [`docs/diagrama.png`](docs/diagrama.png) | Diagrama dos estados e das transições. |

## Compilar, rodar e testar

Use um compilador C++17 (`g++` nos exemplos) e Python 3.10 ou posterior para os testes. Execute os comandos na raiz da pasta que contém este README.

### Windows PowerShell

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic src/automato.cpp src/main.cpp -o removedor.exe
.\removedor.exe testes/exemplo.c
python testes/rodar.py .\removedor.exe
```

### Linux ou macOS

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic src/automato.cpp src/main.cpp -o removedor
./removedor testes/exemplo.c
python3 testes/rodar.py ./removedor
```

O exemplo preserva a expressão `12 / 3` e informa `Comentarios removidos: 2`. Para testar outro arquivo, passe seu caminho no lugar de `testes/exemplo.c`. Use aspas em caminhos com espaços.

## Teste ao vivo

Além do modo arquivo, o programa analisa palavras digitadas no terminal. Sem argumentos, ou com argumentos inválidos, ele mostra a ajuda e retorna `2`.

```
removedor <arquivo>              modo arquivo
removedor --palavra "<texto>"    analisa o texto passado, sem interpretar escapes
removedor --interativo           le palavras do teclado, uma apos a outra
```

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

## Entrada, saída e testes

- O programa aceita caracteres imprimíveis em UTF-8 e quebras `LF` ou `CRLF`. Tabulação, `CR` isolado e UTF-8 inválido levam ao poço. Strings e blocos abertos no fim do arquivo são rejeitados.
- A saída padrão recebe o código limpo quando a entrada é aceita. A saída de diagnóstico apresenta aceitação ou rejeição, contagem e caminho desde `CODIGO`, com uma transição por símbolo após normalizar `CRLF` para `LF`.
- O código de retorno é `0` para aceitação, `1` para rejeição e `2` para erro de uso ou leitura.
- O script roda 43 casos de uma vez. São cinco obrigatórios e 38 próprios, com 18 aceitações e 20 rejeições entre os próprios. Para cada entrada, o script mostra o esperado, o obtido e se os resultados coincidem.

