# NYSON

**Uma linguagem. Um jeito simples de criar qualquer coisa.**

Nyson é uma linguagem de programação de propósito geral. Está sendo construída para criar software de qualquer categoria: aplicativos, interfaces, ferramentas, jogos 2D/3D, animações, efeitos visuais, serviços web, APIs, servidores, bots, automações, utilitários, sistemas e aplicações de dados/IA.

Essa é a direção do projeto, não uma lista de recursos já concluídos. O estado real de cada recurso deve ser verificado no código e nos testes.

## Princípios

1. A lógica de produto, bibliotecas de alto nível e aplicações oficiais são escritas em Nyson.
2. Programas Nyson executam no compilador/runtime Nyson; não são transpilados para Python ou JavaScript.
3. Outras linguagens são temporárias apenas onde ainda são indispensáveis ao bootstrap, à ponte mínima do sistema operacional ou à infraestrutura de build/teste.
4. Nenhuma implementação temporária será removida antes de sua substituição Nyson passar testes equivalentes.
5. Não declarar um recurso pronto apenas porque sua API ou contrato foi escrito.

## Nyson 0.3

A direção 0.3 inclui Worlds (estado e processamento isolados), State (mutabilidade explícita e transacional), Flows (operações suspensíveis e concorrência estruturada), Events (comunicação tipada) e Capabilities (permissões explícitas para efeitos externos). O modelo reativo é parte da linguagem, não uma limitação a UI ou aplicações reativas.

## Estado técnico atual

- Existem módulos Nyson para lexer, parser, semântica, IR, pipeline, VM e runtime experimental.
- O subconjunto executável 0.3 ainda é parcial.
- O frontend ampliado em src/v3/compiler ainda não está totalmente integrado ao compilador executável.
- O compilador não é self-hosted completo.
- O runtime ainda não implementa toda a especificação de flows, concorrência, capabilities e efeitos.
- Stage 0 ainda usa um bootstrap C comprimido em bootstrap/native/stage0.c.gz.
- Android usa host C/NDK e uma ponte Java para SAF. O host ainda possui responsabilidades de UI/editor que precisam migrar para Nyson.
- Gradle, Android SDK/NDK, YAML e Shell são usados para construir e testar o software; não implementam a lógica do produto.

## Nyson Studio

O Nyson Studio deve ser um IDE profissional para Android e desktop, com identidade visual própria e fluxo inspirado em editores como VS Code. Interface, layout, temas, navegação, editor, projetos, comandos, diagnósticos, animações e lógica de produto devem ser Nyson.

O APK atual é um bootstrap experimental, não o Studio final. A compilação do APK foi concluída em uma execução anterior, mas o teste de instalação e abertura no emulador não teve conclusão confirmada. O host C ainda desenha e mantém estado do editor; portanto a migração para um host mínimo continua pendente.

## Próximos marcos

1. Completar e integrar frontend, semântica, bytecode e VM 0.3.
2. Provar execução de programas Nyson no runtime próprio.
3. Migrar renderer, input, cursor, seleção e editor do host Android para Nyson.
4. Reduzir o host a ciclo de vida, superfície, eventos e intrinsics inevitáveis.
5. Integrar UI, animação e efeitos 2D ao runtime real.
6. Provar self-hosting e remover o bootstrap temporário por substituição testada.
7. Expandir a biblioteca padrão e os backends multiplataforma.

Consulte docs/SPEC-0.3.md, docs/ROADMAP.md, docs/STUDIO-NATIVE-NYSON-MIGRATION.md e apps/studio/README.md.

**Regra final:** Nyson deve ser capaz de criar tudo; nenhuma outra linguagem deve implementar a lógica do produto. Exceções de bootstrap e infraestrutura são explícitas e temporárias.