# Siege: o BirdSelectPool (pendência C7), lido do bytecode

Lido de `assets/data/scripts/gamefeatures/BirdSelectPool.luac` do APK do Classic (constantes e instruções do bytecode Lua 5.1; não há decompilador no ambiente, então desmontei as instruções à mão).

- **Pool** de 6 pássaros com custo: RedBird 1, YellowBird 2, SmallBlueBird 1, BlackBird 3, BasicBird2 (verde, bumerangue) 2, RedBigBird 3.
- **Pontos:** 7 por fase (`birdPowerLeft`), reiniciados em `EID_LEVEL_STARTED` e `EID_LEVEL_RESTARTED`.
- **Sorteio** (`randomizeBirds`): copia o pool e tira entradas ao acaso até sobrarem **3**; `getPool` devolve esses 3.
- **Uso** (`useBird(nome)`): se o custo cabe nos pontos restantes, desconta e chama `SlingshotSystem:replaceBird(nome)`.
- **O que não está no script:** a tela de escolha e a regra de quando a troca acontece (a cada tiro? só na abertura?) ficam em outros scripts de interface do protótipo.
- **Nas fases `SLevel1` a `SLevel6`** o único pássaro de cada fase é `EmptyPlaceholderBird` (1 a 3 por fase, com `startNumber`); os pássaros do campo `counts` (`YellowBird`, `RedBird`…) não são objetos do mundo. Por isso o importador rejeita as seis ("Adapter needs 1..16 supported birds").

## Decisão
Não implementei: seria uma tela nova de seleção e uma regra de fila inferida, para 6 fases de um protótipo que o jogo nunca lista (`g_siege_proto = false`). A regra mais provável (3 pássaros sorteados, escolha por tiro, 7 pontos) está documentada acima para quando valer a pena.
