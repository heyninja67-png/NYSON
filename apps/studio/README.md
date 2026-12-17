# Nyson Studio — Android / Termux

Nyson Studio é o IDE oficial para trabalhar com projetos .nys no Android e, futuramente, no Termux.

## Estado em 17/12/2026

O repositório agora contém um primeiro host Android em studio-android/ e o workflow .github/workflows/nyson-studio-android.yml. O MVP 0.1 foi planejado para oferecer editor monoespaçado, numeração de linhas, criação, abertura, lista local e salvamento/exportação de arquivos .nys.

**A geração do APK ainda depende da conclusão do workflow.** Não considere o aplicativo pronto para instalação até o artifact ser publicado e testado em um aparelho.

## Limitações técnicas atuais

O compilador/runtime Nyson 0.3 ainda não executa o modelo reativo do Studio e não há build Android ARM64. Por isso, o primeiro host usa Kotlin/Android apenas como camada provisória de integração com a plataforma e ainda não executa, verifica ou compila programas Nyson. Essas ações não serão simuladas.

O objetivo arquitetural continua sendo migrar a lógica e a interface do Studio para Nyson assim que o runtime e os intrinsics estiverem implementados. A camada Android deverá permanecer mínima e restrita às APIs de sistema operacional.

## Próximas etapas

1. Validar o build e instalar o APK em Android real.
2. Melhorar edição: realce léxico Nyson, abas, busca e recuperação de rascunhos.
3. Definir e implementar runtime/compilador Nyson ARM64.
4. Conectar os intrinsics do host e migrar a lógica do Studio para Nyson.
5. Adicionar console e execução somente quando o runtime real estiver integrado.

O código-fonte conceitual do produto permanece em studio.nys e platform.nys.
