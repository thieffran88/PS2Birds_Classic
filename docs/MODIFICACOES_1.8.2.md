# Classic 1.8.2

- Sprites de pontos `10K_ORANGE` (pássaro Globe) e `10K_PINK` (pássaro rosa) entram no `UI.BIN` (`UI_SCORE_10K_ORANGE` 64, `UI_SCORE_10K_PINK` 65; `UI_COUNT` 66). Antes os dois usavam o `10K_RED` ao sobrar na fase.
- A página de 128 x 1024 estava cheia (1022 linhas). Os sprites `5K_GREEN` e `10K_*` agora são guardados em 0,45 (antes 0,75) e desenhados 0,75/0,45 maiores (`SCORE_SCALE` em `tools/extract_ui.py`, `main.c`); a página passa a usar 933 linhas.
- Teste no emulador: a interface carrega e os pontos de porco (5000) e de pássaros sobrando (10K vermelho) aparecem no tamanho certo. O Globe e o rosa sobrando não foram vistos (nenhuma fase de teste vencida com eles).
- Lista `SPRITES_FALTANDO_Classic.txt` regenerada.
