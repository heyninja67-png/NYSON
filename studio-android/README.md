# Nyson Studio Android — MVP 0.1.0

Primeiro host Android do Nyson Studio:
- Editor de texto .nys com fonte monoespaçada e numeração de linhas.
- Criação de arquivos e salvamento no espaço privado do aplicativo.
- Lista de arquivos do projeto local.
- Abertura e exportação pelo seletor de documentos do Android.
- Interface escura adaptada para telas pequenas.

## Limitações desta versão

O compilador/runtime Nyson ainda não tem build Android ARM64. Por isso, esta versão não oferece executar, verificar ou compilar código. Não há botões falsos para essas ações.

O host Android é Kotlin porque o runtime Nyson 0.3 ainda não consegue executar a aplicação do Studio nem implementar os intrinsics de sistema. Kotlin fica restrito à camada Android provisória. A lógica do Studio deverá migrar para apps/studio/studio.nys quando o runtime e os intrinsics estiverem prontos.

## Build

O workflow nyson-studio-android.yml gera o APK debug e publica-o como artifact do GitHub Actions. O APK só deve ser considerado disponível quando a execução do workflow terminar com sucesso.
