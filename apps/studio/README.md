# Nyson Studio — Android / Termux

O Nyson Studio será o IDE oficial para criar, editar, verificar e executar projetos Nyson. O produto final deve ter interface profissional inspirada em editores como VS Code, com identidade visual própria, e toda a lógica de produto escrita em Nyson.

## Regra de implementação

**Interface, estado, navegação, editor, explorador, comandos, diagnósticos, renderer de alto nível, animações e ferramentas do Studio devem ser Nyson.** Não usar Kotlin, Java, Flutter, Dart, Python, JavaScript ou HTML como implementação substituta do produto.

Uma ponte mínima de plataforma pode permanecer temporariamente para ciclo de vida Android, janela/surface, eventos de toque e teclado, permissões, SAF e primitivas de sistema. Gradle, Android SDK/NDK, YAML e Shell são infraestrutura de build/teste, não lógica do Studio.

## Estado real verificado

- Os módulos de produto estão em arquivos Nyson em apps/studio/.
- O runner Nyson emite uma árvore/protocolo de UI e recebe eventos; isso ainda depende do bootstrap Stage 0.
- O Stage 0 é um bootstrap C comprimido, não o runtime Nyson 0.3 completo.
- O APK é empacotado com executáveis Stage 0 e módulos Nyson.
- O host Android atual é NativeActivity em C/NDK. Ele ainda interpreta protocolo, desenha elementos, mantém buffer do editor, cursor e seleção e trata parte do input. Isso excede a ponte mínima permitida e precisa migrar para Nyson.
- NysonSafBridgeActivity.java fornece o seletor SAF e operações de arquivos via APIs Android. Deve ser reduzida a adaptador mínimo quando as intrinsics Android equivalentes estiverem prontas.
- O compilador/runtime 0.3 ainda são parciais; Build/Run de projetos não deve ser anunciado como completo.
- A compilação APK passou em uma execução anterior, mas a instalação/abertura no emulador daquela execução não teve conclusão confirmada.

## Próxima fatia de migração — editor controlado por Nyson

A primeira substituição funcional deve migrar o caminho completo de edição, não apenas mover estruturas de dados:

1. O host recebe eventos Android brutos (toque, tecla, texto/composição e viewport) e os encaminha ao runner, sem calcular offsets nem editar texto.
2. Nyson mantém o buffer, cursor, âncora, seleção, foco, estado de composição e histórico.
3. Nyson processa inserir, apagar, mover cursor, selecionar, desfazer/refazer e emitir o novo estado visual.
4. O host apresenta comandos de desenho de baixo nível e devolve eventos; não interpreta ações do editor.
5. Testes de protocolo cobrem inserção, backspace, seleção/substituição, setas, Enter, Tab, Unicode/IME, rotação e buffer vazio antes de remover o caminho antigo em C.

**Não existe ainda essa fatia ponta a ponta.** O módulo `editor.nys` declara parte do modelo e eventos, mas o runner ainda não o instancia como autoridade do editor e o host C continua implementando a edição. Portanto, não contar o módulo isolado como migração concluída.

## Migração obrigatória

1. Integrar frontend 0.3, semântica, bytecode e VM reais.
2. Implementar despacho de intrinsics Android com ABI tipada e testes.
3. Mover desenho, layout, foco, hit-testing, cursor, seleção, buffer, edição e realce para módulos Nyson.
4. Manter no host apenas surface, ciclo de vida e encaminhamento bruto de eventos.
5. Reduzir Java SAF a seleção/autorização de diretório e chamadas Android inevitáveis; regras de workspace e arquivos ficam em Nyson.
6. Executar Studio e projetos reais no runtime Nyson ARM64.
7. Remover C/Java temporários apenas depois que substitutos Nyson passarem testes equivalentes e o APK funcionar em dispositivo real.

## Critério de conclusão

O Studio só será nativo em Nyson quando a UI e o comportamento forem carregados e executados pelo runtime Nyson, o host for apenas uma ponte mínima, o editor salvar arquivos reais e Build/Run executarem programas Nyson reais no Android.

**Não apagar bootstrap ou ponte de plataforma antes da substituição funcional. Não declarar concluído por apenas compilar o APK.**