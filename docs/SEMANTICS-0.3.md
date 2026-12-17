# Nyson 0.3 — Semântica de execução

**Status:** contrato de projeto; ainda não implementado.

## Ciclo de vida de um mundo

1. O runtime valida a versão do bytecode e as capacidades exigidas.
2. Aloca o estado inicial do mundo.
3. Registra os ouvintes.
4. Publica o evento interno world.ready.
5. Processa eventos pela fila do scheduler.

O runtime não inicia ouvintes antes de validar permissões.

## Modelo de estado

Cada mundo possui uma versão de estado. Um handler lê um snapshot e acumula alterações em uma transação local. Ao terminar sem erro, o runtime confirma as alterações atomicamente. Se a versão mudou, o runtime só pode repetir o handler quando ele não tiver efeitos externos; caso contrário, retorna conflito.

Efeitos externos nunca são repetidos automaticamente.

## Fluxos e cancelamento

Um flow é uma computação suspensível representada no bytecode por uma máquina de estados. await suspende o fluxo atual sem bloquear a thread do runtime. spawn cria uma tarefa filha vinculada ao fluxo chamador.

Quando o chamador termina ou é cancelado, tarefas filhas são canceladas e aguardadas. Não existem tarefas órfãs implícitas.

## Ordem dos eventos

O runtime garante ordem FIFO para eventos publicados na mesma fila do mesmo mundo. Mundos diferentes não possuem ordem global garantida.

## Erros e isolamento

Uma falha reverte somente a transação ativa. A falha é anexada ao contexto do fluxo e encaminhada à política de erro do mundo. O runtime não ignora falhas de ouvintes.

## Capacidades

O verificador associa cada operação externa a uma capacidade. Um módulo que usa HTTP deve declarar network.http. A política do processo pode negar a capacidade mesmo que ela esteja declarada.

## Bytecode planejado

O bytecode 0.3 precisará representar criação de mundos, slots de estado, valores derivados, despacho de eventos, suspensão e retomada de fluxos, tarefas, cancelamento, checagem de capacidades e limites de transação.

O formato 0.2 não é compatível com esse modelo sem revisão.
