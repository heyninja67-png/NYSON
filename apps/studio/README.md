# Nyson Studio — Android / Termux

O Nyson Studio será o IDE oficial para criar, editar, verificar e executar projetos `.nys` no Android e no Termux.

## Regra de implementação

**A interface, a lógica, os estados, os eventos, o editor, o explorador de projetos e as ferramentas do Studio devem ser escritos em Nyson.** Não será usado Kotlin, Java, Flutter, Dart, Python, JavaScript ou HTML como implementação substituta do produto.

Um bootstrap nativo mínimo poderá existir somente para iniciar o runtime e expor chamadas do sistema operacional que Nyson ainda não consegue realizar. Esse bootstrap não poderá conter telas, regras de negócio, gerenciamento de projetos ou lógica do editor.

## Estado real em 17/12/2026

- Os módulos do produto continuam escritos em Nyson: `app.nys`, `studio.nys`, `workspace.nys`, `shell.nys`, `editor.nys`, `commands.nys`, `diagnostics.nys`, `theme.nys`, `view_tree.nys`, `ui_runtime.nys` e `syntax_highlighting.nys`.
- O CI executa o parser Stage 0 sobre os fontes Nyson, valida o grafo de módulos e testa o runtime de worlds e o fluxo de eventos do Studio.
- `runner.nys` carrega a aplicação Nyson, emite a árvore declarativa como registros `NODE/PROP` e recebe eventos `EVENT/QUIT`. Os testes cobrem abertura de projeto, listagem, leitura, edição, salvamento e criação de arquivo.
- `apps/studio/android` ainda contém um host Kotlin maior do que o limite desejado: além de iniciar o Stage 0, ele cria e atualiza views, implementa partes do editor, lista de arquivos e realce visual. Portanto, **o host atual ainda não é mínimo** e o Studio ainda não atende ao requisito de implementação nativa em Nyson. A migração precisa mover essas decisões e componentes para módulos Nyson e deixar no Android somente o adaptador de janela, entrada, teclado, ciclo de vida, permissões e filesystem autorizado.
- O workflow `nyson-studio-apk.yml` compila os executáveis Stage 0 ARM64 e x86_64, empacota os módulos Nyson e gera o APK. A compilação Gradle do APK já passou; a instalação e o smoke test do emulador ainda precisam concluir com sucesso.
- O Stage 0 que está dentro do APK é o bootstrap CLI C, não o runtime/VM Nyson 0.3 completo. O runtime de worlds e o executor de listeners cobrem apenas um subconjunto da linguagem.
- O editor nativo já recebe texto, encaminha alterações para estado Nyson e aplica realce lexical tolerante (palavras-chave, controle, strings, números, comentários e operadores) calculado pelo runner Nyson. O host também implementa lista de arquivos e gravação via `DocumentFile`. A integração completa do módulo `syntax_highlighting.nys`, diagnósticos visuais, console funcional e execução/build de projetos ainda falta.
- O botão de execução permanece desabilitado intencionalmente até que o compilador e o runtime 0.3 possam executar projetos de forma real. O APK não deve ser chamado de Studio 0.3 completo ou pronto para produção.

## Migração obrigatória para Nyson nativo

A implementação atual é uma etapa de bootstrap, não a arquitetura final. Não considerar o Studio concluído enquanto qualquer regra de produto ou componente visual concreto permanecer implementado em Kotlin. O contrato de aceitação está em `docs/STUDIO-NATIVE-NYSON-MIGRATION.md`.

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
