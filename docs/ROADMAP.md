# Roadmap Nyson

## Etapa A — Fundação self-hosted
- Fechar a gramática 0.3 e separar o frontend experimental 0.2.
- Tornar lexer/parser executáveis e cobertos por testes.
- Implementar AST, tipos, efeitos e bytecode 0.3.
- Completar VM e ABI para Linux e Android arm64.
- Criar testes Nyson executados pela VM.

## Etapa B — Self-hosting
- Compilar o compilador com Stage 0.
- Compilar novamente com a versão gerada.
- Comparar bytecode/builds e publicar hashes.
- Remover dependências de outras linguagens do fluxo de instalação.

## Etapa C — Linguagem profissional
- Sistema de módulos e pacotes.
- Tipos opcionais, diagnósticos e debugger.
- Async/await e concorrência.
- Ferramentas de formatação e documentação.

## Etapa D — Ecossistema universal
- Discord e integrações de bots.
- Web, HTTP, servidores e APIs.
- Apps desktop e Android.
- Jogos 2D/3D.
- Dados, bancos e automação de sistema.

## Etapa E — Nyson Studio e versão 1.0
- Editor oficial Android e desktop.
- CLI para Termux usando o mesmo runtime do APK.
- Extensões e depurador.
- Runtime empacotado por sistema operacional.
- Especificação estável e compatibilidade.

## Nyson Studio Android — situação
A arquitetura e os primeiros arquivos Nyson estão em apps/studio/. Ainda não existe APK. O Stage 0 atual gera somente Linux x64. A próxima dependência é concluir o compilador/VM e o host Android arm64 antes de empacotar um aplicativo real.
