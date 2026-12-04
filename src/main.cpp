#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif

#include "automato.hpp"
#include "bateria.hpp"
#include "comum.hpp"

#include <filesystem>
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
              << "  " << programa << " --interativo           le palavras do teclado, uma apos a outra\n"
              << "  " << programa << " --testes [pasta]       roda a bateria de testes (padrao: testes)\n";
}

// Diagnostico comum aos tres modos: aceitacao, contagem, lista por linha,
// caminho e, na rejeicao, o motivo.
void relatar(const lfa::Resultado& resultado, std::ostream& saida) {
    saida << (resultado.aceita ? "Aceita" : "Rejeita") << '\n';
    // Na rejeicao nenhuma saida e gerada; a contagem so diz quantos
    // comentarios ja estavam fechados quando a entrada foi rejeitada.
    saida << "Comentarios removidos: ";
    if (resultado.aceita) {
        saida << resultado.comentarios << '\n';
    } else if (resultado.comentarios == 0) {
        saida << "nenhum (entrada rejeitada)\n";
    } else {
        saida << "nenhum (entrada rejeitada; " << resultado.comentarios << " fechado(s) antes do erro)\n";
    }
    lfa::escrever_removidos(saida, resultado.removidos);
    saida << "Caminho: ";
    lfa::escrever_caminho(saida, resultado.caminho);
    saida << '\n';
    if (resultado.erro == lfa::Erro::SIMBOLO_INVALIDO) {
        saida << "Simbolo fora do alfabeto na posicao " << resultado.posicao_erro << '\n';
    } else if (resultado.erro == lfa::Erro::BLOCO_ABERTO) {
        saida << "Comentario de bloco sem fechamento no fim do arquivo\n";
    } else if (resultado.erro == lfa::Erro::STRING_ABERTA) {
        saida << "String sem fechamento no fim do arquivo\n";
    }
}

// Em --palavra e --interativo tudo vai para o stdout, nesta ordem: o
// diagnostico e, se aceita, o codigo limpo entre delimitadores. A linha "---"
// final sempre comeca em uma linha nova, para espacos no fim ficarem visiveis.
void relatar_no_terminal(const lfa::Resultado& resultado) {
    relatar(resultado, std::cout);
    if (resultado.aceita) {
        std::cout << "Codigo limpo:\n---\n" << resultado.codigo << "\n---\n";
    }
    std::cout << std::flush;
}

// Cada palavra e analisada com um fluxo novo, sem estado compartilhado.
lfa::Resultado analisar_texto(const std::string& texto) {
    std::istringstream entrada(texto);
    return lfa::analisar(entrada);
}

int modo_arquivo(const char* caminho, const std::filesystem::path& saida) {
    std::string conteudo;
    if (!lfa::ler_arquivo(caminho, conteudo)) {
        return ERRO_DE_USO;
    }
    const lfa::Resultado resultado = analisar_texto(conteudo);
    // Modo arquivo: o codigo limpo vai para o stdout e o diagnostico, para o stderr.
    std::cout << resultado.codigo << std::flush;
    relatar(resultado, std::cerr);
    if (!resultado.aceita) {
        std::cerr << "Arquivo de saida nao gerado: entrada rejeitada\n";
        return REJEITA;
    }
    if (!lfa::gravar_arquivo(saida, resultado.codigo)) {
        std::cerr << "Nao foi possivel gravar o arquivo de saida: " << saida.generic_string() << '\n';
        return ERRO_DE_USO;
    }
    std::cerr << "Codigo limpo gravado em: " << saida.generic_string() << '\n';
    return ACEITA;
}

int modo_palavra(const std::string& palavra) {
    const lfa::Resultado resultado = analisar_texto(palavra);
    relatar_no_terminal(resultado);
    return resultado.aceita ? ACEITA : REJEITA;
}

// A palavra e formada pelas linhas digitadas ate uma linha vazia, juntadas
// com LF e sem o LF final. Uma linha vazia logo de cara e a palavra vazia.
// ":sair" ou EOF encerram; linhas pendentes ainda sao analisadas.
// Tudo vai para o stdout, que e esvaziado ao fim de cada palavra.
int modo_interativo() {
    std::cout << "Modo interativo. Termine cada palavra com uma linha vazia.\n"
              << "Uma linha vazia logo de cara analisa a palavra vazia.\n"
              << "Para sair, digite :sair ou envie EOF (Ctrl+Z e Enter no Windows, Ctrl+D no Linux).\n";

    bool terminou = false;
    bool inicio_da_entrada = true;
    while (!terminou) {
        std::string palavra;
        bool tem_linha = false;
        std::cout << "palavra> " << std::flush;
        for (std::string linha;;) {
            if (!std::getline(std::cin, linha)) {
                terminou = true;
                break;
            }
            // Mesma regra do modo arquivo: um BOM so e descartado no inicio da
            // entrada padrao (o PowerShell 5.1 o envia antes do texto do pipe).
            if (inicio_da_entrada) {
                lfa::descartar_bom(linha);
                inicio_da_entrada = false;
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
            std::cout << "     ...> " << std::flush;
        }

        if (terminou && !tem_linha) {
            std::cout << '\n' << std::flush;
            break;
        }
        if (terminou) {
            std::cout << '\n';
        }
        relatar_no_terminal(analisar_texto(palavra));
        std::cout << "----------------------------------------\n" << std::flush;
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
    if ((argc == 2 || argc == 3) && opcao == "--testes") {
        return lfa::rodar_bateria(argc == 3 ? argv[2] : "testes");
    }
    const bool eh_arquivo = !opcao.empty() && opcao.front() != '-';
    if (argc == 2 && eh_arquivo) {
        return modo_arquivo(argv[1], lfa::saida_padrao(argv[1]));
    }
    if (argc == 4 && eh_arquivo && std::string_view(argv[2]) == "-o" && argv[3][0] != '\0') {
        return modo_arquivo(argv[1], argv[3]);
    }
    mostrar_ajuda();
    return ERRO_DE_USO;
}
