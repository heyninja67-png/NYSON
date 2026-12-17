# Roadmap Nyson — linguagem de propósito geral

## Visão

Nyson é uma linguagem de programação de propósito geral. O objetivo não é limitar a linguagem a UI, jogos ou Android: qualquer categoria de software deve poder ser construída com Nyson, mantendo um núcleo coerente, runtime próprio, bibliotecas e ferramentas oficiais.

A linguagem deve permitir criar:
- Aplicativos Android, desktop e web.
- Interfaces, design systems, ferramentas visuais e editores.
- Jogos 2D/3D, animações, renderização e efeitos.
- Serviços web, APIs, servidores, bots e sistemas distribuídos.
- Ferramentas CLI, automações, utilitários e software de sistema.
- Aplicações científicas, dados, bancos, redes e inteligência artificial, conforme as bibliotecas e integrações forem implementadas.

Isso é a visão do produto, não uma afirmação de que todos esses recursos já existem.

## Regra de implementação

1. Toda lógica de produto, ferramentas de alto nível, bibliotecas e aplicações oficiais deve ser escrita em Nyson.
2. Não substituir Nyson por Kotlin, Java, Dart, Flutter, Python, JavaScript, TypeScript ou outra linguagem.
3. Outras linguagens só podem permanecer em bootstrap/compilador inicial, ponte mínima de plataforma e infraestrutura de build/teste enquanto não houver substituto Nyson funcional.
4. Cada exceção deve ser documentada, isolada e possuir critério de remoção.
5. Não apagar bootstrap ou ponte de sistema antes de existir substituição testada; isso quebraria o compilador, o runtime ou o APK.
6. Recursos só podem ser marcados como prontos quando compilarem, executarem e passarem testes reais.

## Etapa A — núcleo executável e especificação

- Fechar gramática e semântica da versão 0.3.
- Integrar lexer, parser, AST, resolução de módulos, tipos, efeitos e diagnósticos.
- Definir bytecode Nyson versionado e verificador.
- Completar VM, erros, memória e ABI de intrinsics.
- Testar comportamento em Linux e Android ARM64.

## Etapa B — self-hosting

- Compilar o compilador Nyson usando Stage 0.
- Recompilar o compilador com a versão gerada.
- Comparar resultados e hashes reproduzíveis.
- Migrar gradualmente o bootstrap C para implementação Nyson, mantendo apenas o mínimo inevitável de plataforma.
- Remover ferramentas de implementação temporárias somente após equivalência e testes.

## Etapa C — biblioteca padrão e capacidades gerais

- Tipos, coleções, texto, datas, matemática, números e algoritmos.
- Arquivos, diretórios, processos, CLI, configuração e serialização.
- Concorrência, async/await, canais, eventos e cancelamento.
- Rede, HTTP, TLS, WebSocket, sockets e protocolos.
- Persistência, SQL, armazenamento e formatos de dados.
- Testes, logging, profiling, debugging, documentação e gestão de pacotes.
- Segurança, permissões e capabilities.

## Etapa D — UI, multimídia e computação gráfica

- UI declarativa e imperativa com layout, acessibilidade, temas e componentes.
- Renderer 2D com texto, imagens, vetores, paths, transformações e composição.
- Animações 2D com timelines, keyframes, easing, física e transições.
- Efeitos 2D: partículas, gradientes, blur, sombras, máscaras, shaders e filtros.
- Áudio, vídeo, input e recursos multimídia.
- Renderização 3D, cenas, materiais, iluminação e integração gráfica.
- Backends para Android, desktop e web, mantendo APIs e lógica em Nyson.

## Etapa E — ecossistema e aplicações

- Nyson Studio Android e desktop, inteiramente dirigido por módulos Nyson.
- SDK, CLI, formatter, language server, debugger e test runner.
- Gerenciador de pacotes, módulos reutilizáveis e documentação.
- Frameworks de apps, web, servidores, bots, automação e jogos.
- Integrações de banco de dados, IA e serviços externos.
- Distribuição multiplataforma, compatibilidade e versionamento semântico.

## Etapa F — estabilidade 1.0

- Especificação normativa e suíte de conformidade.
- Runtime e compilador self-hosted reproduzíveis.
- APIs estáveis e política de compatibilidade.
- Segurança, desempenho, profiling e ferramentas de produção.
- Builds e testes em dispositivos e sistemas reais.

## Estado verificado em 17/12/2026

- Há 70 arquivos `.nys` no repositório.
- O frontend e o runtime 0.3 ainda são parciais; o frontend ampliado não está totalmente integrado ao Stage 0.
- Stage 0 ainda depende de bootstrap C comprimido em `bootstrap/native/stage0.c.gz`.
- O APK Android usa um host C/NDK que recebe frames `DRAW_RECT`/`DRAW_TEXT` e eventos brutos; layout, hit-testing, ações e estado do editor são Nyson. C ainda rasteriza primitivas e mantém a surface/processo. A ponte Java SAF agora usa URIs opacas para listar, criar, ler e gravar; a lógica de workspace permanece em Nyson.
- Gradle, Android SDK/NDK, YAML e scripts Shell são infraestrutura de build e testes, não linguagens alternativas para a lógica do produto.
- A compilação do APK foi aprovada em uma execução anterior; o teste de instalação/abertura no emulador daquela execução permaneceu sem conclusão. Não declarar o Studio pronto.

## Critério de remoção de outras linguagens

Nenhum arquivo será apagado apenas para alterar a barra de linguagens do GitHub. Uma implementação será removida quando sua substituição Nyson:
1. existir no repositório;
2. compilar e executar sem a implementação antiga;
3. passar os testes equivalentes;
4. funcionar no alvo correspondente;
5. não quebrar bootstrap, CI, instalação ou acesso às APIs do sistema.

O objetivo final continua sendo: **Nyson para toda a lógica e todo o produto; apenas infraestrutura e adaptadores mínimos de plataforma fora da linguagem.**
