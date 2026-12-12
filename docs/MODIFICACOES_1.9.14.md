# 1.9.14 — FLAME_PARTICLE_1-7

- Uso no original: (1) blocks.lua `BP_CANNON_FUSE_FLAME` (frames FLAME_PARTICLE_1/4/5), criado por EggDefenderGadget_Cannon.lua no pavio aceso do canhão; (2) particles/flameBuff.lua (8 quadros, sobe com gravidade -600), usado pela tabela de partículas de destruição do material "lantern" (gamelogic.lua).
- Port: chama no pavio dos canhões BP_CANNON do Egg Defender enquanto o pavio queima (contagem do disparo), alternando FLAME_PARTICLE_1/4/5 a 12 quadros/s na culatra. Os 7 sprites entraram no pack de potions (UI_FX_POTIONS), que as fases do Egg Defender já carregam. GameObject.anim = 1 enquanto o pavio queima.
- Verificado no PCSX2: os 7 quadros renderizam (desenhados em posição fixa); a posição da chama no canhão em jogo não foi vista (canhões só aparecem em ondas avançadas, ex. Egg Defender 9).
- Não ligado: flameBuff da destruição de lanternas (nenhum bloco de lanterna na campanha do port) e FLAME_PARTICLE_6/7/2/3 usados só por flameBuff.
