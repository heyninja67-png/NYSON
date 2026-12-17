# Manual Nyson — Português

**Versão da linguagem:** 0.1.0 experimental  
**Extensão:** `.nys`  
**Requisito do runtime atual:** Python 3.10 ou superior.

> Este manual descreve somente o que funciona no protótipo 0.1.0. Bots Discord, sites, apps, jogos, rede, gerenciador de pacotes e compilação nativa são objetivos futuros.

## 1. Executar Nyson

Na pasta do projeto:

```bash
python -m nyson examples/hello.nys
python -m nyson check examples/hello.nys
python -m nyson repl
```

Para instalar o comando no ambiente Python atual:

```bash
python -m pip install .
nyson examples/hello.nys
```

## 2. Primeiro programa

```nyson
say "Olá, mundo!"
mostrar "Hello, world!"
```

## 3. Variáveis e constantes

```nyson
let nome = "Nyson"
var pontos = 10
pontos += 5
const versao = "0.1.0"

say nome
say pontos
```

`let` e `var` criam variáveis alteráveis. `const` impede reatribuição.

## 4. Valores

O protótipo aceita números, textos, booleanos, `null`, arrays e objetos.

```nyson
let ativo = verdadeiro
let cores = ["azul", "roxo"]
let usuario = {nome: "Ninja", nivel: 50}

say cores[0]
say usuario.nome
```

## 5. Condições

```nyson
let idade = 20
se idade >= 18 {
    mostrar "Maior de idade"
} senão {
    mostrar "Menor de idade"
}
```

Também são aceitos `if` e `else`.

## 6. Repetições

```nyson
repetir 3 {
    say "Olá!"
}

let contador = 0
enquanto contador < 3 {
    contador += 1
    say contador
}
```

O runtime limita loops a 100.000 iterações.

## 7. Funções

```nyson
fn somar(a, b) {
    retornar a + b
}

say somar(10, 20)
```

Também são aceitos `function` e `return`.

## 8. Funções padrão

- `len(valor)`: tamanho de texto/array.
- `str(valor)`: converte para texto.
- `number(valor)`: converte para número.
- `type_of(valor)`: nome do tipo básico.
- `range(fim)` ou `range(início, fim, passo)`: lista de inteiros (máximo 100.000).
- `input(pergunta)`: lê uma linha do terminal.

## 9. Limitações conhecidas

Ainda não há imports, classes, laço `for`, `async/await`, exceções definidas pelo usuário, API Discord/HTTP, toolkit gráfico, motor de jogos, compilador nativo ou runtime independente. O REPL aceita uma instrução por linha; use arquivos `.nys` para blocos com várias linhas.

## 10. Próximas áreas

A visão é oferecer módulos consistentes para bots, Web, apps, jogos, dados e automação de sistema. Eles ainda não fazem parte da versão 0.1.0. Consulte [o roadmap](docs/ROADMAP.md) e [a proposta de ecossistema](docs/ECOSYSTEM.md).
