# 1.9.34 — Sprite 1 (SPLASH_ANGRY_BIRDS_BACKGROUND) e o conjunto de splashes.lua

Fonte: `scripts/menus/splashes.lua` desmontado com `tools/lua51_disasm.py` (evidência em `docs/evidencias/splashes.dis.txt`) e `default_conf.lua`.

- `g_splashes = {RovioSplash, AngryBirdsSplash}`; o Chillingo (SPLASH_CLICKGAMER) existe no script mas não está na lista do Classic.
- RovioSplash: fundo branco; logo SPLASH_ROVIO centrado e escalado para 70% da tela (`min(0,7·largura/w, 0,7·altura/h)`); COPYRIGHT_TEXT ancorado na borda inferior pelo pivô (237,5; 30) e, como a escala é > 1, com a mesma escala do logo; 3 s ou toque para pular.
- AngryBirdsSplash: fundo SPLASH_ANGRY_BIRDS_BACKGROUND (cobre a tela: `max(altura/h, largura/w)`, centrado); palavra "Carregando" (LOADING_*, escolhida por `TEXT_SPLASH_LOADING_SPRITE`) em (largura − margem.x, altura − margem.y), margens 0, escala 1, pivô (164, 38): canto inferior direito. Fica até 3 quadros desenhados e `initSubsystems`; depois `startMenuFlow`.
- Corrigido: o logo da Rovio ocupava 48% da altura (agora 70%, como o original), o copyright era minúsculo e a palavra "Carregando" estava centrada e ampliada 1,3× (agora no canto inferior direito, escala 1).
- Adaptação: a duração do splash de carga no original é o tempo do `initSubsystems`; no PS2 é fixa de 2 s.
