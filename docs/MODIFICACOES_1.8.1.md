# Classic 1.8.1 - câmera livre (analógico direito)

- Analógico direito: para cima aproxima, para baixo afasta (0,6x a 3x, ancorado na linha do chão), esquerda/direita deslocam a cena. O zoom volta a 1x ao carregar a fase.
- `game_camera_user` / `apply_user_camera` (game.cpp) compõem o zoom/deslocamento do jogador com a câmera da fase; o fundo com o terreno pintado é refeito quando eles mudam (pode pesar um pouco enquanto o analógico se mexe em fases com muito terreno).
- Dica "ANALÓGICO DIREITO: ZOOM E CAMERA" por ~7 s no início de cada fase e nas telas de pausa.
- Testes (`sh build.sh test`) passam; validado no emulador (zoom e deslocamento por código, sem controle físico).
