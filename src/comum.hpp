#ifndef COMUM_HPP
#define COMUM_HPP

#include "automato.hpp"

#include <filesystem>
#include <ostream>
#include <string>
#include <vector>

// Rotinas de arquivo e de exibição compartilhadas pela interface (main.cpp) e
// pela bateria de testes (bateria.cpp). Nenhuma delas participa do
// reconhecimento: δ continua só em automato.cpp.
namespace lfa {

// Lê o arquivo inteiro em modo binário e descarta um BOM UTF-8 no início.
// Em caso de erro, escreve a mensagem no stderr e retorna false.
bool ler_arquivo(const std::filesystem::path& caminho, std::string& conteudo);
// Remove um BOM UTF-8 (EF BB BF) se ele estiver no início do texto.
void descartar_bom(std::string& texto);
// Grava exatamente o texto recebido, em modo binário.
bool gravar_arquivo(const std::filesystem::path& caminho, const std::string& texto);
// <pasta>/<nome>_sem_comentarios<extensao>, ao lado da entrada.
std::filesystem::path saida_padrao(const std::filesystem::path& entrada);

// "q0(CODIGO) -> q1(BARRA) -> ...", sem quebra de linha no fim.
void escrever_caminho(std::ostream& saida, const std::vector<Estado>& caminho);
// Uma linha por comentário, após o recuo: "  linha 3: comentario de linha".
void escrever_removidos(std::ostream& saida, const std::vector<Comentario>& removidos,
                        const char* recuo = "  ");

}  // namespace lfa

#endif
