# Bootstrap e self-hosting da Nyson

Uma linguagem precisa de um primeiro executável para iniciar seu próprio compilador. Sem isso, existe uma dependência circular: o compilador está escrito em Nyson, mas Nyson ainda precisa de um compilador para ser executada.

## Requisito técnico inevitável

Do zero absoluto, não é possível executar um programa sem alguma base já executável: processador, sistema operacional, máquina virtual ou binário nativo. Até uma linguagem self-hosted começa com um bootstrap. Isso não significa que o programador precise usar outra linguagem.

## Regra do projeto

- Compilador, biblioteca padrão, ferramentas, testes e exemplos serão código Nyson (.nys).
- O usuário escreverá todos os projetos em Nyson.
- Não haverá transpiler que converte os programas do usuário para Python ou JavaScript.
- O produto final não exigirá Python ou Node.js instalados.
- A VM Stage 0 será um pequeno executável nativo por plataforma. Ela executa bytecode Nyson e fornece só operações básicas de memória, arquivos, terminal e processo.
- O código de alto nível da linguagem ficará em Nyson.

## Fases

1. Stage 0: construir a VM nativa mínima e o formato bytecode.
2. Stage 1: implementar lexer, parser, compilador e CLI em Nyson.
3. Stage 2: usar a VM para executar o compilador Nyson e gerar seu próprio bytecode.
4. Stage 3: compilar novamente o compilador com a versão gerada e comparar builds.
5. Stage 4: distribuir instaladores independentes para Windows, Linux e Android.

## Estado atual

A estrutura de fontes foi iniciada em `src/compiler`, `src/stdlib`, `src/cli` e `tests`, toda em .nys. A VM Stage 0 ainda não está pronta; portanto, os módulos de compilador atuais são fontes iniciais e ainda não podem ser executados. Não anuncie self-hosting até os testes de bootstrap passarem.
