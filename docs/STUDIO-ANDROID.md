# Nyson Studio para Android e Termux

## Objetivo

Entregar um único ambiente Nyson no Android: editor visual em APK e comandos CLI no Termux, usando o mesmo compilador e runtime.

## Arquitetura

    Nyson Studio (interface e lógica em .nys)
             |
    Nyson VM / compilador Nyson
             |
    Host de plataforma mínimo
       |                 |
    Android UI       Termux process/files
       |                 |
    APK               CLI

A interface e a lógica de edição pertencem à Nyson. O host nativo só adapta APIs do sistema operacional que a VM não consegue acessar diretamente.

## Ordem de implementação

1. Tornar o lexer/parser 0.3 executáveis e cobertos por testes.
2. Implementar AST, verificador de tipos e bytecode 0.3.
3. Completar a VM e gerar binários Linux/Android arm64.
4. Disponibilizar CLI para Termux e validar em Android real.
5. Implementar os intrinsics de UI, arquivos, teclado e ciclo de vida Android.
6. Empacotar o Nyson Studio em APK e publicar artefato assinado de teste.
7. Compartilhar projeto, editor e runtime entre APK e Termux.

## Critério para declarar APK pronto

O APK só será anunciado como disponível depois que o workflow gerar o arquivo, o artefato for confirmado e uma instalação/abertura for validada. O pipeline Stage 0 atual produz Linux x64; não produz APK nem binário Android.

## Estado

- [x] Definição do produto e arquitetura compartilhada.
- [x] Modelo inicial do Studio escrito em Nyson.
- [x] Contrato inicial dos intrinsics de plataforma.
- [ ] Frontend 0.3 executável.
- [ ] Runtime/CLI Android arm64.
- [ ] Editor gráfico Android.
- [ ] APK instalável e validado.
