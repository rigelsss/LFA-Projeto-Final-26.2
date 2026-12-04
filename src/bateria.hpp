#ifndef BATERIA_HPP
#define BATERIA_HPP

#include <filesystem>

namespace lfa {

// Roda a bateria exigida pelo enunciado: 5 casos obrigatórios, 10 próprios
// aceitos, 10 próprios rejeitados e os casos em arquivo de <pasta>/arquivos.
// Retorna 0 se todos passarem e 1 se algum falhar.
int rodar_bateria(const std::filesystem::path& pasta);

}  // namespace lfa

#endif
