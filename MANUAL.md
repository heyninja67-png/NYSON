# Manual Nyson — Português (rascunho)

A Nyson está em desenvolvimento self-hosted. Os exemplos representam a sintaxe-alvo. Eles só serão executáveis quando o runtime nativo Stage 0 e o compilador Nyson estiverem disponíveis.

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
discord.command("ola", fn(contexto) {
    contexto.reply("Olá! Meu bot foi escrito em Nyson.")
})
discord.start()
```

Este exemplo mostra a API desejada; o módulo Discord ainda não foi implementado.

## Instalação

Ainda não existe instalador independente. A instalação oficial será publicada quando o runtime nativo e o compilador Nyson funcionarem sem dependência de Python ou Node.js.
