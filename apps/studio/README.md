# Nyson Studio — Android / Termux

Nyson Studio é o IDE oficial planejado para escrever, executar e organizar projetos `.nys` no Android. O mesmo projeto poderá ser aberto no Termux e no aplicativo gráfico.

## Experiência planejada

- Editor de código com realce de sintaxe Nyson, números de linha e abas.
- Explorador de arquivos e projetos.
- Console integrado para executar `nyson run`, `nyson check` e `nyson build`.
- Diagnósticos do compilador, navegação para linha/coluna e saída de build.
- Modelos de projetos para bots, APIs, sites, apps e jogos.
- Tema escuro e interface adaptada a telas pequenas.
- Nenhuma exigência de Python, Node.js ou JavaScript para escrever ou executar programas Nyson.

## Dois modos de uso

### APK Android

O APK será o editor gráfico e incluirá o runtime Nyson para Android. A interface, lógica do Studio e ferramentas de projeto serão implementadas em Nyson. O host Android fornecerá apenas intrinsics de sistema: desenho de tela, teclado, arquivos, permissões e ciclo de vida.

### Termux

O mesmo compilador será chamado pelo terminal:

    nyson version
    nyson check main.nys
    nyson run main.nys
    nyson build main.nys -o main.nyc

O pacote Termux deverá instalar o executável nativo Nyson para a arquitetura do aparelho. Não será necessário instalar Python ou Node.

## Estado real em 17/12/2026

**Ainda não existe APK do Nyson Studio para baixar.** O repositório ainda não tem runtime Android, compilador 0.3 executável, camada gráfica Android nem pipeline de APK. O Stage 0 atual gera artefato Linux x64, conforme `.github/workflows/stage0.yml`.

Os arquivos `*.nys` deste diretório são o início da implementação e o contrato do produto; não devem ser confundidos com um aplicativo instalável. O próximo bloqueio técnico é concluir o frontend e runtime executáveis, depois implementar o host Android e validar o APK em dispositivo.

## Princípio de implementação nativa

O código de produto do Studio será Nyson. Um pequeno host nativo Android é inevitável para integrar APIs do sistema operacional, mas não será usado para implementar a linguagem ou reescrever a lógica do editor em outra linguagem. O mesmo princípio vale para o host de terminal do Termux.
