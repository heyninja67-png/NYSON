"""Nyson language runtime — experimental v0.1.0.

This is a small, self-contained interpreter. It deliberately does not expose
Python imports, eval, exec, or arbitrary host objects to Nyson programs.
"""
from __future__ import annotations

from dataclasses import dataclass
import re
from typing import Any

KEYWORDS = {
    "let": "LET", "var": "LET", "const": "CONST",
    "fn": "FN", "function": "FN", "funcao": "FN", "função": "FN",
    "if": "IF", "se": "IF", "else": "ELSE", "senao": "ELSE", "senão": "ELSE",
    "while": "WHILE", "enquanto": "WHILE",
    "repeat": "REPEAT", "repetir": "REPEAT",
    "return": "RETURN", "retornar": "RETURN",
    "true": "TRUE", "verdadeiro": "TRUE",
    "false": "FALSE", "falso": "FALSE",
    "null": "NULL", "nulo": "NULL",
    "and": "AND", "e": "AND", "or": "OR", "ou": "OR",
    "not": "NOT", "nao": "NOT", "não": "NOT",
    "say": "SAY", "print": "SAY", "mostrar": "SAY", "diga": "SAY",
}

TOKEN_RE = re.compile(
    r"""(?P<SPACE>\s+)|(?P<COMMENT>//[^\n]*|\#[^\n]*)|
    (?P<NUMBER>\d+(?:\.\d+)?)|
    (?P<STRING>"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*')|
    (?P<IDENT>[A-Za-z_À-ÿ][A-Za-z0-9_À-ÿ]*)|
    (?P<OP>==|!=|<=|>=|\+=|-=|\*=|/=|[+\-*/%<>=!])|
    (?P<PUNCT>[(){}\[\],.;:])""",
    re.VERBOSE,
)


class NysonError(Exception):
    """An error caused by invalid Nyson source or execution."""


@dataclass
class Token:
    kind: str
    value: Any
    line: int


def lex(source: str) -> list[Token]:
    tokens: list[Token] = []
    pos = 0
    line = 1
    while pos < len(source):
        match = TOKEN_RE.match(source, pos)
        if not match:
            raise NysonError(f"Caractere inesperado na linha {line}: {source[pos]!r}")
        kind = match.lastgroup
        raw = match.group()
        pos = match.end()
        if kind == "SPACE":
            line += raw.count("\n")
            continue
        if kind == "COMMENT":
            continue
        if kind == "NUMBER":
            value = float(raw) if "." in raw else int(raw)
            tokens.append(Token("NUMBER", value, line))
        elif kind == "STRING":
            body = raw[1:-1]
            body = (body.replace(r"\n", "\n").replace(r"\t", "\t")
                        .replace(r'\"', '"').replace(r"\'", "'").replace(r"\\", "\\"))
            tokens.append(Token("STRING", body, line))
        elif kind == "IDENT":
            tokens.append(Token(KEYWORDS.get(raw.lower(), "IDENT"), raw, line))
        else:
            tokens.append(Token(raw, raw, line))
    tokens.append(Token("EOF", "", line))
    return tokens


@dataclass
class Node:
    kind: str
    value: Any = None
    children: list["Node"] | None = None


class Parser:
    PRECEDENCE = {
        "OR": 1, "AND": 2,
        "==": 3, "!=": 3,
        "<": 4, ">": 4, "<=": 4, ">=": 4,
        "+": 5, "-": 5,
        "*": 6, "/": 6, "%": 6,
    }

    def __init__(self, tokens: list[Token]):
        self.tokens = tokens
        self.index = 0

    def current(self) -> Token:
        return self.tokens[self.index]

    def check(self, *kinds: str) -> bool:
        return self.current().kind in kinds

    def take(self) -> Token:
        token = self.current()
        self.index += 1
        return token

    def expect(self, kind: str) -> Token:
        if not self.check(kind):
            found = self.current().value or self.current().kind
            raise NysonError(f"Esperado {kind}, encontrado {found} na linha {self.current().line}")
        return self.take()

    def match(self, *kinds: str) -> Token | None:
        if self.check(*kinds):
            return self.take()
        return None

    def parse(self) -> Node:
        statements = []
        while not self.check("EOF"):
            statements.append(self.statement())
        return Node("block", children=statements)

    def statement(self) -> Node:
        if self.match("LET", "CONST"):
            declaration = self.tokens[self.index - 1]
            name = self.expect("IDENT").value
            value = self.expression() if self.match("=") else Node("literal", None)
            self.match(";")
            return Node("declare", (name, declaration.kind == "CONST"), [value])

        if self.match("FN"):
            name = self.expect("IDENT").value
            self.expect("(")
            params = []
            if not self.check(")"):
                params.append(self.expect("IDENT").value)
                while self.match(","):
                    params.append(self.expect("IDENT").value)
            self.expect(")")
            return Node("function", (name, params), [self.block()])

        if self.match("IF"):
            condition = self.expression()
            yes = self.block()
            no = Node("block", children=[])
            if self.match("ELSE"):
                no = self.block()
            return Node("if", children=[condition, yes, no])

        if self.match("WHILE"):
            condition = self.expression()
            return Node("while", children=[condition, self.block()])

        if self.match("REPEAT"):
            count = self.expression()
            return Node("repeat", children=[count, self.block()])

        if self.match("RETURN"):
            value = self.expression() if not self.check("}", "EOF", ";") else Node("literal", None)
            self.match(";")
            return Node("return", children=[value])

        if self.match("SAY"):
            value = self.expression()
            self.match(";")
            return Node("say", children=[value])

        if self.check("{"):
            return self.block()

        expression = self.expression()
        self.match(";")
        return Node("expr", children=[expression])

    def block(self) -> Node:
        self.expect("{")
        body = []
        while not self.check("}", "EOF"):
            body.append(self.statement())
        self.expect("}")
        return Node("block", children=body)

    def expression(self, min_precedence: int = 0) -> Node:
        token = self.take()
        if token.kind in ("NUMBER", "STRING"):
            left = Node("literal", token.value)
        elif token.kind in ("TRUE", "FALSE", "NULL"):
            left = Node("literal", {"TRUE": True, "FALSE": False, "NULL": None}[token.kind])
        elif token.kind in ("-", "!", "NOT"):
            left = Node("unary", token.kind, [self.expression(7)])
        elif token.kind == "IDENT":
            left = Node("name", token.value)
        elif token.kind == "(":
            left = self.expression()
            self.expect(")")
        elif token.kind == "[":
            values = []
            if not self.check("]"):
                values.append(self.expression())
                while self.match(","):
                    values.append(self.expression())
            self.expect("]")
            left = Node("array", children=values)
        elif token.kind == "{":
            pairs = []
            if not self.check("}"):
                while True:
                    key = self.take()
                    if key.kind not in ("IDENT", "STRING"):
                        raise NysonError(f"Chave de objeto inválida na linha {key.line}")
                    self.expect(":")
                    pairs.append((key.value, self.expression()))
                    if not self.match(","):
                        break
            self.expect("}")
            left = Node("object", pairs)
        else:
            raise NysonError(f"Expressão inesperada: {token.value or token.kind} na linha {token.line}")

        while True:
            if self.check("(") and 8 >= min_precedence:
                self.take()
                args = []
                if not self.check(")"):
                    args.append(self.expression())
                    while self.match(","):
                        args.append(self.expression())
                self.expect(")")
                left = Node("call", children=[left, *args])
                continue
            if self.match("."):
                prop = self.expect("IDENT").value
                left = Node("get", prop, [left])
                continue
            if self.match("["):
                index = self.expression()
                self.expect("]")
                left = Node("index", children=[left, index])
                continue

            operator = self.current().kind
            precedence = self.PRECEDENCE.get(operator, -1)
            if precedence < min_precedence:
                break
            self.take()
            right = self.expression(precedence + 1)
            left = Node("binary", operator, [left, right])

        if min_precedence == 0 and self.check("=", "+=", "-=", "*=", "/="):
            assignment = self.take().kind
            right = self.expression()
            if assignment != "=":
                right = Node("binary", assignment[0], [left, right])
            if left.kind == "name":
                return Node("assign", left.value, [right])
            if left.kind == "get":
                return Node("set", left.value, [left.children[0], right])
            if left.kind == "index":
                return Node("setindex", None, [left.children[0], left.children[1], right])
            raise NysonError("Destino inválido para atribuição")
        return left


class ReturnSignal(Exception):
    def __init__(self, value: Any):
        self.value = value


class Environment:
    def __init__(self, parent: "Environment | None" = None):
        self.values: dict[str, Any] = {}
        self.constants: set[str] = set()
        self.parent = parent

    def define(self, name: str, value: Any, constant: bool = False) -> None:
        if name in self.values:
            raise NysonError(f"'{name}' já foi declarado neste escopo")
        self.values[name] = value
        if constant:
            self.constants.add(name)

    def get(self, name: str) -> Any:
        if name in self.values:
            return self.values[name]
        if self.parent:
            return self.parent.get(name)
        raise NysonError(f"Nome '{name}' não definido")

    def assign(self, name: str, value: Any) -> None:
        if name in self.values:
            if name in self.constants:
                raise NysonError(f"'{name}' é constante e não pode ser alterada")
            self.values[name] = value
            return
        if self.parent:
            self.parent.assign(name, value)
            return
        raise NysonError(f"Nome '{name}' não definido")


@dataclass
class UserFunction:
    params: list[str]
    body: Node
    closure: Environment


class Interpreter:
    MAX_LOOP = 100_000

    def __init__(self, output=print, input_fn=input):
        self.globals = Environment()
        self.env = self.globals
        self.output = output
        self.input_fn = input_fn
        self.globals.define("len", lambda value: len(value))
        self.globals.define("str", lambda value: str(value))
        self.globals.define("number", self._to_number)
        self.globals.define("type_of", lambda value: self._type_name(value))
        self.globals.define("range", self._safe_range)
        self.globals.define("input", lambda prompt="": self.input_fn(str(prompt)))

    @staticmethod
    def _to_number(value):
        text = str(value)
        return float(text) if "." in text else int(text)

    @staticmethod
    def _type_name(value):
        if value is None: return "null"
        if isinstance(value, bool): return "boolean"
        if isinstance(value, (int, float)): return "number"
        if isinstance(value, str): return "string"
        if isinstance(value, list): return "array"
        if isinstance(value, dict): return "object"
        if isinstance(value, UserFunction): return "function"
        return "unknown"

    def _safe_range(self, *args):
        if not 1 <= len(args) <= 3:
            raise NysonError("range espera de 1 a 3 argumentos")
        values = [int(value) for value in args]
        result = list(range(*values))
        if len(result) > self.MAX_LOOP:
            raise NysonError("range excedeu o limite de 100000 itens")
        return result

    def run(self, tree: Node) -> None:
        try:
            self.execute(tree)
        except ReturnSignal as signal:
            raise NysonError("return/retornar só pode ser usado dentro de uma função") from signal

    def execute(self, node: Node) -> None:
        kind = node.kind
        if kind == "block":
            for statement in node.children or []:
                self.execute(statement)
        elif kind == "declare":
            name, constant = node.value
            self.env.define(name, self.evaluate(node.children[0]), constant)
        elif kind == "function":
            name, params = node.value
            self.env.define(name, UserFunction(params, node.children[0], self.env))
        elif kind == "say":
            self.output(self.evaluate(node.children[0]))
        elif kind == "expr":
            self.evaluate(node.children[0])
        elif kind == "if":
            branch = node.children[1] if self.evaluate(node.children[0]) else node.children[2]
            self.execute(branch)
        elif kind == "while":
            count = 0
            while self.evaluate(node.children[0]):
                self.execute(node.children[1])
                count += 1
                if count > self.MAX_LOOP:
                    raise NysonError("Limite de segurança do while/enquanto excedido")
        elif kind == "repeat":
            count = int(self.evaluate(node.children[0]))
            if count < 0 or count > self.MAX_LOOP:
                raise NysonError("repeat/repetir aceita valores entre 0 e 100000")
            for _ in range(count):
                self.execute(node.children[1])
        elif kind == "return":
            raise ReturnSignal(self.evaluate(node.children[0]))
        else:
            raise NysonError(f"Instrução não implementada: {kind}")

    def evaluate(self, node: Node) -> Any:
        kind = node.kind
        if kind == "literal":
            return node.value
        if kind == "name":
            return self.env.get(node.value)
        if kind == "array":
            return [self.evaluate(item) for item in node.children or []]
        if kind == "object":
            return {key: self.evaluate(value) for key, value in node.value}
        if kind == "unary":
            value = self.evaluate(node.children[0])
            return -value if node.value == "-" else not value
        if kind == "binary":
            left = self.evaluate(node.children[0])
            operator = node.value
            if operator == "AND":
                return bool(left) and bool(self.evaluate(node.children[1]))
            if operator == "OR":
                return bool(left) or bool(self.evaluate(node.children[1]))
            right = self.evaluate(node.children[1])
            operations = {
                "+": lambda: left + right, "-": lambda: left - right,
                "*": lambda: left * right, "/": lambda: left / right,
                "%": lambda: left % right, "==": lambda: left == right,
                "!=": lambda: left != right, "<": lambda: left < right,
                ">": lambda: left > right, "<=": lambda: left <= right,
                ">=": lambda: left >= right,
            }
            try:
                return operations[operator]()
            except (KeyError, TypeError, ZeroDivisionError) as error:
                raise NysonError(f"Não foi possível executar a operação '{operator}': {error}") from error
        if kind == "assign":
            value = self.evaluate(node.children[0])
            self.env.assign(node.value, value)
            return value
        if kind == "call":
            function = self.evaluate(node.children[0])
            arguments = [self.evaluate(item) for item in node.children[1:]]
            if isinstance(function, UserFunction):
                if len(arguments) != len(function.params):
                    raise NysonError(
                        f"Função esperava {len(function.params)} argumento(s), recebeu {len(arguments)}"
                    )
                previous = self.env
                self.env = Environment(function.closure)
                for parameter, value in zip(function.params, arguments):
                    self.env.define(parameter, value)
                try:
                    self.execute(function.body)
                    result = None
                except ReturnSignal as signal:
                    result = signal.value
                finally:
                    self.env = previous
                return result
            if callable(function):
                try:
                    return function(*arguments)
                except NysonError:
                    raise
                except Exception as error:
                    raise NysonError(f"Erro ao chamar função: {error}") from error
            raise NysonError("Este valor não pode ser chamado como função")
        if kind == "get":
            target = self.evaluate(node.children[0])
            prop = node.value
            if prop.startswith("_"):
                raise NysonError("Acesso a propriedades internas não é permitido")
            if isinstance(target, dict):
                if prop not in target:
                    raise NysonError(f"Propriedade '{prop}' não encontrada")
                return target[prop]
            if isinstance(target, (list, str)):
                try:
                    return getattr(target, prop)
                except AttributeError as error:
                    raise NysonError(f"Propriedade '{prop}' não encontrada") from error
            raise NysonError(f"Não há propriedades disponíveis em {self._type_name(target)}")
        if kind == "index":
            return self.evaluate(node.children[0])[self.evaluate(node.children[1])]
        if kind == "set":
            target = self.evaluate(node.children[0])
            if not isinstance(target, dict):
                raise NysonError("Atribuição por propriedade só é permitida em objetos")
            value = self.evaluate(node.children[1])
            target[node.value] = value
            return value
        if kind == "setindex":
            target = self.evaluate(node.children[0])
            index = self.evaluate(node.children[1])
            value = self.evaluate(node.children[2])
            target[index] = value
            return value
        raise NysonError(f"Expressão não implementada: {kind}")


def parse_source(source: str) -> Node:
    """Parse Nyson source and return its syntax tree without executing it."""
    return Parser(lex(source)).parse()


def run_source(source: str, interpreter: Interpreter | None = None) -> Interpreter:
    """Parse and execute source. Returns the interpreter for persistent REPL use."""
    runtime = interpreter or Interpreter()
    runtime.run(parse_source(source))
    return runtime
