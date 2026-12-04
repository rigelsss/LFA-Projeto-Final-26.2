#ifndef AUTOMATO_HPP
#define AUTOMATO_HPP

#include <cstddef>
#include <istream>
#include <string>
#include <vector>

namespace lfa {

enum class Estado { CODIGO, BARRA, LINHA, BLOCO, ASTERISCO, STRING, ESCAPE, POCO };

enum class Erro { NENHUM, SIMBOLO_INVALIDO, BLOCO_ABERTO, STRING_ABERTA };

enum class TipoComentario { LINHA, BLOCO };

struct Comentario {
    std::size_t linha_inicial;
    std::size_t linha_final;
    TipoComentario tipo;
};

struct Resultado {
    std::string codigo;
    std::vector<Estado> caminho;
    // Registro auxiliar de diagnóstico: nunca é consultado por δ.
    std::vector<Comentario> removidos;
    Erro erro;
    std::size_t posicao_erro;
    std::size_t comentarios;
    bool aceita;
};

Resultado analisar(std::istream& entrada);
const char* nome(Estado estado);
// Nome na notação da disciplina, na ordem de Estado: "q0(CODIGO)" a "q7(POCO)".
std::string rotulo(Estado estado);

}  // namespace lfa

#endif
