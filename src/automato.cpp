#include "automato.hpp"

#include <array>

namespace lfa {
namespace {

enum class Classe { BARRA, ASTERISCO, ASPAS, ESCAPE, QUEBRA, OUTRO, INVALIDO };
enum class Acao {
    COPIAR, GUARDAR, EMITIR_BARRA, EMITIR_BARRA_E_COPIAR,
    DESCARTAR, COPIAR_E_CONTAR, CONTAR, PENDENTE
};

struct Transicao {
    Estado destino;
    Acao acao;
};

using E = Estado;
using A = Acao;

constexpr Estado INICIAL = E::CODIGO;
constexpr std::array ESTADOS = {E::CODIGO, E::BARRA, E::LINHA, E::BLOCO, E::ASTERISCO, E::POCO};
constexpr std::array ALFABETO = {
    Classe::BARRA, Classe::ASTERISCO, Classe::ASPAS, Classe::ESCAPE, Classe::QUEBRA, Classe::OUTRO
};

// Colunas na ordem de ALFABETO, seguidas de INVALIDO. Linhas na ordem de ESTADOS.
constexpr Transicao TRANSICOES[ESTADOS.size()][ALFABETO.size() + 1] = {
    {{E::BARRA, A::GUARDAR}, {E::CODIGO, A::COPIAR}, {E::POCO, A::PENDENTE},
     {E::CODIGO, A::COPIAR}, {E::CODIGO, A::COPIAR}, {E::CODIGO, A::COPIAR}, {E::POCO, A::DESCARTAR}},
    {{E::LINHA, A::DESCARTAR}, {E::BLOCO, A::DESCARTAR}, {E::POCO, A::PENDENTE},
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
    {false, A::DESCARTAR}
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

void executar(Acao acao, char simbolo, Resultado& resultado) {
    if (acao == A::EMITIR_BARRA || acao == A::EMITIR_BARRA_E_COPIAR) {
        resultado.codigo.push_back('/');
    }
    if (acao == A::COPIAR || acao == A::EMITIR_BARRA_E_COPIAR || acao == A::COPIAR_E_CONTAR) {
        resultado.codigo.push_back(simbolo);
    }
    if (acao == A::CONTAR || acao == A::COPIAR_E_CONTAR) {
        ++resultado.comentarios;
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
        executar(acao, simbolo, resultado);
        estado = destino;
        resultado.caminho.push_back(estado);
    }

    const Fim fim = AO_TERMINAR[static_cast<std::size_t>(estado)];
    resultado.aceita = fim.aceita;
    if (fim.aceita) {
        executar(fim.acao, '\0', resultado);
    } else {
        resultado.codigo.clear();
        if (fim.erro != Erro::NENHUM) {
            resultado.erro = fim.erro;
        }
    }
    return resultado;
}

const char* nome(Estado estado) {
    constexpr std::array NOMES = {"CODIGO", "BARRA", "LINHA", "BLOCO", "ASTERISCO", "POCO"};
    return NOMES[static_cast<std::size_t>(estado)];
}

}  // namespace lfa
