#include "automato.hpp"

#include <fstream>
#include <iostream>

int main(int argc, char* argv[]) {
    if (argc != 2) {
        std::cerr << "Uso: " << argv[0] << " <arquivo.c>\n";
        return 2;
    }

    std::ifstream entrada(argv[1], std::ios::binary);
    if (!entrada) {
        std::cerr << "Nao foi possivel abrir o arquivo: " << argv[1] << '\n';
        return 2;
    }

    const lfa::Resultado resultado = lfa::analisar(entrada);
    if (entrada.bad() || !entrada.eof()) {
        std::cerr << "Falha ao ler o arquivo: " << argv[1] << '\n';
        return 2;
    }

    if (resultado.aceita) {
        std::cout << resultado.codigo;
    }
    std::cerr << (resultado.aceita ? "Aceita" : "Rejeita") << '\n';
    std::cerr << "Comentarios removidos: " << resultado.comentarios << '\n';
    std::cerr << "Caminho: " << lfa::nome(resultado.caminho.front());
    for (std::size_t i = 1; i < resultado.caminho.size(); ++i) {
        std::cerr << " -> " << lfa::nome(resultado.caminho[i]);
    }
    std::cerr << '\n';

    if (resultado.erro == lfa::Erro::SIMBOLO_INVALIDO) {
        std::cerr << "Simbolo fora do alfabeto deste marco na posicao " << resultado.posicao_erro << '\n';
    } else if (resultado.erro == lfa::Erro::RECURSO_PENDENTE) {
        std::cerr << "Recurso dos proximos marcos na posicao " << resultado.posicao_erro << '\n';
    } else if (resultado.erro == lfa::Erro::BLOCO_ABERTO) {
        std::cerr << "Comentario de bloco sem fechamento no fim do arquivo\n";
    }
    return resultado.aceita ? 0 : 1;
}
