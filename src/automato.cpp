#include "automato.hpp"

#include <array>

namespace lfa {
namespace {

enum class Classe { BARRA, ASTERISCO, ASPAS, ESCAPE, QUEBRA, OUTRO, INVALIDO };
enum class Acao { COPIAR, GUARDAR, EMITIR_BARRA, EMITIR_BARRA_E_COPIAR, DESCARTAR, PENDENTE };

struct Transicao {
    Estado destino;
    Acao acao;
};

using E = Estado;
using A = Acao;

constexpr Estado INICIAL = E::CODIGO;
constexpr std::array ESTADOS = {E::CODIGO, E::BARRA, E::POCO};
constexpr std::array ALFABETO = {
    Classe::BARRA, Classe::ASTERISCO, Classe::ASPAS, Classe::ESCAPE, Classe::QUEBRA, Classe::OUTRO
};

// Colunas na ordem de ALFABETO, seguidas de INVALIDO. Linhas na ordem de ESTADOS.
constexpr Transicao TRANSICOES[ESTADOS.size()][ALFABETO.size() + 1] = {
    {{E::BARRA, A::GUARDAR}, {E::CODIGO, A::COPIAR}, {E::POCO, A::PENDENTE},
     {E::CODIGO, A::COPIAR}, {E::CODIGO, A::COPIAR}, {E::CODIGO, A::COPIAR}, {E::POCO, A::DESCARTAR}},
    {{E::POCO, A::PENDENTE}, {E::POCO, A::PENDENTE}, {E::POCO, A::PENDENTE},
     {E::CODIGO, A::EMITIR_BARRA_E_COPIAR}, {E::CODIGO, A::EMITIR_BARRA_E_COPIAR},
     {E::CODIGO, A::EMITIR_BARRA_E_COPIAR}, {E::POCO, A::DESCARTAR}},
    {{E::POCO, A::DESCARTAR}, {E::POCO, A::DESCARTAR}, {E::POCO, A::DESCARTAR},
     {E::POCO, A::DESCARTAR}, {E::POCO, A::DESCARTAR}, {E::POCO, A::DESCARTAR}, {E::POCO, A::DESCARTAR}}
};

struct Fim {
    bool aceita;
    Acao acao;
};

// A aceitação e a saída final dependem apenas do estado alcançado.
constexpr Fim AO_TERMINAR[ESTADOS.size()] = {
    {true, A::DESCARTAR}, {true, A::EMITIR_BARRA}, {false, A::DESCARTAR}
};

Classe classificar(unsigned char simbolo) {
    switch (simbolo) {
        case '/': return Classe::BARRA;
        case '*': return Classe::ASTERISCO;
        case '"': return Classe::ASPAS;
        case '\\': return Classe::ESCAPE;
        case '\n': return Classe::QUEBRA;
        default:
            return simbolo >= 0x20 && simbolo <= 0x7E ? Classe::OUTRO : Classe::INVALIDO;
    }
}

void emitir(Acao acao, char simbolo, std::string& saida) {
    if (acao == A::EMITIR_BARRA || acao == A::EMITIR_BARRA_E_COPIAR) {
        saida.push_back('/');
    }
    if (acao == A::COPIAR || acao == A::EMITIR_BARRA_E_COPIAR) {
        saida.push_back(simbolo);
    }
}

}  // namespace

Resultado analisar(std::istream& entrada) {
    Resultado resultado{};
    Estado estado = INICIAL;
    resultado.caminho.push_back(estado);

    char simbolo;
    std::size_t posicao = 0;
    while (entrada.get(simbolo)) {
        if (simbolo == '\r' && entrada.peek() == '\n') {
            entrada.get(simbolo);
        }
        ++posicao;

        const Classe classe = classificar(static_cast<unsigned char>(simbolo));
        const auto& [destino, acao] = TRANSICOES[static_cast<std::size_t>(estado)]
                                                 [static_cast<std::size_t>(classe)];
        if (estado != E::POCO && destino == E::POCO) {
            resultado.erro = acao == A::PENDENTE ? Erro::RECURSO_PENDENTE : Erro::SIMBOLO_INVALIDO;
            resultado.posicao_erro = posicao;
        }
        emitir(acao, simbolo, resultado.codigo);
        estado = destino;
        resultado.caminho.push_back(estado);
    }

    const Fim fim = AO_TERMINAR[static_cast<std::size_t>(estado)];
    resultado.aceita = fim.aceita;
    if (fim.aceita) {
        emitir(fim.acao, '\0', resultado.codigo);
    } else {
        resultado.codigo.clear();
    }
    return resultado;
}

const char* nome(Estado estado) {
    constexpr std::array NOMES = {"CODIGO", "BARRA", "POCO"};
    return NOMES[static_cast<std::size_t>(estado)];
}

}  // namespace lfa
