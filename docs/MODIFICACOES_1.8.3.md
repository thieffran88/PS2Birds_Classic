# Modificações 1.8.3

- Sprites de pontos dos blocos entram no `UI.BIN` (`UI_SCORE_1K_BLUE` 66, `UI_SCORE_1K_ORANGE` 67, `UI_SCORE_1K_PINK` 68, `UI_SCORE_3K_GREEN` 69, `UI_SCORE_3K_ORANGE` 70; `UI_COUNT` 71): `1K_BLUE`, `1K_ORANGE`, `1K_PINK`, `3K_GREENPIN_SCORE` e `3K_ORANGE`.
- Motivo de estarem de fora: estavam em `PARTICLES_1` mas nunca na lista `PARTICLES` de `tools/extract_ui.py`, e o popup de pontos só guardava o material, não a definição do bloco.
- Em `blocks.lua` cada sprite é o "score sprite" de blocos específicos, que o usam no lugar do número: cristais azuis (`BLUE_CRYSTAL_1/2`) → 1K_BLUE; cogumelos (`ORANGE_MUSHROOM_1/2`) → 1K_ORANGE; flores rosa (`PINK_FLOWER_1/2`) → 1K_PINK; barris tóxicos (`NUCLEAR_WASTE1/2`) → 3K_GREENPIN_SCORE; `SCORE_PUMPKIN` → 3K_ORANGE.
- `game.cpp`: `score_icon(definition)` e o popup de peça passa esse código em `material`; `main.c` desenha o sprite no lugar do número.
- Compila (EE); **não testado no emulador** (PCSX2 indisponível neste container).
