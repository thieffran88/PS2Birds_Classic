# Modificações 1.8.5

- `AMBER_PARTICLE_1-3` entram no `UI.BIN` (`UI_AMBER` 90-92; `UI_COUNT` 93). Estão em `PARTICLES_1` (o campo `sheet` de `amberBreak.lua` diz INGAME_BLOCKS_2, mas é só um rótulo).
- Motivo de estarem de fora: só são usados por `particles/amberBreak.lua`, o efeito de quebra do material `amber` (bloco `ExtraAmber`), e o port só tinha fragmentos de madeira/vidro/pedra.
- Ao destruir um `ExtraAmber`, saem 6 fragmentos âmbar no lugar dos fragmentos de madeira.
- Os sprites `AB_POTION_*` passam de 0,2 para 0,15 (a página está cheia: 1022 de 1024 linhas), desenhados ×5.
- Correção de regressão da 1.8.3/1.8.4: o popup de peça passou a guardar o ícone de pontos no lugar do material e os fragmentos de vidro/pedra saíam como madeira. Agora `material = kind | ícone<<8 | fragmento<<16`.
- Testado no PCSX2 (fase 548): fragmentos âmbar e fragmentos de vidro/madeira normais.
