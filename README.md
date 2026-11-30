# Tema 19 — Removedor de comentários

Trabalho prático de Linguagens Formais e Autômatos, semestre 2026.2, Prof. Dr. Leonardo Angelo.

O programa lê um arquivo `.c` e usa um autômato finito determinístico com ações de saída para remover e contar comentários. Ele preserva barras de divisão, quebras de linha que encerram `//` e delimitadores de comentário dentro de strings, inclusive quando há aspas escapadas. Comentários `/* ... */` terminam no primeiro `*/` e são removidos por inteiro.

## Integrantes

Nomes completos pendentes de confirmação pelo grupo.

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

## Entrada, saída e testes

- O programa aceita caracteres imprimíveis em UTF-8 e quebras `LF` ou `CRLF`. Tabulação, `CR` isolado e UTF-8 inválido levam ao poço. Strings e blocos abertos no fim do arquivo são rejeitados.
- A saída padrão recebe o código limpo quando a entrada é aceita. A saída de diagnóstico apresenta aceitação ou rejeição, contagem e caminho desde `CODIGO`, com uma transição por símbolo após normalizar `CRLF` para `LF`.
- O código de retorno é `0` para aceitação, `1` para rejeição e `2` para erro de uso ou leitura.
- O script roda 43 casos de uma vez. São cinco obrigatórios e 38 próprios, com 18 aceitações e 20 rejeições entre os próprios. Para cada entrada, o script mostra o esperado, o obtido e se os resultados coincidem.

## Demonstração

1. **2 min** — Explique o problema e compare uma divisão com o início de um comentário.
2. **3 min** — Use o diagrama para seguir `a/**/b` e uma string com uma aspa escapada.
3. **3 min** — Rode `testes/exemplo.c` e uma entrada nova. Mostre o código limpo, o caminho e a contagem.
4. **2 min** — Explique uma alteração na regra. Para aceitar tabulação, inclua `TAB` no alfabeto e classifique-o como `OUTRO`. As ações existentes passam a copiá-lo em código e strings e a descartá-lo em comentários.
