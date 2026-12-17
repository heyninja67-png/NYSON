# Nyson Studio nativo para Android e Termux

## Objetivo

Construir um IDE cujo produto — interface, editor, explorador, console, gerenciamento de projetos, estado e eventos — seja escrito em Nyson e executado pelo runtime Nyson. Android e Termux compartilham o mesmo núcleo.

## Arquitetura obrigatória

```
apps/studio/*.nys
  UI + editor + projetos + estado + eventos
                 |
          Nyson bytecode 0.3
                 |
       Nyson runtime ARM64
                 |
     intrinsics mínimos do host
          /              \
      Android           Termux
```

Não usar Kotlin, Java, Flutter, Dart, Python, JavaScript ou HTML para implementar a interface ou a lógica do Studio. Um bootstrap nativo pequeno só será permitido para inicialização do runtime e chamadas de sistema operacional ainda não disponíveis em Nyson.

## Situação verificada

- O Stage 0 existente é um bootstrap C compactado, construído para Linux x64 e também cross-compilado como executável Android ARM64 pelo workflow. O artefato Android é apenas o CLI de bootstrap; não é o runtime Nyson 0.3 nem um APK Studio.
- O subconjunto executável `src/compiler/v3_*` é testado no Stage 0: lexer, parser, análise semântica inicial, IR e VM, incluindo chamadas com parâmetros, `if/else` e `while`.
- O parser Stage 0 agora preserva declarações `module`/`use`, aceita essas declarações sem ponto e vírgula e reconhece assinaturas `intrinsic` terminadas por quebra de linha.
- O AST executável registra linha/coluna em declarações e membros de world.
- A análise semântica inicial valida nomes duplicados de estado/evento, inicializadores de state e referências de eventos em listeners.
- `src/runtime/v3_worlds.nys` cria instâncias, inicializa values/states, resolve propriedades derivadas, executa listeners com atribuições, variáveis locais, `when/otherwise`, `if/else`, `while`, `break`, `yield`, `return`, `emit`, payloads de eventos, expressões de lista/objeto e fila FIFO de efeitos de plataforma. Chamadas a intrinsics importados são registradas como efeitos destinados ao host.
- O executor suporta eventos emitidos em cadeia e o CI testa o fluxo da interface até o picker de projetos, respostas assíncronas de listagem/leitura/gravação e confirmação/falha de salvamento.
- `worlds.link_imports` vincula automaticamente os aliases de imports do app, exporta worlds Nyson e reconhece `nyson.studio.platform` como namespace de intrinsics do host.
- `apps/studio/boot.nys` é um harness headless em Nyson. O CI carrega o grafo, vincula os módulos, executa o listener real `ApplicationStarted` e drena os efeitos de plataforma em ordem determinística.
- `apps/studio/runner.nys` implementa um protocolo interativo por linhas (EVENT/QUIT), executado pelo Stage 0 no CI e pelo host Android. Ele serializa a árvore Nyson como registros NODE/PROP e expõe solicitações de arquivos/picker ao processo host.
- `apps/studio/android` contém o host Android mínimo: inicia o executável Stage 0 empacotado, converte NODE/PROP em views nativas, encaminha ações/toques como eventos Nyson, exibe teclado e usa o seletor SAF para listar, ler e gravar arquivos. O host também encaminha eventos de lifecycle e evita duplicar nós quando a árvore é renderizada novamente.
- O runner Nyson emite spans léxicos tolerantes para palavras-chave, controle, strings (inclusive incompletas), números, comentários e operadores. O host aplica as cores ao `EditText` sem substituir o texto nem mover o cursor; o teste de protocolo valida os spans.
- O host de arquivos resolve novos arquivos Nyson dentro da pasta escolhida via `DocumentFile`; a criação física ocorre no primeiro salvamento.
- `tests/studio/run-host-protocol.sh` verifica o fluxo de abertura de projeto e o pedido de listagem de arquivos através do protocolo.
- O executor de listeners cobre apenas um subconjunto da gramática Nyson 0.3; não deve ser confundido com o runtime completo. O host Android executa atualmente o protocolo de UI/arquivos, mas ainda faltam cobertura integral da gramática, bytecode/runtime 0.3 completo e integração do compilador 0.3.
- O CI analisa os 13 arquivos reais do Studio, valida o grafo de módulos e executa os testes do runtime. Isso ainda não compila nem executa a interface nativa Android.
- O frontend ampliado em `src/v3/compiler/*` está escrito em Nyson, mas ainda não está integrado ao Stage 0. Ele é distinto do subconjunto executável `src/compiler/v3_*`.
- A gramática/semântica ainda não está completa: faltam resolução e vinculação de símbolos entre módulos, AST completa de campos e declarations, verificação de tipos/efeitos e integração executável dos recursos de worlds/state/events.
- O runtime de worlds está em estágio inicial: cria instâncias, inicializa/atualiza state e enfileira entregas com o AST do listener. A execução dos corpos dos listeners, integração de intrinsics e runtime reativo completo ainda faltam.
- O contrato Android em `apps/studio/platform.nys` é uma especificação, não uma API executável.
- O modelo do produto está em `apps/studio/studio.nys`.
- O workflow `nyson-studio-apk.yml` compila o host Android e empacota o Stage 0 para ARM64 e x86_64 com as fontes Nyson. Uma execução já compilou o APK; a validação de inicialização e da hierarquia visual no emulador ainda precisa concluir com sucesso antes de considerar o APK aprovado.
- O workflow que construía um editor Kotlin foi removido. Ele não será usado para declarar o Studio pronto.

## Plano técnico

### Fase 1 — Linguagem suficiente para o Studio
1. Completar a gramática e o parser para módulos, imports, records, procedures, intrinsics e chamadas.
2. Criar AST estável, diagnósticos com linha/coluna e testes de regressão.
3. Implementar verificador de tipos, resolução de símbolos e validação de capacidades.

### Fase 2 — Runtime Nyson
1. Definir bytecode 0.3 versionado.
2. Implementar execução de procedures, worlds, state e eventos.
3. Implementar erros, limites de memória e cancelamento.
4. Integrar o frontend 0.3 ao pipeline CI sem quebrar o Stage 0 existente.

### Fase 3 — Interface Nyson
1. Definir uma árvore declarativa de UI em Nyson.
2. Implementar layout, texto, botões, campos, listas, abas, painéis e editor.
3. Conectar eventos da UI aos listeners Nyson.
4. Implementar realce léxico e diagnósticos usando o próprio lexer.

### Fase 4 — Android e Termux
1. Compilar o runtime para Android ARM64.
2. Implementar somente intrinsics de plataforma: janela, renderização de views, teclado, ciclo de vida e arquivos.
3. Executar `apps/studio/studio.nys` sem uma segunda implementação da aplicação.
4. Disponibilizar CLI Termux usando o mesmo compilador e runtime.

### Fase 5 — APK
1. Empacotar runtime ARM64, biblioteca Nyson e fontes do Studio.
2. Gerar APK em GitHub Actions.
3. Testar instalação, abertura, edição, teclado, criação de projeto e persistência em Android real.
4. Publicar artifact somente após testes concluídos.

## Critérios de aceite

- A tela principal é criada a partir de código Nyson.
- Os botões e interações disparam eventos Nyson.
- O explorador e o editor são controlados por estado Nyson.
- Abrir/salvar usa intrinsics mínimos de arquivos, chamados pela aplicação Nyson.
- Nenhuma lógica de produto está duplicada em Kotlin/Java/Dart/JS.
- O APK executa o mesmo núcleo de linguagem disponível no Termux.

## Proteção do Stage 0

O Stage 0 e seu workflow Linux x64 devem continuar isolados. A implementação Android não pode alterar silenciosamente a ABI, os testes ou os artefatos já validados do bootstrap.
