# Tema 19 — Removedor de comentários

Trabalho prático de Linguagens Formais e Autômatos (2026.2). O projeto usa um autômato finito determinístico com ações de saída para ler arquivos `.c`.

O segundo marco remove e conta comentários de linha e de bloco em entradas ASCII imprimíveis com quebras de linha. O programa preserva a divisão e rejeita blocos sem fechamento. Strings e a ampliação para UTF-8 entram no próximo marco. O relatório final será incluído em `docs/relatorio.pdf`.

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

O código processado é escrito na saída padrão. Aceitação ou rejeição, contagem de comentários e caminho de estados aparecem na saída de diagnóstico. O programa retorna `0` quando aceita, `1` quando rejeita e `2` diante de erro de uso ou leitura.
