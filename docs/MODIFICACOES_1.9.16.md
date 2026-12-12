# 1.9.16 — GIFT_SCORE_BLUE/RED/WHITE, GOLDPOT_SCORE_1

- blocks.lua: DINO_SCORE_FRUIT_BLUE -> GIFT_SCORE_BLUE, XMAS_GIFT1 (giftRedBuff) -> GIFT_SCORE_RED, XMAS_GIFT3 (giftWhiteBuff) -> GIFT_SCORE_WHITE, MONEY_POT (goldPotBuff) -> GOLDPOT_SCORE_1. Eles substituem o número do score flutuante ao destruir o bloco.
- Os 4 sprites entram no pacote FX FSCORE (ids 192-195, UI_TOTAL=196); `score_icon()` devolve 15..18; o pacote é carregado nas fases com esses blocos.
- GIFT_WRAP_PAPER_1-6 já tinham sido portados na 1.9.10 (explosão do cartão de episódio BIRDDAY); não estavam mais na lista.
- Teste: PCSX2 fase 902 (fontes e sprites carregam, VRAM ok). O popup real do pote não foi visto em quadro.
