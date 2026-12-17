<p align="center">
  <img src="assets/nyson-logo.png" alt="Nyson logo" width="320">
</p>

<h1 align="center">Nyson</h1>
<p align="center"><strong>Uma linguagem. Muitas possibilidades.</strong><br>Experimental, bilíngue e de propósito geral.</p>

![Version](https://img.shields.io/badge/version-0.1.0-orange)
![Status](https://img.shields.io/badge/status-experimental-yellow)
![Language](https://img.shields.io/badge/language-Português%20%2B%20English-blue)
![License](https://img.shields.io/badge/license-MIT-green)

Nyson está sendo construída para combinar uma sintaxe acessível com espaço para projetos profissionais. A mesma linguagem deverá atender scripts, automações, bots, sites, APIs, aplicativos, jogos e ferramentas de sistema por meio de um núcleo pequeno e módulos oficiais.

> **Estado atual, sem promessas falsas:** a versão 0.1.0 é um interpretador experimental. Bots de Discord, sites, aplicativos, jogos, rede, gerenciador de pacotes e compilação nativa ainda não estão implementados.

## Comece

Requisito atual: Python 3.10 ou superior. Python hospeda o runtime desta primeira versão; não é necessário conhecer Python para escrever código Nyson.

```bash
python -m nyson examples/hello.nys
python -m nyson check examples/hello.nys
python -m nyson repl
```

Instale o comando no ambiente Python atual:

```bash
python -m pip install .
nyson examples/hello.nys
```

## Primeiro programa

```nyson
let nome = "Nyson"

fn saudacao(pessoa) {
    return "Olá, " + pessoa + "!"
}

say saudacao(nome)
mostrar "A mesma linguagem também aceita português."
```

## Implementado em 0.1.0

- Lexer, parser e interpretador próprios.
- Variáveis, constantes, funções e retornos.
- Números, textos, booleanos, null, arrays e objetos.
- Condições e repetições.
- Operadores matemáticos, comparações e lógicos.
- CLI para executar, verificar sintaxe e abrir REPL.
- Palavras-chave em português e inglês.

## Roadmap

| Área | Estado |
|---|---|
| Núcleo e interpretador | Protótipo |
| Imports e módulos | Planejado |
| Gerenciador de pacotes | Planejado |
| Bots (Discord e outros) | Planejado |
| Web (sites e APIs) | Planejado |
| Apps (desktop e Android) | Planejado |
| Games (2D/3D) | Planejado |
| Runtime independente | Planejado |
| Nyson Studio | Planejado |
| Compilação nativa | Pesquisa futura |

## Documentação

- [Manual em português](MANUAL.md)
- [Manual em inglês](MANUAL_EN.md)
- [Especificação da linguagem](docs/SPEC-0.1.md)
- [Arquitetura](docs/ARCHITECTURE.md)
- [Ecossistema planejado](docs/ECOSYSTEM.md)
- [Roadmap](docs/ROADMAP.md)
- [Como contribuir](CONTRIBUTING.md)

## Testes

```bash
python -m unittest discover -s tests -v
```

Licença MIT. Consulte [LICENSE](LICENSE).
