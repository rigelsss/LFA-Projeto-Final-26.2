# Tema 19 — Removedor de comentários

Trabalho prático de Linguagens Formais e Autômatos (2026.2). O projeto usa um autômato finito determinístico com ações de saída para ler arquivos `.c`.

O programa remove e conta comentários de linha e de bloco, preserva a divisão e copia strings com aspas escapadas. A entrada aceita caracteres imprimíveis em UTF-8 e quebras de linha `LF` ou `CRLF`. Tabulações, `CR` isolado, sequências UTF-8 inválidas, strings abertas e blocos abertos causam rejeição. O [relatório](docs/relatorio.pdf) reúne a definição formal, a tabela e os resultados dos testes. O [diagrama](docs/diagrama.png) mostra as transições por classe de símbolo.

## Compilar, rodar e testar

O programa requer um compilador C++17 (`g++` nos exemplos). O script de testes usa Python 3.10 ou posterior.

No PowerShell, a partir da raiz do repositório:

```powershell
g++ -std=c++17 -Wall -Wextra -Wpedantic src/automato.cpp src/main.cpp -o removedor.exe
.\removedor.exe testes/exemplo.c
python testes/rodar.py .\removedor.exe
```

Em Linux ou macOS:

```sh
g++ -std=c++17 -Wall -Wextra -Wpedantic src/automato.cpp src/main.cpp -o removedor
./removedor testes/exemplo.c
python3 testes/rodar.py ./removedor
```

O código processado é escrito na saída padrão. Aceitação ou rejeição, contagem de comentários e caminho de estados aparecem na saída de diagnóstico. O caminho inicia em `CODIGO` e registra uma transição por símbolo, após normalizar `CRLF` para `LF`. O programa retorna `0` quando aceita, `1` quando rejeita e `2` diante de erro de uso ou leitura. O script compara o resultado, a saída, a contagem e o percurso com o esperado para cada caso.

## Demonstração

1. **2 min** — Explique o problema e compare uma divisão com o início de um comentário.
2. **3 min** — Use o diagrama para seguir `a/**/b` e uma string com uma aspa escapada.
3. **3 min** — Rode `testes/exemplo.c` e uma entrada nova. Mostre o código limpo, o caminho e a contagem.
4. **2 min** — Explique uma alteração na regra. Para aceitar tabulação, inclua `TAB` no alfabeto e classifique-o como `OUTRO`. As ações existentes passam a copiá-lo em código e strings e a descartá-lo em comentários.
