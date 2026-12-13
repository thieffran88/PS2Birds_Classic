# 1.9.33 — WHITE_STALAKTITE_PARTICLE_1-3 (VIOLET_FEATHER e WOOD_PARTICLE_*_BD7 sem uso)

- **WHITE_STALAKTITE_PARTICLE_1-3**: `particles/stalaktiteWhiteBreak.lua`, partícula de quebra do material `bone` (ossos do Dino, blocks.lua). Ao quebrar um osso (definição com "bone", sem "deco") saem 6 fragmentos (código 29). Os sprites entram no pacote GEMS, carregado quando a fase tem ossos e nenhum outro pacote já foi escolhido; fases Dino que também usam o pacote de pontuação (frutas/colar do Dino, flores) ficam sem esses fragmentos, porque só um pacote cabe na VRAM por vez. Visto no PCSX2 com disparo fixo temporário (removido); a quebra de um osso real não foi testada.
- **VIOLET_FEATHER_1-3**: existem em PARTICLES_1, mas nenhum script, fase ou o código nativo (libAngryBirdsClassic.so) os cita. Sem uso, não portados.
- **WOOD_PARTICLE_1/2/3_BD7**: idem; o tema Birdday 7 (`themeBD7`) só troca fundo/chão/elementos, e nenhum material aponta para essas partículas (a madeira usa `woodenBuff` com WOOD_PARTICLE_1-3). Sem uso, não portados.
- Ids dos pacotes andaram +3 (UI_TOTAL=327).
