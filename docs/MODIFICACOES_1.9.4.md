# 1.9.4 — BP_BUBBLE_PARTICLE_1-5 (bolha crescendo) e BLOCK_STICKY_PARTICLE

**BP_BUBBLE_PARTICLE_1-5:** `blocks.lua` (`BP_BUBBLE`: sprites 1-5 e, por fim, o `_6` já portado) e `EggDefenderGadget_BubbleGun.lua` (`setSprite BP_BUBBLE_PARTICLE_1`, `updateBubbleCreation`): a bolha da arma de bolhas dos veículos dos porcos cresce na boca da arma por 0,6 s antes de ser lançada. O port só mostrava a bolha final.
- Cinco quadros no pacote de poções do `UI_FX.BIN` (ids 101-105, `UI_BUBBLE`; `UI_TOTAL=122`).
- `GameObject.grow` (0..1) vem de `gun_bubble_grow`; `block_unflipped` desenha o quadro `grow*5` no lugar da bolha enquanto cresce.
- Seleção do pacote: fases com `BP_BUBBLE_GUN`, ou do Egg Defender (os veículos chegam em ondas), quando nada mais pede outro. BlackBird_8 (frascos) já usa o pacote.
- Teste no PCSX2 (fase 716): pacote carrega e os cinco quadros desenham; a bolha real só foi checada pelo desenho forçado, não numa onda com o veículo.

**BLOCK_STICKY_PARTICLE:** não portado. Só existe no `PARTICLES_1.sheet.json`; nenhum script, lista de partículas ou o `classes.dex` o cita (`BLOCK_STICKY` aparece apenas na folha de blocos). Não é usado pelo original.
