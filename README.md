# Tema 19 — Removedor de comentários

Trabalho prático de Linguagens Formais e Autômatos (2026.2). O projeto usa um autômato finito determinístico com ações de saída para ler arquivos `.c`.

O primeiro marco cobre texto ASCII imprimível, quebras de linha, divisão e caracteres inválidos. Comentários, strings e a ampliação para UTF-8 entram nos próximos marcos. O [rascunho do relatório](docs/relatorio.md) descreve o modelo completo e identifica o recorte que já pode ser executado.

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
