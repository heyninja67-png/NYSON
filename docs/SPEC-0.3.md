# Nyson 0.3 — Especificação de linguagem

**Estado:** proposta normativa e implementação inicial do frontend. O frontend ainda não está integrado ao runtime/CI Stage 0.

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

## Declarações de aplicação

- `value nome = expressão`: valor imutável.
- `state nome: Tipo = expressão`: estado mutável do mundo.
- `derive nome: Tipo <- expressão`: valor derivado.
- `flow nome(parâmetros) -> Tipo { ... }`: operação suspensível.
- `listen Evento as nome { ... }`: inscrição em evento tipado.
- `event Nome { campo: Tipo }`: declaração de payload.
- `emit Nome(argumentos)`: publicação de evento.
- `yield expressão`: conclusão de um fluxo.
- `await expressão`: suspensão até outro fluxo concluir.
- `spawn expressão`: inicia tarefa filha estruturada.
- `when condição { ... } otherwise { ... }`: seleção condicional.
- `grant capacidade`: declara efeito externo exigido.

## Linguagem de implementação do compilador

O compilador também é escrito em Nyson. Para permitir ferramentas determinísticas sem transformar tudo em tarefas assíncronas, a linguagem define:

- `proc nome(args) -> Tipo { ... }`: procedimento puro e síncrono.
- `record Nome { campo: Tipo }`: tipo composto imutável por padrão.
- `intrinsic nome(args) -> Tipo`: contrato de operação fornecida pelo pequeno host nativo.
- `var nome: Tipo = expressão`: variável local mutável em um bloco.
- `return expressão`: retorno de procedimento.
- `while condição { ... }` e `break`: controle interno do compilador.
- `if condição { ... } else { ... }`: seleção em procedimentos.
- Listas com `[]`, chamadas `f(a)`, acesso `valor.campo` e indexação `lista[n]`.

Essas construções são parte da linguagem Nyson, não uma linguagem externa. Intrinsics são a fronteira pequena e explícita entre o bytecode e o host Stage 0.

## Tipos

`Bool`, `Count`, `Number`, `Text`, `Bytes`, `Unit`, `Never`, `List<T>`, `Map<K,V>`, `Option<T>`, `Result<T,E>) e `Flow<T>`. Count é inteiro não negativo.

## Estado transacional

Cada execução de ouvinte lê um snapshot e acumula alterações em uma transação local. Ao terminar sem erro, o runtime confirma as alterações atomicamente. Falhas descartam as alterações daquele evento. Um fluxo não pode manter uma transação aberta enquanto aguarda I/O.

## Eventos e capacidades

Eventos possuem payload tipado. `listen` registra um handler, não chama uma função comum. Operações externas exigem capacidades, por exemplo:

    grant network.http
    grant storage.read("data/")

A política do processo pode negar uma capacidade declarada.

## Gramática de alto nível

    world      := "world" Identifier "{" member* "}"
    member     := value | state | derive | flow | listener | event | grant | proc | record | intrinsic
    value      := "value" Identifier "=" expression
    state      := "state" Identifier ":" Type "=" expression
    derive     := "derive" Identifier ":" Type "<-" expression
    flow       := "flow" Identifier "(" parameters? ")" returnType block
    listener   := "listen" Identifier ("as" Identifier)? block
    event      := "event" Identifier "{" field* "}"
    proc       := "proc" Identifier "(" parameters? ")" returnType block
    record     := "record" Identifier "{" field* "}"
    intrinsic  := "intrinsic" Identifier "(" parameters? ")" returnType
    statement  := emit | yield | await | spawn | when | declaration | assignment | expression

A gramática completa será fechada junto com o parser. O frontend em `src/v3/compiler` é uma implementação inicial, ainda não integrada ao Stage 0.

## Compatibilidade

Nyson 0.3 é uma ruptura de linguagem. A sintaxe 0.2 não será reinterpretada silenciosamente. Os diretórios `src/compiler` e `src/v3/compiler` são mantidos separados durante a migração.

## Estado

- [x] Modelo conceitual e gramática inicial.
- [x] Primeiro lexer 0.3 em Nyson.
- [x] Primeiro parser 0.3 em Nyson.
- [ ] Testes executáveis do frontend.
- [ ] Verificador de tipos e efeitos.
- [ ] Runtime de mundos, estados e eventos.
- [ ] Bytecode 0.3 e verificador.
- [ ] Integração com Stage 0 e CI.
- [ ] Bootstrap self-hosted comprovado.

Não anuncie itens pendentes como recursos prontos.
