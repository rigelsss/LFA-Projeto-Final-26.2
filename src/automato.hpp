#ifndef AUTOMATO_HPP
#define AUTOMATO_HPP

#include <cstddef>
#include <istream>
#include <string>
#include <vector>

namespace lfa {

enum class Estado { CODIGO, BARRA, LINHA, BLOCO, ASTERISCO, STRING, ESCAPE, POCO };

enum class Erro { NENHUM, SIMBOLO_INVALIDO, BLOCO_ABERTO, STRING_ABERTA };

struct Resultado {
    std::string codigo;
    std::vector<Estado> caminho;
    Erro erro;
    std::size_t posicao_erro;
    std::size_t comentarios;
    bool aceita;
};

Resultado analisar(std::istream& entrada);
const char* nome(Estado estado);

}  // namespace lfa

#endif
