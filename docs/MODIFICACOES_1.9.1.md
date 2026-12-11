# 1.9.1 — BLACK_ELECTRO_TOP_1-5 (faíscas do pássaro Short Fuse)

**Por que estavam de fora:** só aparecem em `blocks.lua` (`BlackBird_Shockwave.shockwaveAbility.electricity.sprites`, com `sprites2` = `ELECTRIC_BUGALOO_1-6`) e são usados por `showFlame`/`drawBlackBirdFlame` de `BlackBirdAbility.lua`: depois do primeiro impacto, enquanto o pavio do pássaro (`explosionTimer`, 1,5 s) queima, uma das faíscas é desenhada sobre ele e trocada a cada poucos quadros.

**Port:** os 5 sprites entram no núcleo do `UI.BIN` (ids 71-75, `UI_ELECTRO`, a 0,5; 954 de 960 linhas), `bird()` em `main.c` os alterna sobre o pássaro de choque quando `collided`. Os ids dos pacotes de efeitos andaram +5 (`UI_COUNT=76`, `UI_TOTAL=105`).
Valores de `speed/minDelay/maxDelay/offset` não foram decodificados com certeza do binário; posição e ritmo foram ajustados à vista. `ELECTRIC_BUGALOO_*` (variante `sprites2`) continuam de fora.
Teste no PCSX2: fase 481 (Short Fuse 1-1).
