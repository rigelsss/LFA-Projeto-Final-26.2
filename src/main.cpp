#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include "automato.hpp"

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
              << "  " << programa << " <arquivo>              modo arquivo\n"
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
    std::cerr << "Comentarios removidos: " << resultado.comentarios << '\n';
    std::cerr << "Caminho: " << lfa::nome(resultado.caminho.front());
    for (std::size_t i = 1; i < resultado.caminho.size(); ++i) {
        std::cerr << " -> " << lfa::nome(resultado.caminho[i]);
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

int modo_arquivo(const char* caminho) {
    std::string conteudo;
    if (!ler_arquivo(caminho, conteudo)) {
        return ERRO_DE_USO;
    }
    const lfa::Resultado resultado = analisar_texto(conteudo);
    relatar(resultado, false);
    return resultado.aceita ? ACEITA : REJEITA;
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
    if (argc == 2 && !opcao.empty() && opcao.front() != '-') {
        return modo_arquivo(argv[1]);
    }
    mostrar_ajuda();
    return ERRO_DE_USO;
}
