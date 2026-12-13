# 1.9.29 — RUBY_PARTICLE_1-3 e RUST_PARTICLE_1-5 (RED_BIRD_ABILITY_TRAIL_1-3 sem uso)

- **RUBY_PARTICLE_1-3**: `particles/rubyBreak.lua` (blocks.lua, material `ruby` = ExtraRuby). Ao quebrar o rubi saem os fragmentos (gravidade 500, escala 1.5-2.2 → 1.9-2.3).
- **RUST_PARTICLE_1-5**: `particles/rustBuff.lua`, usado pelos RUSTY_TUBE_* de blocks.lua (tubos enferrujados). Ao quebrar o tubo saem lascas de ferrugem (vida 1,3 s, gravidade 150).
- Os 8 sprites ficam no pacote GEMS (UI_FX.BIN), carregado quando a fase tem ExtraRuby/ExtraAmber/ExtraAmethyst/abóbora ou RUSTY_TUBE_*. Ids dos pacotes seguintes andaram +8 (UI_TOTAL=299). Códigos de quebra novos: 23 ruby, 24 rust.
- **RED_BIRD_ABILITY_TRAIL_1-3**: nenhum script do APK os referencia (o rastro do Red usa `redBirdTrail.lua` com RED_FEATHER_1-3). Sem uso → não portados.
- Teste PCSX2: com um disparo fixo temporário (removido) vi fragmentos vermelhos de rubi e lascas marrons de ferrugem na tela. Não testei a quebra real de um bloco ExtraRuby/RUSTY_TUBE em uma fase.
