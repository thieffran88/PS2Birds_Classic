# 1.9.27 — P_GIFT_WHITE_1-5, P_PLANK_1/2, P_PEARL_1, P_POT_1-3

- giftWhiteBuff.lua (XMAS_GIFT3) usa P_GIFT_WHITE_1-5; treasureChest.lua (TREASURE_CHEST) sorteia entre P_PLANK_1/2, P_GEM_1-3 e P_PEARL_1; goldPotBuff.lua (MONEY_POT) lança P_COIN_1-5 e P_POT_1-3 (blocks.lua).
- Presente branco: 6 pedaços à deriva como os vermelho/azul (1.9.26). Baú: 8 moedas + 6 pedaços sorteados entre tábuas, gemas e pérola (sobem e caem). Pote de ouro: 8 moedas + 3 pedaços do pote (P_POT_1-3).
- Sprites no pacote FSCORE (ids 258-268; UI_TOTAL=290), guardados a 0,35x do pacote e desenhados a 2,86x como os da 1.9.26 (o pacote segue em 0,4).
- Limites: o pote usa a mesma velocidade das moedas (os parâmetros de goldPotBuff não foram lidos do bytecode); gemas, presentes e pedaços ficam pequenos e macios.
- Teste PCSX2 fase 923 (TemeLevel_26): pacote carrega; com gatilho temporário em ponto fixo (removido) vi tábuas, presente branco e pedaços do pote. Quebra real de baú, pote ou presente branco não observada.
