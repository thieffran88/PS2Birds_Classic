# 1.9.18 — ORANGE_FEATHER_1-3, PARTICLE_CHOCO_1-4

- ORANGE_FEATHER_1-3: orangeBuff.lua, partículas do Globe Bird (BubblesAndBalloons.lua, `particles orangeBuff`). Antes o pássaro laranja soltava penas pretas na colisão; agora usa as três penas laranja (página principal do UI.BIN, ids 99-101; continua em 951/960 linhas).
- PARTICLE_CHOCO_1-4: cake1Break.lua, quebra do bloco BirthdayCake_1 (CHOCO_CAKE_1). Seis pedaços de chocolate saem ao destruir o bolo (pacote FSCORE, ids 201-204, carregado nas fases com esse bloco). UI_TOTAL=205.
- PARTICLE_BRONZE: só em PlayerCardItem.lua (brilho da medalha de bronze do cartão do jogador da Mighty League; o port não tem esse menu). PARTICLE_BRONZE_BURST: nenhum script o usa. Não portados.
- Teste: PCSX2 fase 332 (BD6Level02): carrega sem erro (VRAM 4171776/4188672). Partículas minúsculas não distinguíveis nos quadros; penas laranja não vistas em jogo.
