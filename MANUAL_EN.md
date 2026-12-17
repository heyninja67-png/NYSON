# Nyson Manual — English

**Language version:** 0.1.0 experimental  
**File extension:** `.nys`  
**Current runtime requirement:** Python 3.10 or newer.

> This manual documents only the features implemented in prototype 0.1.0. Discord bots, websites, apps, games, networking, package management and native compilation are future goals.

## 1. Run Nyson

```bash
python -m nyson examples/hello.nys
python -m nyson check examples/hello.nys
python -m nyson repl
```

Install the CLI in the active Python environment:

```bash
python -m pip install .
nyson examples/hello.nys
```

## 2. Hello world

```nyson
say "Hello, world!"
mostrar "Olá, mundo!"
```

## 3. Variables and constants

```nyson
let name = "Nyson"
var points = 10
points += 5
const version = "0.1.0"
say name
say points
```

## 4. Values and conditions

Numbers, strings, booleans, null, arrays and objects are supported.

```nyson
let user = {name: "Ninja", level: 50}
if user.level >= 18 {
    say "Ready"
} else {
    say "Not ready"
}
```

Portuguese aliases include `se`, `senão`, `verdadeiro`, `falso`, `nulo`, `e`, `ou` and `não`.

## 5. Loops and functions

```nyson
repeat 3 {
    say "Hello"
}

fn add(a, b) {
    return a + b
}

say add(10, 20)
```

The runtime has a basic 100,000-iteration loop limit.

## 6. Standard functions

- `len(value)` — length or item count.
- `str(value)` — convert to text.
- `number(value)` — convert to a number.
- `type_of(value)` — basic type name.
- `range(end)` or `range(start, end, step)` — integer list, up to 100,000 items.
- `input(prompt)` — read one terminal line.

## 7. Current limitations

There is no import system, classes, `for` loop, user-defined exceptions, `async/await`, Discord/HTTP API, GUI toolkit, game engine, native compiler or standalone runtime installer yet. The REPL accepts one statement per line; use `.nys` files for multi-line blocks.

## 8. Future ecosystem

Nyson aims to grow consistent modules for bots, web services, apps, games, data and system automation. These are not implemented in 0.1.0. See [the roadmap](docs/ROADMAP.md).
