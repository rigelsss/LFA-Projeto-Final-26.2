#include "comum.hpp"

#include <fstream>
#include <iostream>
#include <string_view>

namespace lfa {

bool ler_arquivo(const std::filesystem::path& caminho, std::string& conteudo) {
    conteudo.clear();
    std::ifstream arquivo(caminho, std::ios::binary);
    if (!arquivo) {
        std::cerr << "Nao foi possivel abrir o arquivo: " << caminho.string() << '\n';
        return false;
    }
    char bloco[4096];
    while (arquivo.read(bloco, sizeof bloco) || arquivo.gcount() > 0) {
        conteudo.append(bloco, static_cast<std::size_t>(arquivo.gcount()));
    }
    if (arquivo.bad() || !arquivo.eof()) {
        std::cerr << "Falha ao ler o arquivo: " << caminho.string() << '\n';
        return false;
    }
    descartar_bom(conteudo);
    return true;
}

// Assim como o CR do CRLF, o BOM UTF-8 no inicio da entrada e descartado pelo
// leitor: nao pertence a Sigma, nao gera transicao e nao conta como posicao.
// Em qualquer outro ponto, EF BB BF continua sendo U+FEFF.
void descartar_bom(std::string& texto) {
    constexpr std::string_view BOM = "\xEF\xBB\xBF";
    if (texto.compare(0, BOM.size(), BOM) == 0) {
        texto.erase(0, BOM.size());
    }
}

bool gravar_arquivo(const std::filesystem::path& caminho, const std::string& texto) {
    std::ofstream arquivo(caminho, std::ios::binary);
    arquivo.write(texto.data(), static_cast<std::streamsize>(texto.size()));
    arquivo.close();
    return !arquivo.fail();
}

std::filesystem::path saida_padrao(const std::filesystem::path& entrada) {
    const std::filesystem::path nome =
        entrada.stem().string() + "_sem_comentarios" + entrada.extension().string();
    return entrada.parent_path() / nome;
}

void escrever_caminho(std::ostream& saida, const std::vector<Estado>& caminho) {
    for (std::size_t i = 0; i < caminho.size(); ++i) {
        saida << (i == 0 ? "" : " -> ") << rotulo(caminho[i]);
    }
}

void escrever_removidos(std::ostream& saida, const std::vector<Comentario>& removidos,
                        const char* recuo) {
    for (const Comentario& comentario : removidos) {
        if (comentario.linha_inicial == comentario.linha_final) {
            saida << recuo << "linha " << comentario.linha_inicial;
        } else {
            saida << recuo << "linhas " << comentario.linha_inicial << '-' << comentario.linha_final;
        }
        saida << (comentario.tipo == TipoComentario::LINHA ? ": comentario de linha\n"
                                                           : ": comentario de bloco\n");
    }
}

}  // namespace lfa
