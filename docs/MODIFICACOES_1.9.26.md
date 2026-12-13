# 1.9.26 — P_GEM_1-3, P_GIFT_RED_1-5, P_GIFT_BLUE_1-5

- treasureChest.lua (bloco TREASURE_CHEST, junto com moneyBuff) lança P_PLANK_1/2, P_GEM_1-3 e P_PEARL_1; giftRedBuff.lua (XMAS_GIFT1) usa P_GIFT_RED_1-5 e giftBlueBuff.lua (XMAS_GIFT2) usa P_GIFT_BLUE_1-5 (blocks.lua). Antes o baú só soltava moedas e os presentes só o ícone de pontos.
- Ao quebrar o baú: 8 moedas (como antes) + 4 gemas subindo (vy -128..-212, vx ±25, escala do original ×0,62). Presente vermelho/azul: 6 pedaços à deriva (vel ±25) girando.
- Sprites no pacote FSCORE (ids 245-257; UI_TOTAL=279), guardados a 0,35x do tamanho do pacote e desenhados a 2,86x, para o pacote continuar em 0,4 (com o tamanho normal ele caía para 0,3 e borraria todos os ícones de pontuação). Consequência: gemas/presentes ficam pequenos e macios. A seleção do pacote ganhou XMAS_GIFT2.
- Correção em main.c: a gravidade zero e a animação BAT_FRAME eram aplicadas a todo sprite de id >= UI_BAT, o que pegava os pacotes novos (moedas, confete, ovos, flores); agora só UI_BAT..UI_BAT+2.
- P_PLANK_1/2 e P_PEARL_1 do baú não foram pedidos e continuam fora. XMAS_GIFT3 (giftWhiteBuff) idem.
- Teste PCSX2 fase 923 (TemeLevel_26, XMAS_GIFT1): pacote carrega, com gatilho temporário em ponto fixo (removido) vi gemas e presentes vermelhos/azuis (borrados, pequenos). Quebra real de baú/presente não observada; XMAS_GIFT2 não tem fase de teste identificada.
