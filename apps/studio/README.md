# Nyson Studio — Android / Termux

O Nyson Studio será o IDE oficial para criar, editar, verificar e executar projetos `.nys` no Android e no Termux.

## Regra de implementação

**A interface, a lógica, os estados, os eventos, o editor, o explorador de projetos e as ferramentas do Studio devem ser escritos em Nyson.** Não será usado Kotlin, Java, Flutter, Dart, Python, JavaScript ou HTML como implementação substituta do produto.

Um bootstrap nativo mínimo poderá existir somente para iniciar o runtime e expor chamadas do sistema operacional que Nyson ainda não consegue realizar. Esse bootstrap não poderá conter telas, regras de negócio, gerenciamento de projetos ou lógica do editor.

## Estado real em 17/12/2026

- `studio.nys`: modelo de aplicação e eventos do Studio, em Nyson.
- `platform.nys`: contrato planejado dos intrinsics Android/Termux.
- O parser 0.3 ainda não executa o Studio.
- O runtime reativo 0.3, o renderizador de UI e os intrinsics Android ainda não existem.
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
