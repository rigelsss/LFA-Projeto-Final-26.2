#include "bateria.hpp"

#include "automato.hpp"
#include "comum.hpp"

#include <array>
#include <cstdio>
#include <exception>
#include <iostream>
#include <sstream>
#include <string>
#include <string_view>

namespace lfa {
namespace {

using namespace std::string_view_literals;

enum class Grupo { OBRIGATORIO, PROPRIO_ACEITO, PROPRIO_REJEITADO };

constexpr std::array<const char*, 3> NOMES_DE_GRUPO = {"OBRIGATORIO", "PROPRIO ACEITO", "PROPRIO REJEITADO"};

struct Caso {
    Grupo grupo;
    const char* nome;
    std::string_view entrada;
    bool aceita;
    std::string_view saida;
    std::size_t comentarios;
    Estado fim;
};

using G = Grupo;
using E = Estado;

// Os literais usam o sufixo sv para que o tamanho venha do literal, e não de
// strlen. "a\x01" "b" fica separado porque "\x01b" seria um único byte 0x1B.
constexpr Caso CASOS[] = {
    // Palavras obrigatórias, com o texto exato do enunciado.
    {G::OBRIGATORIO, "comentario de linha no fim", "int x = 1; // conta"sv,
     true, "int x = 1; "sv, 1, E::LINHA},
    {G::OBRIGATORIO, "delimitadores de bloco dentro da string",
     R"(a = "/* nao e comentario */"; /* fim */ b = 2;)"sv,
     true, R"(a = "/* nao e comentario */";  b = 2;)"sv, 1, E::CODIGO},
    {G::OBRIGATORIO, "aspas escapadas dentro da string", R"(s = "aspas \" dentro"; // x)"sv,
     true, R"(s = "aspas \" dentro"; )"sv, 1, E::LINHA},
    {G::OBRIGATORIO, "bloco vazio entre identificadores", "a/**/b"sv, true, "ab"sv, 1, E::CODIGO},
    {G::OBRIGATORIO, "divisao e bloco com quebra de linha", "y = a / b; /* um\nbloco */ z = 1;"sv,
     true, "y = a / b;  z = 1;"sv, 1, E::CODIGO},

    // Próprios aceitos: palavra vazia, menores palavras aceitas e bordas.
    {G::PROPRIO_ACEITO, "palavra vazia", ""sv, true, ""sv, 0, E::CODIGO},
    {G::PROPRIO_ACEITO, "barra sozinha e divisao", "/"sv, true, "/"sv, 0, E::BARRA},
    {G::PROPRIO_ACEITO, "menor comentario de linha", "//"sv, true, ""sv, 1, E::LINHA},
    {G::PROPRIO_ACEITO, "menor comentario de bloco", "/**/"sv, true, ""sv, 1, E::CODIGO},
    {G::PROPRIO_ACEITO, "varios asteriscos antes de fechar", "a/***/b"sv, true, "ab"sv, 1, E::CODIGO},
    {G::PROPRIO_ACEITO, "barra invertida escapada na string", R"("\\")"sv,
     true, R"("\\")"sv, 0, E::CODIGO},
    {G::PROPRIO_ACEITO, "divisao seguida de string com delimitador", R"(a/"/*")"sv,
     true, R"(a/"/*")"sv, 0, E::CODIGO},
    {G::PROPRIO_ACEITO, "aspas dentro de bloco", R"(/* " */x)"sv, true, "x"sv, 1, E::CODIGO},
    {G::PROPRIO_ACEITO, "abertura de bloco dentro de comentario de linha", "// /*\nx"sv,
     true, "\nx"sv, 1, E::CODIGO},
    {G::PROPRIO_ACEITO, "tabulacao na indentacao", "\tint x; // tab"sv, true, "\tint x; "sv, 1, E::LINHA},

    // Próprios rejeitados: um símbolo a menos, finais abertos e símbolos fora de Σ.
    {G::PROPRIO_REJEITADO, "bloco sem fechamento", "/*"sv, false, ""sv, 0, E::BLOCO},
    {G::PROPRIO_REJEITADO, "um simbolo a menos que /**/", "/*/"sv, false, ""sv, 0, E::BLOCO},
    {G::PROPRIO_REJEITADO, "asterisco sem a barra final", "/**"sv, false, ""sv, 0, E::ASTERISCO},
    {G::PROPRIO_REJEITADO, "aspas escapadas nao fecham", R"("texto\")"sv, false, ""sv, 0, E::STRING},
    {G::PROPRIO_REJEITADO, "aspas sozinhas", R"(")"sv, false, ""sv, 0, E::STRING},
    {G::PROPRIO_REJEITADO, "escape no fim", R"("\)"sv, false, ""sv, 0, E::ESCAPE},
    {G::PROPRIO_REJEITADO, "delimitador de bloco dentro de string aberta", R"("/* */)"sv,
     false, ""sv, 0, E::STRING},
    {G::PROPRIO_REJEITADO, "segundo bloco aberto (contagem parcial 1)", "/*ok*/ /*"sv,
     false, ""sv, 1, E::BLOCO},
    {G::PROPRIO_REJEITADO, "controle fora do alfabeto", "a\x01" "b"sv, false, ""sv, 0, E::POCO},
    {G::PROPRIO_REJEITADO, "UTF-8 invalido", "\xff"sv, false, ""sv, 0, E::POCO},
};

constexpr std::size_t TOTAL_DE_CASOS = sizeof CASOS / sizeof CASOS[0];

// Casos em arquivo, lidos de <pasta>/arquivos. A saída esperada de cada
// arquivo aceito fica em <pasta>/arquivos/esperado, com o mesmo nome. Na
// rejeição, a contagem é a dos comentários fechados antes do erro.
struct CasoArquivo {
    const char* nome;
    bool aceita;
    std::size_t comentarios;
    Estado fim;
};

constexpr CasoArquivo ARQUIVOS[] = {
    {"programa.c", true, 5, E::CODIGO},
    {"notas.txt", true, 3, E::CODIGO},
    {"bloco_aberto.c", false, 1, E::BLOCO},
};

constexpr std::size_t TOTAL_DE_ARQUIVOS = sizeof ARQUIVOS / sizeof ARQUIVOS[0];

// O que é comparado em cada caso: aceitação, saída, contagem e estado final.
struct Observado {
    bool aceita;
    std::string saida;
    std::size_t comentarios;
    Estado fim;
};

// A mesma comparação vale para todos os casos.
bool iguais(const Observado& esperado, const Observado& obtido) {
    return esperado.aceita == obtido.aceita && esperado.saida == obtido.saida
        && esperado.comentarios == obtido.comentarios && esperado.fim == obtido.fim;
}

// Só formatação de exibição: LF, TAB e bytes fora do ASCII imprimível viram
// escapes. Nada disso passa pelo autômato.
std::string exibir(std::string_view bytes) {
    std::string texto = "\"";
    for (const char c : bytes) {
        const auto byte = static_cast<unsigned char>(c);
        if (c == '\n') {
            texto += "\\n";
        } else if (c == '\t') {
            texto += "\\t";
        } else if (byte < 0x20 || byte > 0x7E) {
            char escape[5];
            std::snprintf(escape, sizeof escape, "\\x%02x", byte);
            texto += escape;
        } else {
            texto += c;
        }
    }
    return texto + '"';
}

// "Aceita | <saida> | 1 comentario(s) | termina em q2". Nos casos, <saida> é o
// texto exibido; nos arquivos, uma descrição do arquivo gravado.
void escrever_observado(std::ostream& saida, const Observado& observado, const std::string& descricao) {
    saida << (observado.aceita ? "Aceita" : "Rejeita") << " | " << descricao << " | "
          << observado.comentarios << " comentario(s) | termina em q"
          << static_cast<int>(observado.fim) << '\n';
}

void escrever_observado(std::ostream& saida, const Observado& observado) {
    escrever_observado(saida, observado, "saida " + exibir(observado.saida));
}

std::string motivo(const Resultado& resultado) {
    switch (resultado.erro) {
        case Erro::SIMBOLO_INVALIDO:
            return "simbolo fora do alfabeto na posicao " + std::to_string(resultado.posicao_erro);
        case Erro::BLOCO_ABERTO:
            return "comentario de bloco aberto no fim da entrada";
        case Erro::STRING_ABERTA:
            return "string aberta no fim da entrada";
        case Erro::NENHUM:
            break;
    }
    return "";
}

// Cada caso usa um fluxo novo; uma exceção vira falha sem interromper a bateria.
bool analisar_isolado(std::string_view entrada, Resultado& resultado, std::string& falha) {
    try {
        std::istringstream fluxo{std::string(entrada)};
        resultado = analisar(fluxo);
        return true;
    } catch (const std::exception& excecao) {
        falha = excecao.what();
    } catch (...) {
        falha = "excecao desconhecida";
    }
    return false;
}

Observado observar(const Resultado& resultado) {
    return {resultado.aceita, resultado.codigo, resultado.comentarios, resultado.caminho.back()};
}

bool rodar_caso(std::size_t numero, const Caso& caso) {
    std::cout << '[' << (numero < 10 ? "0" : "") << numero << '/' << TOTAL_DE_CASOS << "] "
              << NOMES_DE_GRUPO[static_cast<std::size_t>(caso.grupo)] << " - " << caso.nome << '\n'
              << "  entrada : " << exibir(caso.entrada) << '\n';
    const Observado esperado{caso.aceita, std::string(caso.saida), caso.comentarios, caso.fim};
    std::cout << "  esperado: ";
    escrever_observado(std::cout, esperado);

    Resultado resultado;
    std::string falha;
    bool passou = false;
    if (analisar_isolado(caso.entrada, resultado, falha)) {
        const Observado obtido = observar(resultado);
        std::cout << "  obtido  : ";
        escrever_observado(std::cout, obtido);
        if (!resultado.aceita) {
            std::cout << "  motivo  : " << motivo(resultado) << '\n';
        }
        std::cout << "  caminho : ";
        escrever_caminho(std::cout, resultado.caminho);
        std::cout << '\n';
        passou = iguais(esperado, obtido);
    } else {
        std::cout << "  obtido  : excecao: " << falha << '\n';
    }
    std::cout << "  resultado: " << (passou ? "PASSOU" : "FALHOU") << "\n\n";
    return passou;
}

namespace fs = std::filesystem;

// Lê o arquivo como o modo arquivo lê (BOM descartado, CRLF normalizado pelo
// leitor do autômato), grava a saída em <pasta>/saidas e compara com o
// esperado. Como o caminho de um arquivo é longo, mostra só o estado final e a
// lista de comentários por linha.
bool rodar_arquivo(std::size_t numero, const CasoArquivo& caso, const fs::path& pasta) {
    const fs::path entrada = pasta / "arquivos" / caso.nome;
    const fs::path gabarito = pasta / "arquivos" / "esperado" / caso.nome;
    const fs::path gravado = pasta / "saidas" / saida_padrao(caso.nome).filename();
    std::cout << '[' << numero << '/' << TOTAL_DE_ARQUIVOS << "] ARQUIVO - " << caso.nome << '\n'
              << "  entrada : " << entrada.generic_string() << '\n';

    // Remove uma saída de execução anterior, para que "nenhum arquivo gravado"
    // na rejeição seja verificado de fato.
    std::error_code erro;
    fs::remove(gravado, erro);

    Observado esperado{caso.aceita, "", caso.comentarios, caso.fim};
    std::string conteudo;
    if ((caso.aceita && !ler_arquivo(gabarito, esperado.saida)) || !ler_arquivo(entrada, conteudo)) {
        std::cout << "  resultado: FALHOU (arquivo de teste ou saida esperada ausente)\n\n";
        return false;
    }
    std::cout << "  esperado: ";
    escrever_observado(std::cout, esperado,
                       caso.aceita ? "saida igual a " + gabarito.generic_string() : "nenhum arquivo gravado");

    Resultado resultado;
    std::string falha;
    if (!analisar_isolado(conteudo, resultado, falha)) {
        std::cout << "  obtido  : excecao: " << falha << "\n  resultado: FALHOU\n\n";
        return false;
    }
    const Observado obtido = observar(resultado);
    bool gravacao_ok = true;
    std::string descricao = "nenhum arquivo gravado";
    if (resultado.aceita) {
        fs::create_directories(gravado.parent_path(), erro);
        std::string relido;
        gravacao_ok = gravar_arquivo(gravado, resultado.codigo) && ler_arquivo(gravado, relido)
                   && relido == resultado.codigo;
        descricao = "saida gravada em " + gravado.generic_string()
                  + (!gravacao_ok ? " (falha na gravacao)"
                     : obtido.saida == esperado.saida ? " (igual ao esperado)" : " (diferente do esperado)");
    } else if (fs::exists(gravado, erro)) {
        gravacao_ok = false;
        descricao = "arquivo gravado indevidamente em " + gravado.generic_string();
    }
    std::cout << "  obtido  : ";
    escrever_observado(std::cout, obtido, descricao);
    if (!resultado.aceita) {
        std::cout << "  motivo  : " << motivo(resultado) << '\n';
    }
    std::cout << "  comentarios por linha:" << (resultado.removidos.empty() ? " nenhum" : "") << '\n';
    escrever_removidos(std::cout, resultado.removidos, "    ");

    const bool passou = iguais(esperado, obtido) && gravacao_ok;
    std::cout << "  resultado: " << (passou ? "PASSOU" : "FALHOU") << "\n\n";
    return passou;
}

}  // namespace

int rodar_bateria(const std::filesystem::path& pasta) {
    std::cout << "Bateria de testes do removedor de comentarios\n\n"
              << "Casos: 5 obrigatorios, 10 proprios aceitos e 10 proprios rejeitados\n\n";

    std::array<std::size_t, 3> passaram{};
    std::array<std::size_t, 3> totais{};
    for (std::size_t i = 0; i < TOTAL_DE_CASOS; ++i) {
        const auto grupo = static_cast<std::size_t>(CASOS[i].grupo);
        ++totais[grupo];
        passaram[grupo] += rodar_caso(i + 1, CASOS[i]) ? 1 : 0;
    }

    // Sem a pasta de arquivos (executavel rodado fora da raiz), a secao e
    // pulada com um aviso e nao conta como falha.
    std::cout << "Arquivos\n\n";
    const bool tem_arquivos = fs::is_directory(pasta / "arquivos");
    std::size_t arquivos_passaram = 0;
    if (tem_arquivos) {
        for (std::size_t i = 0; i < TOTAL_DE_ARQUIVOS; ++i) {
            arquivos_passaram += rodar_arquivo(i + 1, ARQUIVOS[i], pasta) ? 1 : 0;
        }
    } else {
        std::cout << "AVISO: pasta " << (pasta / "arquivos").generic_string()
                  << " nao encontrada; secao pulada. Rode o programa na raiz do projeto.\n\n";
    }

    const std::size_t total_passou = passaram[0] + passaram[1] + passaram[2];
    std::cout << "Obrigatorios: " << passaram[0] << '/' << totais[0]
              << " | Proprios aceitos: " << passaram[1] << '/' << totais[1]
              << " | Proprios rejeitados: " << passaram[2] << '/' << totais[2]
              << " | Total: " << total_passou << '/' << TOTAL_DE_CASOS << " | Arquivos: ";
    if (tem_arquivos) {
        std::cout << arquivos_passaram << '/' << TOTAL_DE_ARQUIVOS << '\n';
    } else {
        std::cout << "pulados\n";
    }
    const bool tudo_passou = total_passou == TOTAL_DE_CASOS
                          && (!tem_arquivos || arquivos_passaram == TOTAL_DE_ARQUIVOS);
    std::cout << (tudo_passou ? "Todos os testes passaram.\n" : "Algum teste falhou.\n") << std::flush;
    return tudo_passou ? 0 : 1;
}

}  // namespace lfa
