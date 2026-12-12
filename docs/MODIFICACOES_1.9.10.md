# 1.9.10 — EPISODE_CARD_GIFT_WRAP_RIBBON_1..11 (+ GIFT_WRAP_PAPER_1-6) e correção das fontes

- Original: `giftBoxUnwrapBuff` (particles + EpisodeButtonUGC.lua) solta papel de presente e fitas ao abrir o cartão do episódio de aniversário. Só esse cartão usa os sprites.
- Port: ao chegar pela primeira vez no cartão BIRDDAY da seleção de episódios sai uma explosão de 40 pedaços (papéis + fitas). Pack novo UI_FX_GIFT (pack 4 de UI_FX.BIN), carregado só enquanto dura a explosão.
- EARTHQUAKE_SMOKE saiu da página principal e ganhou pack próprio (UI_FX_QUAKE, pack 5), carregado enquanto o Bird Quake roda (+2,5 s).
- **Correção importante**: a página UI.BIN de 976 linhas (desde a 1.9.6/1.9.7) ocupava 8 KiB a mais de VRAM e fazia o FONT.BIN ser rejeitado ("fonts unavailable"). Voltou a 960 linhas (950 usadas); PARTICLE_SCALE 0.75 → 0.68 para caber (lascas/penas ~9% menores). Agora "fonts loaded" (VRAM 4188672).
