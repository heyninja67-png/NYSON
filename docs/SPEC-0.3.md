# Nyson 0.3 — Especificação de linguagem

**Estado:** proposta normativa com um subconjunto executável de lexer/parser/análise semântica/IR/VM em `src/compiler/v3_*`, integrado aos testes do Stage 0. O frontend ampliado em `src/v3/compiler/*`, o runtime reativo completo e o bytecode 0.3 ainda não estão integrados.

Nyson 0.3 é reativa: mundos possuem estado, fluxos executam trabalho suspensível e ouvintes recebem eventos tipados.

## Princípios

1. Estado mutável é explícito.
2. Fluxos são suspensíveis e usam concorrência estruturada.
3. Eventos são valores tipados publicados e recebidos pelo runtime.
4. Efeitos externos exigem capacidades declaradas.
5. Falhas revertem a transação de estado ativa.
6. Programas Nyson são compilados para bytecode Nyson, não transpilados para Python ou JavaScript.

## Modelo de execução

Um `world` é a unidade de composição e execução. Contém valores, estados, fluxos e ouvintes.

    world Contador {
        state total: Count = 0
        flow incrementar(passo: Count) -> Count {
            total += passo
            yield total
        }
        listen app.started {
            incrementar(1)
        }
    }

Um mundo não é uma classe: é uma instância isolada de estado e processamento de eventos.

## Declarações

- `module caminho.nome`: declara o módulo.
- `use caminho.nome as apelido`: importa outro módulo.
- `world Nome { ... }`: unidade de composição reativa.
- `value nome = expressão`: valor imutável.
- `state nome: Tipo = expressão`: estado mutável do mundo.
- `derive nome: Tipo <- expressão`: valor derivado.
- `flow nome(parâmetros) -> Tipo { ... }`: operação suspensível.
- `proc nome(parâmetros) -> Tipo { ... }`: procedimento síncrono.
- `record Nome { campo: Tipo }`: tipo composto.
- `intrinsic nome(parâmetros) -> Tipo`: contrato de operação fornecida pelo host mínimo.
- `listen Evento as nome { ... }`: inscrição em evento tipado.
- `event Nome { campo: Tipo }`: declaração de payload.
- `emit Nome(argumentos)`: publicação de evento.
- `grant capacidade`: declara efeito externo exigido.

## Instruções e expressões

- `yield expressão`, `await expressão`, `spawn expressão`.
- `when condição { ... } otherwise { ... }`.
- `if condição { ... } else { ... }`, `while condição { ... }`, `break`.
- `let nome = expressão` (ou com tipo explícito) para vínculo local imutável; `var nome = expressão` (ou com tipo explícito) para variável local mutável; `return expressão`.
- Listas `[a, b]`, chamadas `função(a)`, acesso `valor.campo` e indexação `lista[n]`.
- Operadores aritméticos, comparativos e lógicos; atribuição `=`, `+=`, `-=`, `*=`, `/=`.

## Tipos

`Bool`, `Count`, `Number`, `Text`, `Bytes`, `Unit`, `Never`, `List<T>`, `Map<K,V>`, `Option<T>`, `Result<T,E>` e `Flow<T>`. Count é inteiro não negativo.

## Estado transacional

Cada execução de ouvinte lê um snapshot e acumula alterações em uma transação local. Ao terminar sem erro, o runtime confirma as alterações atomicamente. Falhas descartam as alterações daquele evento. Um fluxo não pode manter uma transação aberta enquanto aguarda I/O.

## Eventos e capacidades

Eventos possuem payload tipado. `listen` registra um handler, não chama uma função comum. Operações externas exigem capacidades, por exemplo:

    grant network.http
    grant storage.read("data/")

A política do processo pode negar uma capacidade declarada.

## Gramática de alto nível

    compilation_unit := module_decl? import_decl* declaration* EOF
    module_decl      := "module" qualified_name
    import_decl      := "use" qualified_name ("as" Identifier)?
    declaration      := world | proc | record | intrinsic
                      | event | value | state | derive | flow
    world            := "world" Identifier block
    proc             := "proc" Identifier parameters return_type? block
    record           := "record" Identifier fields
    intrinsic        := "intrinsic" Identifier parameters return_type?
    event            := "event" Identifier fields
    flow             := "flow" Identifier parameters return_type? block
    listener         := "listen" qualified_name ("as" Identifier)? block
    expression       := primary postfix* (operator expression)*
    postfix          := call | member_access | index_access

A implementação do parser está em `src/v3/compiler/parser.nys`. Ela agora contém caminhos para módulos/imports, records, procedures, intrinsics, vínculos `let`, variáveis inferidas, cadeias `otherwise when`, inicializadores de records/objetos, chamadas, acesso a propriedades, indexação, listas e atribuições. Isso é implementação-fonte, ainda não uma garantia de compilação: o frontend 0.3 ainda não é executado pelo Stage 0 e precisa de testes próprios antes de ser considerado validado.

## Compatibilidade

Nyson 0.3 é uma ruptura de linguagem. A sintaxe 0.2 não será reinterpretada silenciosamente. Os diretórios `src/compiler` e `src/v3/compiler` são mantidos separados durante a migração.

## Estado

- [x] Modelo conceitual e gramática inicial.
- [x] Primeiro lexer 0.3 em Nyson.\n- [x] Modelo compartilhado de tokens/AST e pontos de entrada do frontend em Nyson (ainda sem execução validada).
- [x] Parser ampliado em fonte Nyson para módulos/imports, records, procedures, intrinsics e expressões postfix.
- [x] Testes executáveis do subconjunto Stage 0 (lexer, parser, semântica inicial, IR, VM e pipeline), incluindo funções parametrizadas, `if/else` e `while`.
- [ ] Integração e testes do frontend ampliado em `src/v3/compiler/*`.
- [ ] Diagnósticos estruturados e recuperação de erros.
- [ ] Verificador de tipos e efeitos.
- [ ] Runtime de mundos, estados e eventos.
- [ ] Bytecode 0.3 e verificador.
- [x] Integração do subconjunto executável `src/compiler/v3_*` com Stage 0 e CI.
- [ ] Integração do frontend ampliado e do bytecode/runtime 0.3 completos.
- [ ] Bootstrap self-hosted comprovado.

Não anuncie itens pendentes como recursos prontos.
