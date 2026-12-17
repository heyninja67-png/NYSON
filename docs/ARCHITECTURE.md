# Arquitetura da Nyson

## Separação de camadas

1. **Nyson VM (Stage 0):** runtime nativo mínimo e multiplataforma, responsável por carregar bytecode, memória, chamadas de sistema e ABI.
2. **Compiler:** código-fonte Nyson em `src/compiler`; converte `.nys` em bytecode `.nyc`.
3. **Standard Library:** módulos de alto nível escritos em Nyson em `src/stdlib`.
4. **CLI e ferramentas:** também escritas em Nyson; comandos previstos: `run`, `check`, `build`, `repl`, `install`.
5. **Studio:** editor posterior que usa o parser e diagnóstico oficiais.

## Pipeline alvo

`arquivo .nys → lexer → parser → AST → análise semântica → bytecode .nyc → Nyson VM`

## ABI mínima do bootstrap

A VM Stage 0 fornecerá operações documentadas e pequenas: ler argumentos, ler/escrever arquivos, entrada/saída de terminal, alocar memória, trabalhar com bytes e encerrar processo. APIs de alto nível não pertencem ao bootstrap.

## Regra de implementação

Compilador, bibliotecas padrão, ferramentas e testes devem estar em Nyson. O binário Stage 0 é o único componente nativo de bootstrap e será fornecido pronto para cada plataforma. Não será necessário ao usuário instalar Python, Node.js ou um SDK de outra linguagem.

## Estado

A arquitetura está especificada; o Stage 0 e o ciclo de self-hosting ainda não estão concluídos. A especificação é provisória até haver testes executados pela própria VM.
