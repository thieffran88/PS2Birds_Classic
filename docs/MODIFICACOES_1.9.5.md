# 1.9.5 — BUBBLE_PARTICLE1-5 (bolhas da poção e do power-up)

**BUBBLE_PARTICLE1-5** (20×19, animados) são usados por três partículas de `particles/`:
- `powerPotionExplosion.lua` — `Powerup_SuperSeed.lua` (Power Potion) ao lançar o pássaro aumentado: 40 bolhas, 0,8 s, direções -230° a 50°, escala 1,2-1,5 → 0,2-0,3, sem gravidade.
- `superSeedActivationBurst.lua` — `Powerup_HomingHat.lua` (ativar a mira teleguiada): 5 bolhas subindo (gravityY -300), escala 0,4-0,6 → 1,2-1,6. (Também usado por `Mud.lua`, não portado.)
- `powerPotionCollision.lua` só aparece em `particleList.lua`; nenhum script a dispara (não portada).

**Port:** 5 sprites no núcleo do `UI.BIN` (ids 76-80, `UI_PUFF`, a 0,6; página agora 128×976, 958 linhas usadas; os ids de `UI_FX.BIN` andaram +5, `UI_TOTAL=127`). `main.c` detecta o pássaro com `scale>1` (Power Potion) e `Game.homing_seq` (novo, incrementado em `game_use_homing`) e cria as bolhas; o quadro avança com a vida da partícula. `PARTICLES` passou de 128 para 192.
Teste no PCSX2 (disparo forçado, fase 481): as bolhas aparecem no lançamento, pequenas em proporção ao pássaro da fase.

**BP_TARGET_CROSSHAIR e BP_TARGET_CROSSHAIR_4:** não portados. Só existem em `PARTICLES_1.sheet.json`; nenhum script, lista ou código do APK os cita. Não são usados pelo original.
