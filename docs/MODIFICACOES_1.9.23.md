# 1.9.23 — P_BIRDBUBBLE_1-3, P_BUBBLE_POP_1-3, P_COIN_1-5

- P_BIRDBUBBLE_1-3: bubbles.lua (drawIngameBubbles) desenha a bolha em volta do que flutua. O port agora desenha uma bolha (variante 1-3 por índice) sobre as peças e porcos que flutuam na bolha do pássaro rosa / poção de bolha (GameObject.anim=3). O pássaro rosa em si (sua própria bolha) não ganhou o sprite.
- P_BUBBLE_POP_1-3: bubblePop.lua; animação de 3 quadros (0,3 s) quando a bolha de uma peça estoura.
- P_COIN_1-5: moneyBuff.lua (TREASURE_CHEST) e goldPotBuff.lua (MONEY_POT, MONEY_COINS1): ao quebrar saem 8 moedas. Pacote FSCORE (ids 215-219), carregado nas fases com esses blocos.
- Bolhas/pop no pacote FX 9 (ids 235-240; UI_TOTAL=241), carregado só enquanto há bolhas. UI_FX.BIN 175 KB.
- Teste PCSX2 (fase 708): bolhas e pop vistos com um gancho temporário que forçava o estado (removido); no jogo real o disparo do pássaro rosa não foi exercitado. Moedas não vistas em jogo.
