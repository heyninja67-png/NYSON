<h1 align="center">NYSON</h1>
<p align="center"><strong>Uma linguagem. Um jeito simples de criar qualquer coisa.</strong></p>
<p align="center">Código-fonte da linguagem escrito em Nyson (.nys).</p>

![Status](https://img.shields.io/badge/status-self--hosted%20development-orange)
![Source](https://img.shields.io/badge/source-Nyson%20(.nys)-blue)
![Language](https://img.shields.io/badge/syntax-Português%20%2B%20English-purple)

Nyson é uma linguagem de propósito geral em desenvolvimento. A meta é oferecer uma sintaxe fácil para iniciantes e recursos profissionais para criar automações, bots, APIs, sites, aplicativos, jogos e ferramentas de sistema.

## Uma correção importante

O primeiro protótipo foi escrito em Python. Ele **não era uma implementação independente da Nyson** e não representa a arquitetura definitiva. A linha de desenvolvimento agora é self-hosted: compilador, biblioteca padrão, ferramentas e testes serão escritos em arquivos `.nys`.

Uma linguagem não consegue iniciar seu primeiro compilador sem um bootstrap executável. Por isso, o plano usa somente um pequeno runtime nativo pré-compilado como etapa inicial; ele não será uma linguagem usada para escrever projetos Nyson. O compilador e o ecossistema serão código Nyson, e a própria Nyson passará a compilar seu compilador (self-hosting). Detalhes em [BOOTSTRAP.md](docs/BOOTSTRAP.md).

**Estado atual:** os arquivos Python e o pacote Python foram removidos da árvore atual da branch `main`. O compilador self-hosted e o runtime Stage 0 ainda estão em desenvolvimento; os arquivos `.nys` são a nova base de implementação, ainda não uma versão executável.

## Como queremos que Nyson seja

```nyson
// Português e inglês funcionam juntos.
let nome = "Nyson"

fn saudacao(pessoa) {
    return "Olá, " + pessoa + "!"
}

say saudacao(nome)
```

## Áreas planejadas

- `nyson.web`: sites, APIs e serviços HTTP.
- `nyson.discord`: bots, comandos, eventos e interações.
- `nyson.apps`: interfaces desktop e Android.
- `nyson.games`: jogos 2D/3D.
- `nyson.data`: arquivos, JSON e bancos de dados.
- `nyson.system`: automação e ferramentas de sistema.

Esses módulos são objetivos do projeto; não anunciam funcionalidades prontas.

## Estrutura

- `src/compiler/*.nys`: lexer, parser, gerador de bytecode e driver do compilador.
- `src/stdlib/*.nys`: biblioteca padrão escrita em Nyson.
- `tests/*.nys`: testes da linguagem escritos em Nyson.
- `examples/*.nys`: programas de exemplo.
- `docs/`: especificação, arquitetura, bootstrap e manual.

## Documentos

- [Manual em português](MANUAL.md)
- [English manual](MANUAL_EN.md)
- [Especificação da linguagem](docs/SPEC-0.2.md)
- [Formato de bytecode](docs/BYTECODE.md)
- [Contrato da VM Stage 0](docs/STAGE0-ABI.md)
- [Plano de bootstrap e self-hosting](docs/BOOTSTRAP.md)
- [Arquitetura](docs/ARCHITECTURE.md)
- [Roadmap](docs/ROADMAP.md)
- [Ecossistema](docs/ECOSYSTEM.md)
- [Contribuição](CONTRIBUTING.md)

## Princípios

1. O código de aplicação é Nyson, não Python, JavaScript ou Lua.
2. Português e inglês são aceitos sem criar duas linguagens diferentes.
3. Recursos complexos ficam em módulos simples e consistentes.
4. O runtime não executa código arbitrário de outras linguagens como atalho.
5. O que estiver planejado será marcado como planejado até estar implementado e testado.

Licença MIT. Consulte [LICENSE](LICENSE).
