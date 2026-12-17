"""Command-line interface for Nyson."""
import argparse
from pathlib import Path
import sys

from .runtime import Interpreter, NysonError, parse_source, run_source

VERSION = "0.1.0"


def _read_source(file_name: str) -> str:
    path = Path(file_name)
    if path.suffix.lower() != ".nys":
        print("Aviso: o arquivo recomendado para Nyson usa a extensão .nys", file=sys.stderr)
    if not path.is_file():
        raise FileNotFoundError(f"Arquivo não encontrado: {path}")
    return path.read_text(encoding="utf-8")


def run_file(file_name: str) -> int:
    try:
        run_source(_read_source(file_name))
        return 0
    except FileNotFoundError as error:
        print(f"Nyson: {error}", file=sys.stderr)
        return 2
    except (NysonError, ZeroDivisionError, TypeError, IndexError, KeyError, ValueError) as error:
        print(f"Erro Nyson: {error}", file=sys.stderr)
        return 1


def check_file(file_name: str) -> int:
    try:
        parse_source(_read_source(file_name))
        print(f"OK: {file_name} — sintaxe válida (Nyson {VERSION})")
        return 0
    except FileNotFoundError as error:
        print(f"Nyson: {error}", file=sys.stderr)
        return 2
    except NysonError as error:
        print(f"Erro de sintaxe Nyson: {error}", file=sys.stderr)
        return 1


def repl() -> int:
    runtime = Interpreter()
    print(f"Nyson {VERSION} — modo interativo. Digite :sair para fechar.")
    while True:
        try:
            line = input("nys> ")
        except (EOFError, KeyboardInterrupt):
            print()
            return 0
        if line.strip().lower() in {":sair", ":exit", ":quit"}:
            return 0
        if not line.strip():
            continue
        try:
            run_source(line, runtime)
        except (NysonError, ZeroDivisionError, TypeError, IndexError, KeyError, ValueError) as error:
            print(f"Erro Nyson: {error}", file=sys.stderr)


def main() -> int:
    parser = argparse.ArgumentParser(prog="nyson", description="Interpretador da linguagem Nyson")
    parser.add_argument("--version", action="version", version=f"Nyson {VERSION} (experimental)")
    subparsers = parser.add_subparsers(dest="command")

    run_parser = subparsers.add_parser("run", help="executar um arquivo .nys")
    run_parser.add_argument("file")
    check_parser = subparsers.add_parser("check", help="validar a sintaxe sem executar")
    check_parser.add_argument("file")
    subparsers.add_parser("repl", help="abrir o modo interativo")
    raw_args = sys.argv[1:]
    if raw_args and raw_args[0] not in {"run", "check", "repl", "-h", "--help", "--version"} and not raw_args[0].startswith("-"):
        raw_args = ["run", *raw_args]
    args = parser.parse_args(raw_args)
    if args.command == "run":
        return run_file(args.file)
    if args.command == "check":
        return check_file(args.file)
    if args.command == "repl":
        return repl()
    parser.print_help()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
