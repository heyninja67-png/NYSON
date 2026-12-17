# Migração obrigatória: Nyson Studio nativo em Nyson

## Objetivo

Toda lógica de produto e composição visual do Studio deve ser executada por Nyson. O host Android não pode implementar editor, painéis, controles, navegação, layout de produto ou regras do workspace.

## Estado real

- O produto possui módulos .nys para app, editor, workspace, shell, comandos, diagnósticos, tema, árvore de views, runtime de UI e runner.
- O runner Nyson emite registros de UI e recebe eventos, mas executa sobre Stage 0.
- Stage 0 ainda é bootstrap C comprimido; não é o runtime Nyson 0.3 completo nem compilador self-hosted.
- O launcher Android é NativeActivity em C/NDK.
- O host C não mantém mais árvore de UI, nós, retângulos de layout, buffer do editor nem regras de hit-testing. Recebe apenas `DRAW_RECT`/`DRAW_TEXT` e rasteriza essas primitivas com EGL/GLES; não mantém buffer, glifos, seleção ou cursor do editor. Toques e teclas são encaminhados como eventos brutos; Nyson calcula alvo, foco, ações e edição. O host ainda mantém o processo/runtime, surface, primitivas de rasterização e ponte JNI/SAF.
- NysonSafBridgeActivity.java mantém o seletor/permissão SAF, operações de provedor por URI e primitivas de clipboard Android. A resolução de caminhos relativos foi removida; o workspace Nyson recebe e mantém URIs de arquivos. O clipboard não contém regra de edição: Nyson decide seleção, cópia, corte e inserção.
- Gradle, SDK/NDK, YAML e Shell permanecem como infraestrutura de build/teste; não são implementação de produto.

## Fronteira final permitida fora de Nyson

1. Inicialização do processo/runtime e ciclo de vida Android.
2. Criação e apresentação da surface nativa; o host recebe primitivas gráficas/frame já produzidos por Nyson.
3. Encaminhamento bruto de toque, teclado e IME.
4. Permissões, SAF e chamadas mínimas às APIs do sistema operacional.
5. Intrinsics de baixo nível, sem regras de produto.

O host não decide quais painéis existem, não cria controles do Studio, não implementa layout/editor, não mantém estado de produto e não faz syntax highlighting.

## Progresso verificável

- Editor: eventos de teclado encaminhados ao runtime Nyson; inserção, Backspace/Delete, setas, Home/End, navegação por palavra, navegação vertical com coluna preferida e seleção com Shift tratados no estado Nyson. Undo/redo de um nível é mantido no estado Nyson; histórico multi-etapas ainda falta. Ctrl+C/Ctrl+X/Ctrl+V são decididos por Nyson e usam apenas primitivas Android de clipboard.
- Caret e interação: coordenadas brutas do toque são encaminhadas; Nyson usa a geometria calculada pelo renderer para localizar o editor, posicionar o cursor e despachar ações dos botões.
- Renderer: Nyson percorre a árvore e o layout, calcula visibilidade e emite frames com comandos `DRAW_RECT`/`DRAW_TEXT`; o host só rasteriza. O editor também emite texto, seleção e caret como os mesmos comandos genéricos de desenho Nyson.
- Testes de protocolo verificam edição, undo/redo de um nível, navegação vertical e horizontal, seleção, clipboard, foco, frames de desenho e ausência de estado de UI/editor no host. Os testes Stage 0 também verificam a coluna preferida e os efeitos de clipboard.
- Ainda faltam histórico multi-etapas, IME/composição Unicode robusta, renderização de texto Unicode/fontes reais, clipping/scroll e acessibilidade. O runtime Stage 0 ainda não foi substituído pelo runtime 0.3 self-hosted.
- O APK da revisão atual ainda precisa concluir build, instalação e smoke test no emulador Android.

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
- SAF usa URIs opacas e streams no adaptador Java; navegação e criação do arquivo são comandadas por eventos Nyson.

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