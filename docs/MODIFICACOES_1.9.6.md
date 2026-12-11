# 1.9.6 — BURP_BUBBLE_1-4; BURP_BUBBLE_5, BUNNY_STATUE_SCORE_1 e BP_TARGET_CROSSHAIR não usados

**BURP_BUBBLE_1-4:** `particles/powerPotionBubbles.lua` (disparada por `Powerup_SuperSeed.lua` como `PowerPotionParticleSpawner_`): enquanto o pássaro da Power Potion voa, bolhas saem dele continuamente (caixa ao redor do pássaro, vx ±10, vy -30..-40 subindo, escala 0,1-0,3 → 0,5-0,6, vida 1,2 s, animação 1→4). Port: 4 sprites no núcleo do `UI.BIN` (ids 81-84, `UI_BURP`, a 0,6; 964 de 976 linhas), partículas `kind 3` em `main.c` (1 a cada ~4 quadros, ritmo ajustado à vista). Ids de `UI_FX.BIN` +4, `UI_TOTAL=131`. Teste no PCSX2 com a condição forçada (fase 481).

**BURP_BUBBLE_5:** nenhum script a cita (`powerPotionBubbles.lua` usa só 1-4). Não usado.

**BUNNY_STATUE_SCORE_1:** é o sprite de pontuação do bloco `WIND_THING` (`blocks.lua`, sprite `B_WINDTHING_1`, `windthingBuff`). Nenhuma das 1006 fases usa `WIND_THING`, então o sprite nunca aparece no jogo; o bloco nem existe no port.

**BP_TARGET_CROSSHAIR:** já verificado na 1.9.5: só na folha, sem referência alguma. Não usado.
