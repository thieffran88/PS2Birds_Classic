# 1.9.0 — efeitos em pacotes (UI_FX.BIN)

**Problema:** a página de interface (`UI.BIN`, 128×1024) estava 100 % cheia e a VRAM livre no fim do quadro é de só ~14 KB; em 8 dos 83 bancos de sprites (167 fases: Poached Eggs 1, Mighty Hoax 4, Big Setup 11, Mine and Dine 15-17, Flock Favorites 1, Golden Eggs 2) não sobra nada.

**Solução:**
- `UI.BIN` agora só tem os 71 sprites do núcleo (botões, estrelas, partículas, placares), em 128×960 (915 linhas usadas). Placares 5K/10K/1K/3K a 0,40 e nuvens a 0,30 (redesenhados com fator de ampliação).
- Novo `UI_FX.BIN` (`PBFX` v1): dois pacotes 128×128 PSMT8 com paleta própria, ids 71-99:
  - pacote 0 – `AB_POTION_*` (frascos de poção), armazenado a 0,5 e ampliado ×1,5 pelo `ui_draw` (zoom na tabela);
  - pacote 1 – `AMBER_PARTICLE`, `AMETHYST_PARTICLE`, `BAT_FRAME` a 0,75.
- Região de VRAM fixa (16 KB + 1 KB de paleta) reservada em `ui_init` antes das fontes; `ui_fx_select(pack)` envia só o pacote que a fase usa (frasco `BLACKBIRD_VIAL_*` → poções; `ExtraAmber`/`ExtraAmethyst`/`SCORE_PUMPKIN` → gemas/morcegos). Funciona em todas as 1006 fases, inclusive nas de banco cheio.
- Corrigido: o fator de crescer/encolher da fumaça valia para todo sprite ≥ `UI_CLOUD` (âmbar, morcegos, poções); agora só nuvens, fumaça e fumaça de poção.
- `UI_FX.BIN` entra no Makefile, `gerar_iso.py`, `emu_playtest.py` e nos zips.

Teste no PCSX2: fases 485 (poções), 548 (gemas/morcegos) e 1 (banco cheio, sem pacote) desenham núcleo e efeitos corretamente.
