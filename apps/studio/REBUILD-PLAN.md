# Nyson Studio — plano de reconstrução nativa

Este documento transforma a regra de produto em critérios técnicos verificáveis. O Studio não será considerado implementado só porque existe um editor que abre arquivos `.nys`.

## Princípio

O código-fonte que define a aplicação deve ser Nyson. A aplicação deve ser interpretada/compilada pelo runtime Nyson. O host Android só oferece primitivas de sistema operacional.

## Inventário do que existe

| Parte | Situação |
|---|---|
| Modelo de estado/eventos do Studio | Fontes Nyson em `studio.nys`, `app.nys`, `workspace.nys`, `shell.nys`, `editor.nys`, `commands.nys` e `diagnostics.nys` |
| Árvore declarativa de UI | `view_tree.nys` |
| Contrato de renderização e eventos UI | `ui_runtime.nys` e intrinsics em `platform.nys` |
| Fluxo Nyson de abrir projeto/arquivo, criar e salvar | Executado pelo world Nyson; testado com callbacks de host e persistência SAF no host Android |
| Contrato de plataforma | Intrinsics declarados em `platform.nys`; host Android implementa o subconjunto atual |
| Lexer 0.3 | Implementação inicial em Nyson; ainda não integrada ao runtime Android |
| Parser 0.3 | Implementação inicial; gramática e semântica incompletas |
| AST/verificador de tipos | AST inicial; verificador de tipos completo ainda falta |
| Bytecode/runtime 0.3 | Pipeline/VM experimental em Stage 0; runtime completo não concluído |
| Renderizador UI nativo | Host Android cria views nativas a partir de NODE/PROP emitidos pelo runner Nyson; layout e componentes ainda são um subconjunto |
| Runtime Android ARM64 | Executável Stage 0 ARM64 compilado; ainda não é a VM/bytecode Nyson 0.3 |
| APK Studio | Workflow Gradle gera APK e roda smoke test no emulador; instalação e UI precisam passar para aprovar a distribuição |

## Fases e critérios de aceite

### 1. Frontend 0.3 completo

- Suportar módulos, imports, records, procedures, intrinsics e expressões de chamada.
- Emitir AST estável com posição de origem em cada nó.
- Rejeitar sintaxe inválida com diagnóstico de linha/coluna, sem travar.
- Testar lexer e parser com fixtures válidas e inválidas.
- Fazer o parser analisar os próprios arquivos `.nys` do Studio.

**Aceite:** CI compila e testa os fontes do Studio usando o frontend 0.3 real.

### 2. Semântica e runtime

- Resolver símbolos e imports.
- Verificar tipos, argumentos, retornos e capabilities.
- Definir bytecode versionado e verificador de bytecode.
- Executar procedures e o modelo de worlds/state/events.
- Isolar falhas e impedir que efeitos externos sejam repetidos automaticamente.

**Aceite:** exemplos Nyson executam em runtime próprio, sem transpilar para outra linguagem.

### 3. UI declarativa Nyson

- Descrever árvores de UI com elementos Nyson.
- Implementar layout, texto, botões, campos de edição, listas, abas e painéis.
- Associar eventos de UI aos eventos/listeners do mundo.
- Implementar foco, cursor, seleção, teclado e acessibilidade.
- Reutilizar o lexer Nyson para realce de sintaxe e diagnósticos.

**Aceite:** uma tela de demonstração é criada inteiramente por código `.nys` e recebe eventos Nyson.

### 4. Host Android ARM64

- Compilar o runtime para ARM64 Android.
- Criar um bootstrap mínimo para iniciar o runtime e expor intrinsics.
- Implementar acesso seguro a arquivos, teclado, lifecycle e renderização.
- Não implementar telas, navegação ou lógica do editor no host.

**Aceite:** o host abre um arquivo `.nys` de aplicação e delega toda a UI ao runtime.

### 5. Nyson Studio

- Abrir/criar projetos e arquivos.
- Editor com abas, linhas, realce, busca e autosave.
- Explorador de arquivos.
- Console e diagnósticos conectados ao runtime real.
- Run/check/build só aparecem quando as operações estiverem realmente implementadas.

**Aceite:** `apps/studio/studio.nys` controla o comportamento e a interface em dispositivo Android real.

### 6. Distribuição

- Empacotar runtime, biblioteca e fontes Nyson do Studio.
- Criar workflow de APK apenas depois de existir um host ARM64 real.
- Testar instalação, abertura, teclado, edição e persistência.
- Publicar APK/artifact somente após validação.

## Regras anti-falsificação

- Não usar Kotlin/Java/Flutter/Dart/JS/Python/HTML como substitutos da aplicação.
- Não chamar um protótipo de editor de Nyson Studio nativo.
- Não adicionar botões de execução que apenas escrevem mensagens.
- Não declarar compilador/runtime Android pronto sem build ARM64 e teste real.
- Manter Stage 0 e seu workflow isolados até uma migração deliberada e coberta por testes.
