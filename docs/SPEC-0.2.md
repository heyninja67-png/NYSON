# Nyson Language Specification 0.2 — Draft

Esta especificação define a direção da linguagem para a implementação self-hosted. Recursos ainda não suportados pelo runtime devem ser tratados como proposta, não como funcionalidade lançada.

## Arquivos e identidade
- Fonte UTF-8, extensão `.nys`.
- Comentários: `// comentário` e `# comentário`.
- Blocos com chaves.
- Ponto e vírgula opcional.
- Identificadores Unicode, começando por letra ou underscore.

## Sintaxe bilíngue
Português e inglês são aliases da mesma palavra-chave e produzem a mesma árvore sintática.

| English | Português |
|---|---|
| `let`, `var` | `deixe`, `var` |
| `const` | `constante` |
| `fn`, `function` | `função`, `funcao` |
| `if` | `se` |
| `else` | `senão`, `senao` |
| `while` | `enquanto` |
| `for each` | `para cada` |
| `repeat` | `repita`, `repetir` |
| `return` | `retorne`, `retornar` |
| `true` / `false` | `verdadeiro` / `falso` |
| `null` | `nulo` |
| `and` / `or` / `not` | `e` / `ou` / `não` |
| `say` / `print` | `diga`, `mostrar` |

## Declaração de módulos e imports

Um arquivo de módulo começa com uma declaração opcional:

```nyson
module compiler.lexer
use std.text as text
```

O import sem alias usa o nome final do módulo como identificador.

## Funções anônimas

```nyson
let dobro = fn(valor) {
    return valor * 2
}
```

## Iteração

```nyson
for each item in items {
    say item
}
```

A forma portuguesa aceita `para cada item em items`.

## Tipos
Number, String, Boolean, Null, Array, Object e Function. A inferência é padrão; anotações opcionais de tipo poderão ser adicionadas em APIs.

## Exemplo
```nyson
let nome = "Nyson"
constante versao = 0.2

função somar(a, b) {
    retorne a + b
}

se somar(2, 3) == 5 {
    diga "Olá, " + nome
} senão {
    diga "Falha"
}
```

## Imports
Forma planejada:
```nyson
use nyson.web
use nyson.discord as discord
```

## Bytecode
O formato `.nyc` será independente de arquitetura, com magic bytes, versão da VM, tabela de constantes e instruções verificáveis. Bytecode incompatível deve ser rejeitado.

## Segurança
Acesso a arquivos, rede, processos, tokens e dispositivos será feito por módulos explícitos com permissões. A linguagem não terá execução implícita de código de outras linguagens.
