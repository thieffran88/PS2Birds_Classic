# Modificações 1.8.4

- Efeitos de partículas dos frascos do Short Fuse (`vialGlassBuff.lua`, `vial*SmokeBuff.lua`, `vial*TopBuff.lua`): entram no `UI.BIN` os 19 sprites `AB_POTION_BROKEN1/2`, `AB_POTION_SMOKE_BLACK_1-4`, `_BLUE_1-4`, `_ORANGE_1-4`, `_EXPA_1/3/5`, `_MULTI_1/4` (`UI_POTION_*` 71-89; `UI_COUNT` 90). Guardados a 0,2 (`POTION_SCALE`, a página de 1024 linhas está cheia) e desenhados ×3,75.
- Motivo de estarem de fora: só são usados por scripts de partículas (nunca por blocos), e o port ainda não tinha partículas dos frascos; só a lógica (porcos marcados, balão, clones).
- Ao quebrar um frasco: 10 cacos de vidro (`BROKEN1/2`) e 6 nuvens de fumaça da cor do frasco (laranja: ORANGE, rosa: BLACK, azul: BLUE). Os porcos marcados (laranja/rosa) soltam fumaça e o anel EXPA a cada 0,25 s até estourarem.
- `game.cpp`: `vial_seq/vial_type/vial_x/vial_y` no `Game` e `GameObject.vial`; `main.c` gera as partículas.
- Testado no PCSX2: frasco azul (fase 493) e laranja (fase 485). Frasco rosa não visto em jogo (mesmo código do laranja com a fumaça BLACK). `AB_POTION_SMOKE_MULTI_*` e `EXPA_1/5` entram no `UI.BIN` mas só `EXPA` é usado no anel; MULTI/ SKULL ficam para o topo do frasco azul/preto, não portado.
