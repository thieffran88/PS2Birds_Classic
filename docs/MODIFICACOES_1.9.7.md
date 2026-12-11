# 1.9.7 — CAKE_SCORE_1 e CANNON_PARTICLE_1-3; CANNON_PARTICLE_SMOKE_1-2 não usados

**CAKE_SCORE_1:** `blocks.lua`, bloco `BirthdayCake_1` (`CHOCO_CAKE_1`, `cake1Break`): a pontuação flutuante é o sprite CAKE_SCORE_1 em vez do número (os bolos 2 e 3 não têm). Port: `score_icon` ganhou o código 6 (`BirthdayCake_1`), `main.c` desenha `UI_SCORE_CAKE` (id 85, núcleo do `UI.BIN`, a 0,4; 969 de 976 linhas).

**CANNON_PARTICLE_1-3:** `particles/cannonShotExplosion.lua`, disparada por `EggDefenderGadget_Cannon.lua`: ao atirar, uma explosão animada na boca do canhão com os quadros 3 → 2 → 1 (0,46 s; escala 0,1-1 → 0,75). Port: `Game.cannon_seq/cannon_x/cannon_y` (posição da boca em tela, preenchida quando `update_guns` atira), 2 partículas `kind 4` em `main.c`; os 3 sprites entram no pacote de poções do `UI_FX.BIN` (ids 116-118, `UI_CANNON`), que as fases Egg Defender sempre carregam. Ids seguintes +1/+3 (`UI_TOTAL=135`). O pacote de poções ficou a 0,35 (zoom 2,1). Teste no PCSX2 (fase 716, disparo forçado): o pacote carrega e o quadro desenha, bem pequeno na escala da fase; o tiro de canhão real e o bolo não foram observados.

**CANNON_PARTICLE_SMOKE_1 e _2:** nenhum script os cita (`cannonShotExplosion.lua` usa só `CANNON_PARTICLE_1-3`); o `_2` também está na folha `INGAME_TRANSPARENCY_1_1` sem uso. Não usados pelo original.
