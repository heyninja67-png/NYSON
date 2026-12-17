# Migração obrigatória: Nyson Studio nativo em Nyson

## Objetivo

Toda lógica de produto e composição visual do Studio deve ser executada por Nyson. O host Android não pode implementar editor, painéis, controles, navegação, layout de produto ou regras do workspace.

## Estado real

- O produto possui módulos .nys para app, editor, workspace, shell, comandos, diagnósticos, tema, árvore de views, runtime de UI e runner.
- O runner Nyson emite registros de UI e recebe eventos, mas executa sobre Stage 0.
- Stage 0 ainda é bootstrap C comprimido; não é o runtime Nyson 0.3 completo nem compilador self-hosted.
- O launcher Android é NativeActivity em C/NDK.
- O host C ainda interpreta parte do protocolo de UI, mantém nós/retângulos, desenha fundos e rasteriza primitivas EGL/GLES, além de identificar o alvo de toque. Ele já não mantém o buffer do editor nem implementa inserção, exclusão, movimento do cursor ou cálculo do offset do toque. O host encaminha teclas e coordenadas; Nyson atualiza buffer/cursor/seleção e o runner emite comandos `EDITOR_GLYPH`/`EDITOR_CURSOR` com posições calculadas por Nyson. A remoção do restante da árvore de UI, hit-testing de controles e layout nativo ainda está pendente.
- NysonSafBridgeActivity.java implementa seletor SAF, listagem e operações de arquivos via DocumentFile/ContentResolver. Deve ser reduzida a adaptador Android mínimo, com lógica de workspace em Nyson.
- Gradle, SDK/NDK, YAML e Shell permanecem como infraestrutura de build/teste; não são implementação de produto.

## Fronteira final permitida fora de Nyson

1. Inicialização do processo/runtime e ciclo de vida Android.
2. Criação e apresentação da surface nativa; o host recebe primitivas gráficas/frame já produzidos por Nyson.
3. Encaminhamento bruto de toque, teclado e IME.
4. Permissões, SAF e chamadas mínimas às APIs do sistema operacional.
5. Intrinsics de baixo nível, sem regras de produto.

O host não decide quais painéis existem, não cria controles do Studio, não implementa layout/editor, não mantém estado de produto e não faz syntax highlighting.

## Progresso verificável

- Editor: eventos de teclado encaminhados ao runtime Nyson; inserção, Backspace, setas e seleção com Shift tratados no estado Nyson.
- Caret: coordenadas brutas do toque são encaminhadas; Nyson calcula o offset usando a geometria do editor.
- Desenho do editor: o runner emite glifos e coordenadas do cursor; o host rasteriza essas primitivas sem percorrer o buffer.
- Testes de protocolo verificam edição por teclado, posicionamento do caret e emissão de primitivas de desenho.
- Ainda faltam undo/redo, navegação vertical e por palavra, seleção visual, IME/composição Unicode robusta, migração do hit-testing/layout da UI e redução da ponte SAF.
- O APK desta revisão ainda precisa concluir build, instalação e smoke test no emulador Android.

## Migração obrigatória

### 1. Runtime e ABI
- Integrar o frontend 0.3 executável.
- Implementar despacho real de intrinsics com validação de tipos/argumentos.
- Implementar bytecode versionado, verificador, VM, erros e callbacks.
- Testar chamadas e falhas sem Android.

### 2. Renderer Nyson
- Implementar layout, texto, paths, imagens, composição, hit-testing, foco, scroll e estados em Nyson.
- Criar backend headless determinístico para testes.
- O host recebe apenas comandos de baixo nível ou frames e devolve eventos brutos.

### 3. Editor Nyson
- Buffer, cursor, seleção, edição, undo/redo, navegação, Unicode, realce e diagnósticos em Nyson.
- Android fornece apenas eventos de entrada, IME e surface.

### 4. Workspace e ferramentas
- Explorador, abas, abrir/criar/salvar, busca, paleta de comandos, console, configurações e navegação em Nyson.
- SAF apenas seleciona/autorização de diretório e expõe operações de sistema via intrinsics.

### 5. Execução
- Build/Run usam compilador, bytecode e VM Nyson reais.
- Testar um projeto Nyson real em Android ARM64 e verificar saída, erros e persistência.

### 6. Remoção de implementações temporárias
- Migrar uma responsabilidade por vez, com testes equivalentes.
- Só então remover código C/Java antigo e dependências que deixaram de ser usadas.
- Não apagar Stage 0 ou SAF prematuramente: isso quebraria a execução ou acesso aos arquivos.

## Critérios de conclusão

- Toda lógica e composição do Studio em módulos Nyson.
- Runtime ARM64 executa esses módulos e intrinsics Android reais.
- C/Java limitados à ponte mínima de plataforma.
- APK instala e abre em Android ARM64.
- Editor edita/salva arquivos reais; diagnósticos aparecem; Build/Run executam programa Nyson real.
- CI cobre testes headless e smoke test Android.

Até todos os critérios passarem, o APK deve ser chamado de bootstrap experimental do Nyson Studio, não de Studio nativo completo.