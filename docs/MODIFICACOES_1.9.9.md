# 1.9.9 — DOUBLE_SCORE_1, DROP_SMALL, EARTHQUAKE_SMOKE, EGG_SHELL_1-3

UI.BIN passou de 976 para 1024 linhas (984 usadas); ids FX deslocados em +6.
- DOUBLE_SCORE_1 (Powerup_DoubleScore.lua, doubleScoreSprite): "2x" ao lado de cada pontuação de peça com Dobro de Pontos ligado.
- EGG_SHELL_1-3 (particles/eggShells.lua, buff de DROPPABLE_EGG): 6 cascas ao estourar o ovo do pássaro branco (gravidade -20, giro ±4, vida 1.5 s).
- EARTHQUAKE_SMOKE (particles/quake_smoke.lua, Powerup_BirdQuake.lua): 2 nuvens a cada 0,72 s enquanto o Bird Quake roda.
- DROP_SMALL (particles/dropBuff.lua, ambientParticles 3.02–5.02 s do bloco CRACK): gota caindo (gravidade 300) dos blocos CRACK (fases Black Bird).
- DROP_BIG: usado só por windthingBuff (bloco WIND_THING), que nenhuma fase usa — não portado.
Testado no PCSX2 (cascas, fumaça, 2x e gota renderizam).
