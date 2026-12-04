#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include "automato.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>

namespace {

constexpr int ACEITA = 0;
constexpr int REJEITA = 1;
constexpr int ERRO_DE_USO = 2;

void mostrar_ajuda() {
    constexpr const char* programa = "removedor";
    std::cerr << "Uso:\n"
              << "  " << programa << " <arquivo> [-o <saida>] modo arquivo; grava o codigo limpo em <saida>\n"
              << "                                   (padrao: <nome>_sem_comentarios<extensao>)\n"
              << "  " << programa << " --palavra \"<texto>\"    analisa o texto passado, sem interpretar escapes\n"
              << "  " << programa << " --interativo           le palavras do teclado, uma apos a outra\n";
}

// Relatorio comum aos tres modos: o codigo limpo vai para o stdout e o
// diagnostico vai para o stderr. No terminal, o codigo ganha um rotulo e uma
// quebra de linha no stderr, para nao se misturar com o diagnostico.
void relatar(const lfa::Resultado& resultado, bool terminal) {
    if (resultado.aceita) {
        if (terminal) {
            std::cerr << "Codigo limpo: " << (resultado.codigo.empty() ? "(vazio)" : "");
        }
        std::cout << resultado.codigo << std::flush;
        if (terminal && (resultado.codigo.empty() || resultado.codigo.back() != '\n')) {
            std::cerr << '\n';
        }
    }
    std::cerr << (resultado.aceita ? "Aceita" : "Rejeita") << '\n';
    // Na rejeicao nenhuma saida e gerada; a contagem so diz quantos
    // comentarios ja estavam fechados quando a entrada foi rejeitada.
    std::cerr << "Comentarios removidos: ";
    if (resultado.aceita) {
        std::cerr << resultado.comentarios << '\n';
    } else if (resultado.comentarios == 0) {
        std::cerr << "nenhum (entrada rejeitada)\n";
    } else {
        std::cerr << "nenhum (entrada rejeitada; " << resultado.comentarios << " fechado(s) antes do erro)\n";
    }
    for (const lfa::Comentario& comentario : resultado.removidos) {
        if (comentario.linha_inicial == comentario.linha_final) {
            std::cerr << "  linha " << comentario.linha_inicial;
        } else {
            std::cerr << "  linhas " << comentario.linha_inicial << '-' << comentario.linha_final;
        }
        std::cerr << (comentario.tipo == lfa::TipoComentario::LINHA ? ": comentario de linha\n"
                                                                   : ": comentario de bloco\n");
    }
    std::cerr << "Caminho: " << lfa::rotulo(resultado.caminho.front());
    for (std::size_t i = 1; i < resultado.caminho.size(); ++i) {
        std::cerr << " -> " << lfa::rotulo(resultado.caminho[i]);
    }
    std::cerr << '\n';

    if (resultado.erro == lfa::Erro::SIMBOLO_INVALIDO) {
        std::cerr << "Simbolo fora do alfabeto na posicao " << resultado.posicao_erro << '\n';
    } else if (resultado.erro == lfa::Erro::BLOCO_ABERTO) {
        std::cerr << "Comentario de bloco sem fechamento no fim do arquivo\n";
    } else if (resultado.erro == lfa::Erro::STRING_ABERTA) {
        std::cerr << "String sem fechamento no fim do arquivo\n";
    }
}

// Cada palavra e analisada com um fluxo novo, sem estado compartilhado.
lfa::Resultado analisar_texto(const std::string& texto) {
    std::istringstream entrada(texto);
    return lfa::analisar(entrada);
}

bool ler_arquivo(const char* caminho, std::string& conteudo) {
    std::ifstream arquivo(caminho, std::ios::binary);
    if (!arquivo) {
        std::cerr << "Nao foi possivel abrir o arquivo: " << caminho << '\n';
        return false;
    }
    char bloco[4096];
    while (arquivo.read(bloco, sizeof bloco) || arquivo.gcount() > 0) {
        conteudo.append(bloco, static_cast<std::size_t>(arquivo.gcount()));
    }
    if (arquivo.bad() || !arquivo.eof()) {
        std::cerr << "Falha ao ler o arquivo: " << caminho << '\n';
        return false;
    }
    return true;
}

// Sem -o, a saida fica ao lado da entrada: <nome>_sem_comentarios<extensao>.
std::filesystem::path saida_padrao(const std::filesystem::path& entrada) {
    const std::filesystem::path nome =
        entrada.stem().string() + "_sem_comentarios" + entrada.extension().string();
    return entrada.parent_path() / nome;
}

// Grava exatamente o texto enviado ao stdout, em modo binario.
bool gravar_arquivo(const std::filesystem::path& caminho, const std::string& texto) {
    std::ofstream arquivo(caminho, std::ios::binary);
    arquivo.write(texto.data(), static_cast<std::streamsize>(texto.size()));
    arquivo.close();
    return !arquivo.fail();
}

int modo_arquivo(const char* caminho, const std::filesystem::path& saida) {
    std::string conteudo;
    if (!ler_arquivo(caminho, conteudo)) {
        return ERRO_DE_USO;
    }
    // Assim como o CR do CRLF, o BOM UTF-8 no inicio do arquivo e descartado
    // pelo leitor: nao pertence a Sigma, nao gera transicao e nao conta como
    // posicao. Em qualquer outro ponto, EF BB BF continua sendo U+FEFF.
    constexpr std::string_view BOM = "\xEF\xBB\xBF";
    if (conteudo.compare(0, BOM.size(), BOM) == 0) {
        conteudo.erase(0, BOM.size());
    }
    const lfa::Resultado resultado = analisar_texto(conteudo);
    relatar(resultado, false);
    if (!resultado.aceita) {
        std::cerr << "Arquivo de saida nao gerado: entrada rejeitada\n";
        return REJEITA;
    }
    if (!gravar_arquivo(saida, resultado.codigo)) {
        std::cerr << "Nao foi possivel gravar o arquivo de saida: " << saida.string() << '\n';
        return ERRO_DE_USO;
    }
    std::cerr << "Codigo limpo gravado em: " << saida.string() << '\n';
    return ACEITA;
}

int modo_palavra(const std::string& palavra) {
    const lfa::Resultado resultado = analisar_texto(palavra);
    relatar(resultado, true);
    return resultado.aceita ? ACEITA : REJEITA;
}

// A palavra e formada pelas linhas digitadas ate uma linha vazia, juntadas
// com LF e sem o LF final. Uma linha vazia logo de cara e a palavra vazia.
// ":sair" ou EOF encerram; linhas pendentes ainda sao analisadas.
int modo_interativo() {
    std::cerr << "Modo interativo. Termine cada palavra com uma linha vazia.\n"
              << "Uma linha vazia logo de cara analisa a palavra vazia.\n"
              << "Para sair, digite :sair ou envie EOF (Ctrl+Z e Enter no Windows, Ctrl+D no Linux).\n";

    bool terminou = false;
    while (!terminou) {
        std::string palavra;
        bool tem_linha = false;
        std::cerr << "palavra> ";
        for (std::string linha;;) {
            if (!std::getline(std::cin, linha)) {
                terminou = true;
                break;
            }
            // Um CR antes do LF e parte da quebra de linha, como no leitor.
            if (!linha.empty() && linha.back() == '\r') {
                linha.pop_back();
            }
            if (linha == ":sair") {
                terminou = true;
                break;
            }
            if (linha.empty()) {
                break;
            }
            if (tem_linha) {
                palavra.push_back('\n');
            }
            palavra += linha;
            tem_linha = true;
            std::cerr << "     ...> ";
        }

        if (terminou && !tem_linha) {
            std::cerr << '\n';
            break;
        }
        if (terminou) {
            std::cerr << '\n';
        }
        relatar(analisar_texto(palavra), true);
        std::cerr << "----------------------------------------\n";
    }
    return ACEITA;
}

}  // namespace

int main(int argc, char* argv[]) {
#ifdef _WIN32
    SetConsoleCP(CP_UTF8);
    SetConsoleOutputCP(CP_UTF8);
#endif

    const std::string_view opcao = argc >= 2 ? argv[1] : "";
    if (argc == 2 && opcao == "--interativo") {
        return modo_interativo();
    }
    if (argc == 3 && opcao == "--palavra") {
        return modo_palavra(argv[2]);
    }
    const bool eh_arquivo = !opcao.empty() && opcao.front() != '-';
    if (argc == 2 && eh_arquivo) {
        return modo_arquivo(argv[1], saida_padrao(argv[1]));
    }
    if (argc == 4 && eh_arquivo && std::string_view(argv[2]) == "-o" && argv[3][0] != '\0') {
        return modo_arquivo(argv[1], argv[3]);
    }
    mostrar_ajuda();
    return ERRO_DE_USO;
}
