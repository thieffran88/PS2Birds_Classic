# 1.9.21 — POWERUP_SEQUENCE_1-9, POP_PIG

- POWERUP_SEQUENCE_1-9: superSlingActivation.lua, chamado por Powerup_KingSling.lua (`addSlingshotBaseParticles superSlingActivation`). Animação de 9 quadros no estilingue quando a fase começa com o power-up Estilingue Real (`POWERUP_KING_SLING`, 1 s).
- POP_PIG: EggDefenderLevelEnd.lua (`popImage POP_PIG`): o "POP!" estoura ao lado do porco na tela de nível não concluído das fases Egg Defender (pulso de 0,75 s).
- Ambos em um novo pacote FX (índice 8, ids 215-224; UI_TOTAL=225; ui.c aceita até 10 pacotes; UI_FX.BIN 157 KB).
- POP_PIG_CN / _JA / _RU: versões localizadas (chinês, japonês, russo) do mesmo "POP!"; o port só tem português. Não portados.
- Teste PCSX2: fase 711 (Tutorial_kingsling) mostra a animação no estilingue; fase 716 perdida mostra o POP!. Fontes/interface ok.
