# 1.9.8 — CHECKPOINT_FLAG, CHECKPOINT_FLAG_EFFECT e checkpoint do Egg Defender

- Novo pacote UI_FX_FLAG (pack 3 do UI_FX.BIN): CHECKPOINT_FLAG + CHECKPOINT_FLAG_EFFECT (zoom 2.5), carregado por 3 s quando o aviso aparece.
- Checkpoint (EggDefender.lua): ao iniciar uma onda >= 2 guarda {onda, porcos, pássaros, pontos, blocos}; mostra a bandeira com o efeito atrás.
- Tela de falha: botão CHECKPOINT (reinicia a fase na onda salva). Menu de pausa: não implementado (layout cheio).
- Testado no PCSX2: bandeira/efeito exibidos; game_restart_checkpoint sem travar.

## Sprites não portados (motivo)
- CLIPBALLON_POP_PARTICLE_2, CONFETTI_DARK_BLUE, CONFETTI_LIGHT_BLUE, CONFETTI_YELLOW, CONFETTI_PINK: nenhum script/dex do original os referencia.
- CONFETTI_ORANGE, CONFETTI_RED: usados só por giftBoxConfettiBuff do bloco BRANDED_GIFT_BOX, ausente dos dados da campanha do port.
