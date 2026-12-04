import argparse
import subprocess
import tempfile
from pathlib import Path
from typing import NamedTuple, Optional, Union

# Compativel com Python 3.8 ou posterior: sem "int | str", "list[int]" ou "match".


class Caso(NamedTuple):
    nome: str
    entrada: bytes
    saida: bytes
    caminho: str
    erro: Optional[Union[int, str]] = None
    comentarios: int = 0
    # Comentarios listados no diagnostico, no formato compacto "L2 B3-4":
    # tipo (L = linha, B = bloco) seguido da linha ou do intervalo de linhas.
    removidos: str = ""


TIPOS_DE_COMENTARIO = {"L": "comentario de linha", "B": "comentario de bloco"}


def listar_removidos(removidos):
    """Gera as linhas que o programa imprime abaixo de "Comentarios removidos"."""
    linhas = []
    for item in removidos.split():
        tipo, intervalo = item[0], item[1:]
        rotulo = "linhas" if "-" in intervalo else "linha"
        linhas.append(f"  {rotulo} {intervalo}: {TIPOS_DE_COMENTARIO[tipo]}")
    return linhas


ESTADOS = ("CODIGO", "BARRA", "LINHA", "BLOCO", "ASTERISCO", "STRING", "ESCAPE", "POCO")
ROTULOS = {estado: f"q{i}({estado})" for i, estado in enumerate(ESTADOS)}


def formatar_caminho(caminho):
    """Converte "CODIGO BARRA" em "q0(CODIGO) -> q1(BARRA)", como o programa imprime."""
    return " -> ".join(ROTULOS[estado] for estado in caminho.split())


def linha_de_contagem(aceita, comentarios):
    """Na rejeicao, a contagem aparece como parcial: nenhuma saida foi gerada."""
    if aceita:
        return f"Comentarios removidos: {comentarios}"
    if comentarios == 0:
        return "Comentarios removidos: nenhum (entrada rejeitada)"
    return f"Comentarios removidos: nenhum (entrada rejeitada; {comentarios} fechado(s) antes do erro)"


BLOCO_ABERTO = "Comentario de bloco sem fechamento no fim do arquivo"
STRING_ABERTA = "String sem fechamento no fim do arquivo"


CASOS = (
    Caso("vazia", b"", b"", "CODIGO"),
    Caso("codigo", b"x=1;", b"x=1;", "CODIGO CODIGO CODIGO CODIGO CODIGO"),
    Caso("divisao", b"a/b", b"a/b", "CODIGO CODIGO BARRA CODIGO"),
    Caso("barra com espaco", b"/ b", b"/ b", "CODIGO BARRA CODIGO CODIGO"),
    Caso("barra no fim", b"x/", b"x/", "CODIGO CODIGO BARRA"),
    Caso("so a barra", b"/", b"/", "CODIGO BARRA"),
    Caso("barra antes de quebra", b"/\n", b"/\n", "CODIGO BARRA CODIGO"),
    Caso("normalizacao CRLF", b"a\r\nb", b"a\nb", "CODIGO CODIGO CODIGO CODIGO"),
    Caso("asterisco e barra invertida", b"*\\", b"*\\", "CODIGO CODIGO CODIGO"),
    Caso("tabulacao no codigo", b"x\ty", b"x\ty", "CODIGO CODIGO CODIGO CODIGO"),
    Caso("controle e permanencia no poco", b"x\x01y", b"", "CODIGO CODIGO POCO POCO", 2),
    Caso(
        "BOM no inicio e ignorado",
        b"\xef\xbb\xbfa/**/b", b"ab", "CODIGO CODIGO BARRA BLOCO ASTERISCO CODIGO CODIGO",
        removidos="B1", comentarios=1,
    ),
    Caso("BOM fora do inicio vai ao poco", b"a\xef\xbb\xbf", b"", "CODIGO CODIGO POCO", 2),
    Caso("CR sem LF", b"a\rb", b"", "CODIGO CODIGO POCO POCO", 2),
    Caso("CR no fim", b"a\r", b"", "CODIGO CODIGO POCO", 2),
    Caso("NUL depois da barra", b"/\x00", b"", "CODIGO BARRA POCO", 2),
    Caso("simbolo invalido depois de CRLF", b"a\r\n\x7f", b"", "CODIGO CODIGO CODIGO POCO", 3),
    Caso(
        "obrigatorio: comentario de linha",
        b"int x = 1; // conta", b"int x = 1; ",
        "CODIGO " * 12 + "BARRA " + "LINHA " * 7,
        removidos="L1", comentarios=1,
    ),
    Caso(
        "obrigatorio: bloco vazio",
        b"a/**/b", b"ab", "CODIGO CODIGO BARRA BLOCO ASTERISCO CODIGO CODIGO",
        removidos="B1", comentarios=1,
    ),
    Caso(
        "obrigatorio: divisao e bloco com quebra",
        b"y = a / b; /* um\nbloco */ z = 1;", b"y = a / b;  z = 1;",
        "CODIGO " * 7 + "BARRA " + "CODIGO " * 4 + "BARRA " + "BLOCO " * 11
        + "ASTERISCO " + "CODIGO " * 8,
        removidos="B1-2", comentarios=1,
    ),
    Caso(
        "preserva CRLF como uma quebra apos comentario de linha",
        b"a//b\r\nc", b"a\nc", "CODIGO CODIGO BARRA LINHA LINHA CODIGO CODIGO",
        removidos="L1", comentarios=1,
    ),
    Caso(
        "bloco termina apos varios asteriscos",
        b"a/***/b", b"ab", "CODIGO CODIGO BARRA BLOCO ASTERISCO ASTERISCO CODIGO CODIGO",
        removidos="B1", comentarios=1,
    ),
    Caso(
        "delimitador interno nao cria bloco aninhado",
        b"/*/*/z", b"z", "CODIGO BARRA BLOCO BLOCO ASTERISCO CODIGO CODIGO",
        removidos="B1", comentarios=1,
    ),
    Caso(
        "conta comentarios de bloco e de linha",
        b"a/*x*/b//c\n", b"ab\n", "CODIGO CODIGO BARRA BLOCO BLOCO ASTERISCO CODIGO CODIGO BARRA LINHA LINHA CODIGO",
        removidos="B1 L1", comentarios=2,
    ),
    Caso(
        "lista comentarios por linha",
        b"x\n// a\n/* b\nc */\n/**/\n", b"x\n\n\n\n",
        "CODIGO CODIGO CODIGO BARRA LINHA LINHA LINHA CODIGO BARRA BLOCO BLOCO BLOCO BLOCO BLOCO BLOCO"
        " ASTERISCO CODIGO CODIGO BARRA BLOCO ASTERISCO CODIGO CODIGO",
        removidos="L2 B3-4 B5", comentarios=3,
    ),
    Caso("asterisco de abertura nao fecha bloco", b"/*/", b"", "CODIGO BARRA BLOCO BLOCO", BLOCO_ABERTO),
    Caso("bloco termina sem a barra de fechamento", b"/**", b"", "CODIGO BARRA BLOCO ASTERISCO", BLOCO_ABERTO),
    Caso(
        "bloco aberto nao altera contagem de bloco anterior",
        b"/**//*", b"", "CODIGO BARRA BLOCO ASTERISCO CODIGO BARRA BLOCO", BLOCO_ABERTO,
        removidos="B1", comentarios=1,
    ),
    Caso(
        "tabulacao dentro de bloco",
        b"/*\t*/", b"", "CODIGO BARRA BLOCO BLOCO ASTERISCO CODIGO",
        removidos="B1", comentarios=1,
    ),
    Caso(
        "obrigatorio: delimitadores de bloco dentro da string",
        b'a = "/* nao e comentario */"; /* fim */ b = 2;',
        b'a = "/* nao e comentario */";  b = 2;',
        "CODIGO " * 5 + "STRING " * len('"/* nao e comentario */')
        + "CODIGO " * 3 + "BARRA " + "BLOCO " * 6 + "ASTERISCO " + "CODIGO " * 8,
        removidos="B1", comentarios=1,
    ),
    Caso(
        "obrigatorio: aspas escapadas dentro da string",
        br's = "aspas \" dentro"; // x', br's = "aspas \" dentro"; ',
        "CODIGO " * 5 + "STRING " * 7 + "ESCAPE " + "STRING " * 8
        + "CODIGO " * 3 + "BARRA " + "LINHA " * 3,
        removidos="L1", comentarios=1,
    ),
    Caso("string vazia", b'""', b'""', "CODIGO STRING CODIGO"),
    Caso("divisao seguida por string", b'/"//"', b'/"//"', "CODIGO BARRA STRING STRING STRING CODIGO"),
    Caso(
        "barra invertida escapada antes das aspas finais",
        br'"a\\"//x', br'"a\\"', "CODIGO STRING STRING ESCAPE STRING CODIGO BARRA LINHA LINHA",
        removidos="L1", comentarios=1,
    ),
    Caso(
        "string com acento combinado e caractere de quatro bytes",
        '"a\u0301\U0001f30d"'.encode(), '"a\u0301\U0001f30d"'.encode(),
        "CODIGO STRING STRING STRING STRING CODIGO",
    ),
    Caso(
        "remove caracteres de dois e tres bytes no comentario",
        "/*\u00e9\u6c34*/x".encode(), b"x", "CODIGO BARRA BLOCO BLOCO BLOCO ASTERISCO CODIGO CODIGO",
        removidos="B1", comentarios=1,
    ),
    Caso("string aberta", b'"a', b"", "CODIGO STRING STRING", STRING_ABERTA),
    Caso("escape no fim", b'"\\', b"", "CODIGO STRING ESCAPE", STRING_ABERTA),
    Caso("caractere invalido em escape", b'"\\\x01"', b"", "CODIGO STRING ESCAPE POCO POCO", 3),
    Caso("controle depois de caractere multibyte", "\u00e9\x01".encode(), b"", "CODIGO CODIGO POCO", 2),
    Caso("separador Unicode fora do alfabeto", "\u00a0".encode(), b"", "CODIGO POCO", 1),
    Caso("Unicode nao atribuido", "\u0378".encode(), b"", "CODIGO POCO", 1),
    Caso("UTF-8 truncado", b"x\xe2\x82", b"", "CODIGO CODIGO POCO", 2),
    Caso("continuacao invalida preserva o proximo passo", b"\xe2x", b"", "CODIGO POCO POCO", 1),
    Caso("UTF-8 com representacao excessivamente longa", b"\xe0\x80\xaf", b"", "CODIGO POCO", 1),
    Caso("substituto codificado em UTF-8", b"\xed\xa0\x80", b"", "CODIGO POCO", 1),
    Caso("valor superior a U+10FFFF", b"\xf4\x90\x80\x80", b"", "CODIGO POCO", 1),
)


def main():
    parser = argparse.ArgumentParser(description="Executa os testes do removedor de comentarios.")
    parser.add_argument("executavel", type=Path)
    args = parser.parse_args()
    executavel = args.executavel.resolve()
    if not executavel.is_file():
        parser.error(f"executavel nao encontrado: {executavel}")

    falhas = 0
    with tempfile.TemporaryDirectory() as diretorio:
        arquivo = Path(diretorio) / "entrada.c"
        gravado = Path(diretorio) / "saida.c"
        for nome, entrada, saida, caminho, erro, comentarios, removidos in CASOS:
            if len(removidos.split()) != comentarios:
                raise SystemExit(f"caso mal definido: {nome}: removidos nao bate com comentarios")
            arquivo.write_bytes(entrada)
            gravado.unlink(missing_ok=True)
            processo = subprocess.run(
                [str(executavel), str(arquivo), "-o", str(gravado)], capture_output=True
            )
            esperado = [
                "Aceita" if erro is None else "Rejeita",
                linha_de_contagem(erro is None, comentarios),
                *listar_removidos(removidos),
                "Caminho: " + formatar_caminho(caminho),
            ]
            if isinstance(erro, int):
                esperado.append(f"Simbolo fora do alfabeto na posicao {erro}")
            elif erro is not None:
                esperado.append(erro)
            if erro is None:
                # O programa mostra o caminho com "/" tambem no Windows.
                esperado.append(f"Codigo limpo gravado em: {gravado.as_posix()}")
            else:
                esperado.append("Arquivo de saida nao gerado: entrada rejeitada")

            obtido = processo.stderr.decode("ascii", errors="replace").splitlines()
            saida_obtida = processo.stdout.replace(b"\r\n", b"\n")
            retorno = 0 if erro is None else 1
            # Aceita: o arquivo gravado e igual ao stdout. Rejeita: nada e gravado.
            arquivo_ok = (
                gravado.is_file() and gravado.read_bytes() == saida_obtida
                if erro is None else not gravado.exists()
            )
            if not arquivo_ok:
                obtido.append("(arquivo de saida divergente)")
            bateu = (obtido, saida_obtida, processo.returncode) == (esperado, saida, retorno)
            falhas += not bateu
            status = "OK" if bateu else "FALHA"
            print(f"[{status}] {nome}")
            print(f"  Esperado: {esperado}, saida={saida!r}, retorno={retorno}")
            print(f"  Obtido:   {obtido}, saida={saida_obtida!r}, retorno={processo.returncode}")

    print(f"\n{len(CASOS) - falhas}/{len(CASOS)} casos passaram.")
    return 1 if falhas else 0


if __name__ == "__main__":
    raise SystemExit(main())
