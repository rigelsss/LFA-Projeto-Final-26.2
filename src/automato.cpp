#include "automato.hpp"

#include <algorithm>
#include <array>
#include <iterator>
#include <string_view>

namespace lfa {
namespace {

enum class Classe { BARRA, ASTERISCO, ASPAS, ESCAPE, QUEBRA, OUTRO, INVALIDO };
enum class Acao {
    COPIAR, GUARDAR, EMITIR_BARRA, EMITIR_BARRA_E_COPIAR,
    DESCARTAR, COPIAR_E_CONTAR, CONTAR
};

struct Transicao {
    Estado destino;
    Acao acao;
};

using E = Estado;
using A = Acao;

constexpr Estado INICIAL = E::CODIGO;
constexpr std::array ESTADOS = {E::CODIGO, E::BARRA, E::LINHA, E::BLOCO, E::ASTERISCO, E::STRING, E::ESCAPE, E::POCO};
constexpr std::array ALFABETO = {
    Classe::BARRA, Classe::ASTERISCO, Classe::ASPAS, Classe::ESCAPE, Classe::QUEBRA, Classe::OUTRO
};

// Colunas na ordem de ALFABETO, seguidas de INVALIDO. Linhas na ordem de ESTADOS.
constexpr Transicao TRANSICOES[ESTADOS.size()][ALFABETO.size() + 1] = {
    {{E::BARRA, A::GUARDAR}, {E::CODIGO, A::COPIAR}, {E::STRING, A::COPIAR},
     {E::CODIGO, A::COPIAR}, {E::CODIGO, A::COPIAR}, {E::CODIGO, A::COPIAR}, {E::POCO, A::DESCARTAR}},
    {{E::LINHA, A::DESCARTAR}, {E::BLOCO, A::DESCARTAR}, {E::STRING, A::EMITIR_BARRA_E_COPIAR},
     {E::CODIGO, A::EMITIR_BARRA_E_COPIAR}, {E::CODIGO, A::EMITIR_BARRA_E_COPIAR},
     {E::CODIGO, A::EMITIR_BARRA_E_COPIAR}, {E::POCO, A::DESCARTAR}},
    {{E::LINHA, A::DESCARTAR}, {E::LINHA, A::DESCARTAR}, {E::LINHA, A::DESCARTAR},
     {E::LINHA, A::DESCARTAR}, {E::CODIGO, A::COPIAR_E_CONTAR}, {E::LINHA, A::DESCARTAR},
     {E::POCO, A::DESCARTAR}},
    {{E::BLOCO, A::DESCARTAR}, {E::ASTERISCO, A::DESCARTAR}, {E::BLOCO, A::DESCARTAR},
     {E::BLOCO, A::DESCARTAR}, {E::BLOCO, A::DESCARTAR}, {E::BLOCO, A::DESCARTAR},
     {E::POCO, A::DESCARTAR}},
    {{E::CODIGO, A::CONTAR}, {E::ASTERISCO, A::DESCARTAR}, {E::BLOCO, A::DESCARTAR},
     {E::BLOCO, A::DESCARTAR}, {E::BLOCO, A::DESCARTAR}, {E::BLOCO, A::DESCARTAR},
     {E::POCO, A::DESCARTAR}},
    {{E::STRING, A::COPIAR}, {E::STRING, A::COPIAR}, {E::CODIGO, A::COPIAR},
     {E::ESCAPE, A::COPIAR}, {E::STRING, A::COPIAR}, {E::STRING, A::COPIAR}, {E::POCO, A::DESCARTAR}},
    {{E::STRING, A::COPIAR}, {E::STRING, A::COPIAR}, {E::STRING, A::COPIAR},
     {E::STRING, A::COPIAR}, {E::STRING, A::COPIAR}, {E::STRING, A::COPIAR}, {E::POCO, A::DESCARTAR}},
    {{E::POCO, A::DESCARTAR}, {E::POCO, A::DESCARTAR}, {E::POCO, A::DESCARTAR},
     {E::POCO, A::DESCARTAR}, {E::POCO, A::DESCARTAR}, {E::POCO, A::DESCARTAR}, {E::POCO, A::DESCARTAR}}
};

struct Fim {
    bool aceita;
    Acao acao;
    Erro erro = Erro::NENHUM;
};

// A aceitação e a saída final dependem apenas do estado alcançado.
constexpr Fim AO_TERMINAR[ESTADOS.size()] = {
    {true, A::DESCARTAR}, {true, A::EMITIR_BARRA}, {true, A::CONTAR},
    {false, A::DESCARTAR, Erro::BLOCO_ABERTO}, {false, A::DESCARTAR, Erro::BLOCO_ABERTO},
    {false, A::DESCARTAR, Erro::STRING_ABERTA}, {false, A::DESCARTAR, Erro::STRING_ABERTA},
    {false, A::DESCARTAR}
};

struct Simbolo {
    std::array<char, 4> bytes{};
    std::size_t tamanho = 0;
    char32_t valor = 0;
    bool utf8_valido = false;
};

bool ler_simbolo(std::istream& entrada, Simbolo& simbolo) {
    char primeiro;
    if (!entrada.get(primeiro)) {
        return false;
    }
    if (primeiro == '\r' && entrada.peek() == '\n') {
        entrada.get(primeiro);
    }

    simbolo = {};
    simbolo.bytes[simbolo.tamanho++] = primeiro;
    const auto inicial = static_cast<unsigned char>(primeiro);
    if (inicial < 0x80) {
        simbolo.valor = inicial;
        simbolo.utf8_valido = true;
        return true;
    }

    int continuacoes;
    char32_t minimo;
    if (inicial >= 0xC2 && inicial <= 0xDF) {
        continuacoes = 1;
        simbolo.valor = inicial & 0x1F;
        minimo = 0x80;
    } else if (inicial >= 0xE0 && inicial <= 0xEF) {
        continuacoes = 2;
        simbolo.valor = inicial & 0x0F;
        minimo = 0x800;
    } else if (inicial >= 0xF0 && inicial <= 0xF4) {
        continuacoes = 3;
        simbolo.valor = inicial & 0x07;
        minimo = 0x10000;
    } else {
        return true;
    }

    for (int i = 0; i < continuacoes; ++i) {
        const int proximo = entrada.peek();
        if (proximo < 0x80 || proximo > 0xBF) {
            return true;
        }
        entrada.get(simbolo.bytes[simbolo.tamanho++]);
        simbolo.valor = (simbolo.valor << 6) | (proximo & 0x3F);
    }
    simbolo.utf8_valido = simbolo.valor >= minimo && simbolo.valor <= 0x10FFFF
                        && (simbolo.valor < 0xD800 || simbolo.valor > 0xDFFF);
    return true;
}

struct Intervalo {
    char32_t inicio;
    char32_t fim;
};

constexpr Intervalo IMPRIMIVEIS[] = {
#include "unicode_imprimivel.inc"
};

bool imprimivel(char32_t valor) {
    const auto intervalo = std::lower_bound(std::begin(IMPRIMIVEIS), std::end(IMPRIMIVEIS), valor,
        [](const Intervalo& atual, char32_t ponto) { return atual.fim < ponto; });
    return intervalo != std::end(IMPRIMIVEIS) && intervalo->inicio <= valor;
}

// Σ: caracteres imprimíveis do Unicode 15.1, mais LF e TAB. O TAB entra porque
// indenta quase todo arquivo .c real. Os demais controles (CR isolado, VT, FF,
// NUL, DEL) e o UTF-8 malformado ficam fora de Σ e levam ao poço.
Classe classificar(const Simbolo& simbolo) {
    if (!simbolo.utf8_valido) {
        return Classe::INVALIDO;
    }
    switch (simbolo.valor) {
        case '/': return Classe::BARRA;
        case '*': return Classe::ASTERISCO;
        case '"': return Classe::ASPAS;
        case '\\': return Classe::ESCAPE;
        case '\n': return Classe::QUEBRA;
        case '\t': return Classe::OUTRO;
        default:
            return imprimivel(simbolo.valor) ? Classe::OUTRO : Classe::INVALIDO;
    }
}

bool conta(Acao acao) {
    return acao == A::CONTAR || acao == A::COPIAR_E_CONTAR;
}

void executar(Acao acao, std::string_view simbolo, Resultado& resultado) {
    if (acao == A::EMITIR_BARRA || acao == A::EMITIR_BARRA_E_COPIAR) {
        resultado.codigo.push_back('/');
    }
    if (acao == A::COPIAR || acao == A::EMITIR_BARRA_E_COPIAR || acao == A::COPIAR_E_CONTAR) {
        resultado.codigo.append(simbolo);
    }
    if (conta(acao)) {
        ++resultado.comentarios;
    }
}

}  // namespace

Resultado analisar(std::istream& entrada) {
    Resultado resultado{};
    Estado estado = INICIAL;
    resultado.caminho.push_back(estado);

    // Registros auxiliares de diagnóstico: o número da linha e a linha em que
    // o comentário atual começou. Eles só são escritos e nunca são consultados
    // para decidir uma transição; δ depende apenas do estado e da classe.
    std::size_t linha = 1;
    std::size_t inicio_comentario = 0;
    const auto registrar = [&](Estado origem) {
        const TipoComentario tipo = origem == E::LINHA ? TipoComentario::LINHA : TipoComentario::BLOCO;
        resultado.removidos.push_back({inicio_comentario, linha, tipo});
    };

    Simbolo simbolo;
    std::size_t posicao = 0;
    while (ler_simbolo(entrada, simbolo)) {
        ++posicao;

        const Classe classe = classificar(simbolo);
        const auto& [destino, acao] = TRANSICOES[static_cast<std::size_t>(estado)]
                                                 [static_cast<std::size_t>(classe)];
        if (estado != E::POCO && destino == E::POCO) {
            resultado.erro = Erro::SIMBOLO_INVALIDO;
            resultado.posicao_erro = posicao;
        }
        if (estado == E::BARRA && (destino == E::LINHA || destino == E::BLOCO)) {
            inicio_comentario = linha;
        }
        executar(acao, std::string_view(simbolo.bytes.data(), simbolo.tamanho), resultado);
        // O LF que fecha um comentário de linha ainda pertence à linha dele,
        // por isso o registro vem antes de avançar o contador de linha.
        if (conta(acao)) {
            registrar(estado);
        }
        if (classe == Classe::QUEBRA) {
            ++linha;
        }
        estado = destino;
        resultado.caminho.push_back(estado);
    }

    const Fim fim = AO_TERMINAR[static_cast<std::size_t>(estado)];
    resultado.aceita = fim.aceita;
    if (fim.aceita) {
        executar(fim.acao, {}, resultado);
        if (conta(fim.acao)) {
            registrar(estado);
        }
    } else {
        resultado.codigo.clear();
        if (fim.erro != Erro::NENHUM) {
            resultado.erro = fim.erro;
        }
    }
    return resultado;
}

const char* nome(Estado estado) {
    constexpr std::array NOMES = {"CODIGO", "BARRA", "LINHA", "BLOCO", "ASTERISCO", "STRING", "ESCAPE", "POCO"};
    return NOMES[static_cast<std::size_t>(estado)];
}

std::string rotulo(Estado estado) {
    return 'q' + std::to_string(static_cast<std::size_t>(estado)) + '(' + nome(estado) + ')';
}

}  // namespace lfa
