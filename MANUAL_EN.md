# Nyson Manual — English (draft)

Nyson is moving to a self-hosted implementation. This document describes the target syntax; programs become executable once the native Stage 0 runtime and Nyson compiler are available.

## First program

```nyson
say "Hello, world!"
diga "Olá, mundo!"
```

## Variables and functions

```nyson
let name = "Nyson"

fn add(a, b) {
    return a + b
}

say add(10, 20)
```

## Conditions and loops

```nyson
if true {
    say "Ready"
} else {
    say "Not ready"
}

repeat 5 {
    say "Nyson!"
}
```

## Universal ecosystem

Official Nyson modules are planned for Discord bots, web services, desktop and Android apps, games, databases and system automation. These modules are not implemented yet.

## Installation

There is no standalone installer in this development stage. The official installer will ship once the native runtime and Nyson compiler work without Python or Node.js dependencies.
