# Migração obrigatória: Nyson Studio nativo em Nyson

## Objetivo

O produto final deve ser implementado em Nyson. Não basta que os arquivos de tela tenham extensão `.nys`: o runtime Nyson precisa executar a lógica e a composição visual, e o host Android não pode implementar o editor, o explorador, os controles ou regras de produto.

## Progresso verificado

- [x] Layout engine e hit-testing básico declarados em `apps/studio/renderer.nys`.
- [x] O renderer calcula retângulos em Nyson e emite registros `LAYOUT` planos pelo protocolo.
- [x] O runtime recebe `ApplicationViewportChanged` e recalcula o layout para as dimensões recebidas.
- [x] O host atual consome os registros `LAYOUT` para dimensionar as views existentes; essa aplicação ainda está em Kotlin e é apenas uma ponte transitória.
- [x] O teste de protocolo verifica o layout inicial e um redimensionamento simulado de 1280×720 para 960×540.
- [ ] Renderer gráfico nativo Nyson, independente de widgets Kotlin.
- [ ] Editor Nyson integrado a cursor, seleção, IME e desenho de texto.
- [ ] Host Android mínimo em C/NDK e remoção de `MainActivity.kt`/plugin Kotlin.
- [ ] Intrinsics Android reais, SAF, execução Build/Run completa e teste de uso real em ARM64.

## Diagnóstico do estado atual

O `MainActivity.kt` atual ainda:
- interpreta o protocolo e cria views Android específicas (`TextView`, `Button`, `EditText`, `ScrollView`);
- implementa layout e associação de propriedades;
- implementa lista de arquivos e comportamento visual do editor;
- aplica realce de sintaxe com spans Android;
- coordena seleção de arquivos e gravação.

Isso é mais do que uma ponte mínima. O percentual Kotlin alto no GitHub é, portanto, um sinal real de que a migração não terminou. Não declarar o Studio nativo enquanto essa implementação existir.

## Fronteira final permitida

O host Android poderá conter somente:
1. inicialização do processo/runtime Nyson e encaminhamento de stdout/stdin;
2. ciclo de vida da Activity e configuração da janela;
3. adaptador de entrada física/toque e teclado virtual;
4. permissões e Storage Access Framework (SAF);
5. primitivas gráficas de baixo nível (surface/canvas) e apresentação de frames produzidos pelo renderer Nyson;
6. APIs de sistema que ainda não existam como intrinsics Nyson.

O host não poderá decidir qual painel aparece, criar botões do Studio, implementar o editor, montar listas de arquivos, colorir tokens, validar projetos, executar comandos ou manter estado de produto.

## Migração em ordem obrigatória

### 1. Runtime e ABI de intrinsics
- Implementar despacho real de intrinsics no runtime 0.3.
- Registrar funções Android por assinatura e validar tipos/argumentos.
- Adicionar testes de contrato para chamadas, erros, callbacks e ciclo de vida.
- Não tratar declarações `intrinsic` como implementadas apenas porque o parser as aceita.

### 2. Renderer Nyson
- Implementar em Nyson a árvore de layout, medidas, estilos, hit-testing, foco, seleção, rolagem e estados visuais.
- O renderer deve produzir uma lista de primitivas de desenho e regiões interativas.
- O host recebe apenas primitivas/frame e devolve eventos de toque/teclado; não cria controles de produto.
- Testar árvore, layout e hit-testing sem Android usando backend determinístico.

### 3. Editor Nyson
- Buffer, cursor, seleção, edição, undo/redo, navegação, realce, diagnósticos e teclado de edição ficam em Nyson.
- O Android fornece apenas eventos de entrada, IME e superfície de desenho.
- Testes devem cobrir edição, Unicode, seleção, múltiplas linhas e strings incompletas.

### 4. Workspace e ferramentas
- Explorador, abrir/criar/salvar arquivos, busca, paleta de comandos, console, configurações e navegação são estado e lógica Nyson.
- SAF fica restrito à seleção/autorização de diretório e operações de arquivo via intrinsics.

### 5. Execução integrada
- Build e Run chamam o compilador/bytecode/VM 0.3 real.
- Não habilitar Run com stub, simulação ou resposta fixa.
- Executar um projeto de teste no Android ARM64 e validar saída e erros reais.

### 6. Remoção do host de UI
- Apagar criação de widgets específicos, lista visual de arquivos, spans de syntax highlighting e regras de layout em Kotlin.
- Reduzir Kotlin ao adaptador enumerado na fronteira final.
- Atualizar o README com contagem/escopo real, não promessas.

## Critérios objetivos de conclusão

- Toda lógica e composição do Studio está em módulos `.nys`.
- O runtime ARM64 executa esses módulos e suas intrinsics Android reais.
- Kotlin contém somente a ponte de plataforma permitida.
- O APK instala e abre em Android ARM64.
- O editor edita e salva arquivos reais; diagnósticos aparecem; Build e Run executam um programa Nyson real.
- CI inclui testes headless e smoke test no Android.
- Nenhuma etapa pode ser marcada como concluída apenas por compilar o APK.

## Regra de honestidade

Até todos os critérios acima passarem, o nome correto é **bootstrap Android do Nyson Studio**, não Nyson Studio nativo completo.
