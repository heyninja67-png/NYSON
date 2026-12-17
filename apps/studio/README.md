# Nyson Studio — Android / Termux

O Nyson Studio será o IDE oficial para criar, editar, verificar e executar projetos `.nys` no Android e no Termux.

## Regra de implementação

**A interface, a lógica, os estados, os eventos, o editor, o explorador de projetos e as ferramentas do Studio devem ser escritos em Nyson.** Não será usado Kotlin, Java, Flutter, Dart, Python, JavaScript ou HTML como implementação substituta do produto.

Um bootstrap nativo mínimo poderá existir somente para iniciar o runtime e expor chamadas do sistema operacional que Nyson ainda não consegue realizar. Esse bootstrap não poderá conter telas, regras de negócio, gerenciamento de projetos ou lógica do editor.

## Estado real em 17/12/2026

- `studio.nys`: modelo principal de aplicação e eventos do Studio, em Nyson.
- `workspace.nys`: estado do projeto, lista de arquivos, abas e filtro, em Nyson.
- `shell.nys`: navegação, console, paleta de comandos e configurações, em Nyson.
- `theme.nys`: identidade visual e tokens de tema, em Nyson.
- `view_tree.nys`: árvore declarativa da tela principal (barra superior, explorador, editor, console e status), em Nyson.
- `app.nys`: entrada da aplicação, ciclo de vida, abertura de projetos, leitura e gravação de arquivos e roteamento de comandos.
- `editor.nys`: buffer, cursor, seleção, edição e estado de salvamento.
- `syntax_highlighting.nys`: classificação de tokens para realce de sintaxe usando o lexer Nyson 0.3.
- `diagnostics.nys`: lista estruturada de erros e avisos.
- `commands.nys`: registro de comandos e despacho de ações.
- `ui_runtime.nys`: modelo declarativo de nós e eventos de interface.
- `platform.nys`: contrato planejado dos intrinsics Android/Termux.
- O CI executa o parser Stage 0 sobre os 13 arquivos `.nys` do Studio e valida o grafo de 12 módulos usado por `app.nys`.
- `boot.nys` é um inicializador headless Nyson que executa `ApplicationStarted` e drena os efeitos de plataforma; ele não substitui o host Android gráfico.
- O runtime inicial de worlds cria estado, resolve propriedades derivadas, executa listeners, `when/otherwise`, `while`, `break`, `emit`, payloads de eventos, expressões de lista/objeto, chamadas de funções Nyson importadas e fila FIFO de efeitos de plataforma.
- O linker de módulos constrói automaticamente os namespaces importados e exporta worlds Nyson; o CI executa `apps/studio/boot.nys` como harness headless de inicialização real.
- A abertura de pastas, listagem, leitura e gravação de arquivos usa eventos de callback assíncronos definidos em Nyson. Os testes simulam as respostas do host e verificam o estado do editor e o salvamento confirmado.
- As chamadas a intrinsics ainda são apenas enfileiradas; falta o host Android que as execute, devolva callbacks e desenhe a árvore nativa. O executor de listeners ainda cobre apenas um subconjunto da linguagem e não substitui o runtime 0.3 completo.
- O artefato ARM64 atual é o executável CLI Stage 0, não um runtime Android integrado nem um APK.
- Os módulos de workspace, shell, tema, editor, diagnósticos, comandos, ciclo de vida e árvore visual são fontes Nyson. O contrato do renderizador está definido, mas a implementação executável do runtime/UI ainda não existe.
- O runtime reativo completo 0.3, o renderizador de UI e os intrinsics Android ainda não existem.
- Não existe APK Nyson Studio válido neste momento.
- O workflow de APK baseado em Kotlin foi removido do caminho oficial.

Os arquivos Kotlin do protótipo anterior foram retirados do branch principal. O histórico Git permanece disponível, mas aquele protótipo não é a implementação oficial.

## Arquitetura desejada

```
apps/studio/*.nys
    interface + editor + projetos + eventos
                 |
          Nyson bytecode
                 |
        Nyson runtime ARM64
                 |
      intrinsics de plataforma
          /             \
      Android          Termux
```

A camada de plataforma só fornece primitivas como desenho de views, teclado, ciclo de vida e acesso autorizado a arquivos. A composição da tela e as decisões de interação continuam em Nyson.

## Ordem de reconstrução

1. Fechar a gramática 0.3: módulos, imports, records, procedures e intrinsics.
2. Completar AST, diagnósticos e testes do parser.
3. Implementar verificação de tipos e efeitos.
4. Implementar bytecode 0.3 e runtime de worlds, state e events.
5. Implementar biblioteca de UI declarativa e despacho de eventos.
6. Implementar host mínimo Android ARM64 e intrinsics de arquivos/teclado/lifecycle.
7. Executar `studio.nys` no runtime Nyson dentro do Android.
8. Gerar APK e validar instalação, edição e salvamento em aparelho real.
9. Reutilizar o mesmo núcleo Nyson no Termux.

## Critério de conclusão

O Studio só será considerado nativo quando a interface e o comportamento forem carregados de arquivos `.nys` pelo runtime Nyson. Um APK que apenas contém um editor feito em outra linguagem não atende ao requisito.
