# 1.9.3 — BLACK_FLAME_TOP_1-6 (chama do bico de Bunsen)

**Por que estavam de fora:** estão em `PARTICLES_1` (o `sheet` dos scripts diz `INGAME_BIRDS_1`, só rótulo) e são usados por `blocks.lua` na animação `flame` do bloco `BUNSEN_BURNER` (deslocamento -1,6 m) e na partícula `bombFlameBuff.lua` (listada em `particleList.lua`, mas nenhum script a dispara; não portada). As fases de laboratório com bico de Bunsen são 20 (BlackBird_1, 2, 5, 6, 17, 22, 25, 26, 28-32, 40, 44, FlockFavorites23, Farm3_henhouse, LevelGE_31, UGC1Level04, Level2000_160).

**Port:** os 6 quadros entram no pacote de poções do `UI_FX.BIN` (ids 95-100, `UI_FLAME`; 17 das 20 fases também têm frascos). `ui_fx_for_level` escolhe esse pacote quando há `BUNSEN_BURNER` e nada mais pede outro; nas fases com gemas e bico (se houver) a chama não aparece. `block_unflipped` desenha o quadro (troca a cada 5 quadros, fase por posição) sobre o bico. Ids seguintes andaram +6 (`UI_TOTAL=117`).
Posição e tamanho ajustados à vista (tempo por quadro e anchor não decodificados). Teste no PCSX2: fase 481.
