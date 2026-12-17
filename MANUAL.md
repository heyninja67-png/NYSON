# Manual Nyson — Português (rascunho)

A Nyson está migrando para uma implementação self-hosted. Este documento apresenta a sintaxe-alvo; os comandos só serão executáveis quando o runtime Stage 0 e o compilador estiverem disponíveis.

## Primeiro programa

```nyson
diga "Olá, mundo!"
say "Hello, world!"
```

## Variáveis

```nyson
let nome = "Ninja"
constante versao = 0.2
```

## Funções

```nyson
função somar(a, b) {
    retorne a + b
}

diga somar(10, 20)
```

## Condições

```nyson
se versao >= 0.2 {
    diga "Atualizado!"
} senão {
    diga "Versão antiga"
}
```

## Repetições

```nyson
repita 5 {
    diga "Nyson!"
}
```

## Bots, sites, apps e jogos

A meta é oferecer módulos oficiais com uma API simples:

```nyson
use nyson.discord as discord

discord.bot "MeuBot"
discord.on_message(fn(mensagem) {
    se mensagem.texto == "!ola" {
        mensagem.responder("Olá!")
    }
})
```

Este exemplo ilustra a API desejada; o módulo Discord ainda não está implementado.

## Instalação

Ainda não há instalador independente nesta etapa. A instalação oficial será publicada quando houver runtime nativo e compilador Nyson funcionando, sem dependência de Python ou Node.js.
