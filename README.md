<h1 align="center">NYSON</h1>
<p align="center"><strong>Uma linguagem. Um jeito simples de criar qualquer coisa.</strong></p>
<p align="center">Código-fonte da linguagem escrito em Nyson (.nys).</p>

![Status](https://img.shields.io/badge/status-0.3%20frontend%20development-orange)
![Source](https://img.shields.io/badge/source-Nyson%20(.nys)-blue)
![Model](https://img.shields.io/badge/model-worlds%20%2B%20flows%20%2B%20events-purple)

Nyson é uma linguagem de propósito geral em desenvolvimento. A direção 0.3 é reativa: mundos possuem estado, fluxos são suspensíveis e eventos conectam componentes.

## Nyson 0.3

A versão 0.3 não é uma troca de nomes para palavras-chave comuns. Seu modelo central é:

- **Worlds:** unidades isoladas de estado e processamento.
- **State:** mutabilidade explícita e transacional.
- **Flows:** operações suspensíveis com concorrência estruturada.
- **Events:** comunicação tipada.
- **Capabilities:** permissões explícitas para efeitos externos.

Exemplo conceitual:

    world Community {
        state members: Count = 0

        listen UserJoined as person {
            members += 1
            emit Welcome(person.name)
        }
    }

O exemplo ilustra o modelo 0.3; o runtime de eventos ainda não está implementado.

## Implementação atual

- `src/v3/compiler/lexer.nys`: primeiro scanner 0.3.
- `src/v3/compiler/parser.nys`: parser recursivo inicial e construção de nós sintáticos.
- `src/v3/compiler/host.nys`: contrato dos intrinsics mínimos necessários ao frontend.
- `src/compiler/`: geração experimental 0.2, mantida separada durante a migração.
- `docs/SPEC-0.3.md`: gramática e modelo atual.
- `apps/studio/`: fonte do Nyson Studio e contratos de plataforma escritos em Nyson.

O CI executa testes do lexer, parser, semântica, IR, VM e pipeline experimentais `compiler.v3_*`, além dos testes do Stage 0. O frontend separado em `src/v3/compiler/` ainda não está integrado ao compilador executável principal. O compilador 0.3 não é completo nem self-hosted: faltam resolução semântica abrangente, cobertura total da gramática, módulos vinculados no pipeline executável e geração/execução completa de bytecode. O runtime 0.3 também é parcial; não implementa ainda todo o modelo de concorrência, suspensão, capabilities e efeitos da especificação. O bootstrap nativo é somente a etapa inicial de execução, não substitui o compilador Nyson.

## Nyson Studio

O Studio está sendo reconstruído com uma regra explícita: a interface declarativa, o estado, os eventos, o editor e a lógica de projeto devem ser Nyson. O host Android em Kotlin é uma ponte de plataforma limitada: inicia o executável Stage 0, traduz os registros de UI em views Android e encaminha teclado, seletor de pastas e acesso a arquivos. O workflow `.github/workflows/nyson-studio-apk.yml` compila APKs de teste com binários Stage 0 ARM64 e x86_64 e fontes Nyson empacotados. Os testes de protocolo e compilação do APK passam; o smoke test no emulador ainda está sendo corrigido. Esse APK de teste não representa o runtime 0.3 completo nem um Studio pronto. O botão de execução de projetos permanece desabilitado até que o compilador e runtime reais estejam integrados.

Consulte [o estado do Studio](apps/studio/README.md), o [plano de reconstrução](apps/studio/REBUILD-PLAN.md) e a [arquitetura Android/Termux](docs/STUDIO-ANDROID.md).

## Documentos

- [Especificação Nyson 0.3](docs/SPEC-0.3.md)
- [Semântica de execução 0.3](docs/SEMANTICS-0.3.md)
- [Detecção da linguagem Nyson no GitHub](docs/GITHUB-LANGUAGE-DETECTION.md)
- [Especificação anterior 0.2](docs/SPEC-0.2.md)
- [Manual em português](MANUAL.md)
- [Manual em inglês](MANUAL_EN.md)
- [Bootstrap e self-hosting](docs/BOOTSTRAP.md)
- [Arquitetura](docs/ARCHITECTURE.md)
- [Roadmap](docs/ROADMAP.md)

## Regras do projeto

1. Código de aplicação e ferramentas de alto nível são Nyson.
2. Não transpilar programas para Python ou JavaScript.
3. Intrinsics nativos são poucos, documentados e testáveis.
4. Recursos planejados não são anunciados como prontos.

Licença MIT. Consulte [LICENSE](LICENSE).
