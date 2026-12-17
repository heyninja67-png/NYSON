# Nyson 0.3 — Especificação de linguagem

**Estado:** proposta normativa inicial. Ainda não é suportada pelo compilador atual.

Nyson 0.3 abandona o modelo procedural convencional como centro da linguagem. Seu modelo principal é reativo: mundos possuem estado, fluxos executam trabalho suspensível e ouvintes recebem eventos tipados.

## 1. Princípios

1. Estado mutável é sempre explícito.
2. Fluxos são suspensíveis e usam concorrência estruturada.
3. Eventos são valores tipados publicados e recebidos pelo runtime.
4. Efeitos externos exigem capacidades declaradas.
5. Falhas revertem a transação de estado ativa.
6. Programas Nyson são compilados para bytecode Nyson, não transpilados para Python ou JavaScript.

## 2. Mundos

Um mundo é a unidade de composição e execução. Ele contém valores, estados, fluxos e ouvintes.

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

Mundo não é classe: é uma instância isolada de estado e processamento de eventos.

## 3. Declarações fundamentais

- value: valor imutável.
- state: célula mutável pertencente ao mundo.
- derive: valor recalculado a partir de dependências.
- flow: operação suspensível.
- listen: inscrição em evento.
- emit: publicação de evento tipado.
- yield: entrega de resultado de um fluxo.
- await: suspensão até outro fluxo concluir.
- spawn: inicia tarefa filha vinculada ao escopo atual.
- when / otherwise: seleção condicional.
- grant: declara uma capacidade exigida pelo módulo.

Essas construções são parte da gramática própria 0.3, não aliases traduzidos de palavras-chave antigas.

## 4. Tipos fundamentais

Bool, Count, Number, Text, Bytes, List<T>, Map<K,V>, Option<T>, Result<T,E> e Flow<T>. Count é inteiro não negativo. Conversões potencialmente destrutivas são explícitas. Eventos possuem tipos declarados.

## 5. Estado transacional

Cada execução de ouvinte lê um snapshot consistente e acumula alterações em uma transação local. Ao terminar sem erro, o runtime confirma as alterações atomicamente. Se houver falha, descarta as alterações daquele evento.

Um fluxo não pode manter uma transação aberta enquanto aguarda I/O. O compilador deverá rejeitar esse caso ou exigir uma divisão explícita em etapas.

## 6. Eventos

Eventos têm nome e payload tipado. listen registra um handler; não é uma chamada de função comum.

    event UserJoined {
        id: Text
        display: Text
    }

    world Chat {
        state members: Count = 0

        listen UserJoined as person {
            members += 1
            emit Welcome(person.display)
        }
    }

## 7. Capacidades

Um módulo declara operações externas necessárias, por exemplo:

    grant network.http
    grant storage.read("data/")

O runtime concede apenas capacidades permitidas pela política do processo. Ausência de permissão resulta em erro explícito.

## 8. Erros

Operações que podem falhar retornam Result<T,E>. Erros não tratados encerram o fluxo atual e revertem a transação ativa. Diagnósticos preservam fluxo, origem e contexto.

## 9. Gramática resumida

    module       := "world" Identifier "{" member* "}"
    member       := value | state | derive | flow | listener | grant | event
    value        := "value" Identifier "=" expression
    state        := "state" Identifier ":" Type "=" expression
    derive       := "derive" Identifier ":" Type "<-" expression
    flow         := "flow" Identifier "(" parameters? ")" returnType block
    listener     := "listen" Identifier ("as" Identifier)? block
    grant        := "grant" capability
    event        := "event" Identifier "{" field* "}"
    statement    := assignment | emit | yield | await | spawn | when | expression
    assignment   := Identifier ("=" | "+=" | "-=") expression
    emit         := "emit" Identifier "(" arguments? ")"
    yield        := "yield" expression
    await        := "await" expression
    spawn        := "spawn" expression
    when         := "when" expression block ("otherwise" block)?

A gramática completa, precedência e detalhes léxicos serão fechados junto com a implementação do parser.

## 10. Compatibilidade

Nyson 0.3 é uma ruptura de linguagem. A sintaxe 0.2 não será reinterpretada silenciosamente. O compilador deverá identificar a versão do módulo e emitir orientação de migração.

## 11. Implementação

- [x] Modelo conceitual e gramática resumida documentados.
- [ ] Lexer 0.3.
- [ ] Parser e AST 0.3.
- [ ] Verificador de tipos e efeitos.
- [ ] Runtime de mundos, estados e eventos.
- [ ] Bytecode 0.3 e verificador.
- [ ] Testes executáveis de conformidade.
- [ ] Compilador self-hosted.

Nenhum item pendente deve ser anunciado como funcionalidade pronta.
