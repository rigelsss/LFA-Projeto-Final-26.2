import argparse
import subprocess
import tempfile
from pathlib import Path
from typing import NamedTuple


class Caso(NamedTuple):
    nome: str
    entrada: bytes
    saida: bytes
    caminho: str
    erro: int | str | None = None
    comentarios: int = 0


BLOCO_ABERTO = "Comentario de bloco sem fechamento no fim do arquivo"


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
    Caso("tabulacao e permanencia no poco", b"x\ty", b"", "CODIGO CODIGO POCO POCO", 2),
    Caso("CR sem LF", b"a\rb", b"", "CODIGO CODIGO POCO POCO", 2),
    Caso("CR no fim", b"a\r", b"", "CODIGO CODIGO POCO", 2),
    Caso("NUL depois da barra", b"/\x00", b"", "CODIGO BARRA POCO", 2),
    Caso("simbolo invalido depois de CRLF", b"a\r\n\x7f", b"", "CODIGO CODIGO CODIGO POCO", 3),
    Caso(
        "obrigatorio: comentario de linha",
        b"int x = 1; // conta", b"int x = 1; ",
        "CODIGO " * 12 + "BARRA " + "LINHA " * 7,
        comentarios=1,
    ),
    Caso(
        "obrigatorio: bloco vazio",
        b"a/**/b", b"ab", "CODIGO CODIGO BARRA BLOCO ASTERISCO CODIGO CODIGO",
        comentarios=1,
    ),
    Caso(
        "obrigatorio: divisao e bloco com quebra",
        b"y = a / b; /* um\nbloco */ z = 1;", b"y = a / b;  z = 1;",
        "CODIGO " * 7 + "BARRA " + "CODIGO " * 4 + "BARRA " + "BLOCO " * 11
        + "ASTERISCO " + "CODIGO " * 8,
        comentarios=1,
    ),
    Caso(
        "preserva CRLF como uma quebra apos comentario de linha",
        b"a//b\r\nc", b"a\nc", "CODIGO CODIGO BARRA LINHA LINHA CODIGO CODIGO",
        comentarios=1,
    ),
    Caso(
        "bloco termina apos varios asteriscos",
        b"a/***/b", b"ab", "CODIGO CODIGO BARRA BLOCO ASTERISCO ASTERISCO CODIGO CODIGO",
        comentarios=1,
    ),
    Caso(
        "delimitador interno nao cria bloco aninhado",
        b"/*/*/z", b"z", "CODIGO BARRA BLOCO BLOCO ASTERISCO CODIGO CODIGO",
        comentarios=1,
    ),
    Caso(
        "conta comentarios de bloco e de linha",
        b"a/*x*/b//c\n", b"ab\n", "CODIGO CODIGO BARRA BLOCO BLOCO ASTERISCO CODIGO CODIGO BARRA LINHA LINHA CODIGO",
        comentarios=2,
    ),
    Caso("asterisco de abertura nao fecha bloco", b"/*/", b"", "CODIGO BARRA BLOCO BLOCO", BLOCO_ABERTO),
    Caso("bloco termina sem a barra de fechamento", b"/**", b"", "CODIGO BARRA BLOCO ASTERISCO", BLOCO_ABERTO),
    Caso(
        "bloco aberto nao altera contagem de bloco anterior",
        b"/**//*", b"", "CODIGO BARRA BLOCO ASTERISCO CODIGO BARRA BLOCO", BLOCO_ABERTO,
        comentarios=1,
    ),
    Caso("tabulacao dentro de bloco", b"/*\t*/", b"", "CODIGO BARRA BLOCO POCO POCO POCO", 3),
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
        for nome, entrada, saida, caminho, erro, comentarios in CASOS:
            arquivo.write_bytes(entrada)
            processo = subprocess.run([str(executavel), str(arquivo)], capture_output=True)
            esperado = [
                "Aceita" if erro is None else "Rejeita",
                f"Comentarios removidos: {comentarios}",
                "Caminho: " + " -> ".join(caminho.split()),
            ]
            if isinstance(erro, int):
                esperado.append(f"Simbolo fora do alfabeto deste marco na posicao {erro}")
            elif erro is not None:
                esperado.append(erro)

            obtido = processo.stderr.decode("ascii", errors="replace").splitlines()
            saida_obtida = processo.stdout.replace(b"\r\n", b"\n")
            retorno = 0 if erro is None else 1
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
