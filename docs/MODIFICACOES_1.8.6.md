# Modificações 1.8.6

- `AMETHYST_PARTICLE_1-4` entram no `UI.BIN` (`UI_AMETHYST` 93-96; `UI_COUNT` 97), guardados a 0,5 (`GEM_SCALE`) e desenhados ×1,5.
- Motivo de estarem de fora: só são usados por `particles/amethystBreak.lua`, o efeito de quebra do material `amethyst` (bloco `ExtraAmethyst`); o port não tinha fragmentos próprios para ele.
- Ao destruir um `ExtraAmethyst`, saem 6 fragmentos de ametista no lugar dos de madeira (`break_frag` = 2 em `game.cpp`).
- Os `AB_POTION_*` passam de 0,15 para 0,12 (a página está 100% cheia, 1024 linhas) e são desenhados ×6,25.
- Verificado no PCSX2 com disparo forçado dos fragmentos (os frascos/âmbar seguem testados na 1.8.4/1.8.5); a quebra real do `ExtraAmethyst` não foi vista porque as fases testadas não acertaram a gema. A página de sprites não tem mais folga: o próximo sprite exigirá reduzir outros.
