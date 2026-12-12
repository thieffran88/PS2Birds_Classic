# 1.9.24 — P_CONFETTI_BLUE/GREEN/SILVER_1-3

- confettisBlue/Green/Silver (e misturas) são `levelParticles` embutidas em 16 fases do APK (Birdday 2: H552, H555, H556, H560, H561, H564-H567, H800-H802, H804, H806, H900 e Golden Egg GE_24). O port não tinha partículas de fase; agora essas fases têm confete caindo pelo cenário (cores conforme o script da fase, tabela `confetti_mask` em main.c). Sprites no pacote FSCORE (ids 220-228; UI_TOTAL=250), selecionado para essas fases.
- P_CONFETTI_RED_1-3: usados apenas pela tela principal da liga (LeagueModernMain.lua, UIGlimmer); o port não tem a liga. Não portados.
- Aproximação: o emissor original (largura do nível, 150 partículas, vida 45 s) foi trocado por uma chuva leve na tela (~5/s, vida 9 s, deriva para a esquerda). PigFeeder.lua (confettisGreen na bomba) não existe no port.
- Teste PCSX2 fase 292 (LevelH565, verde): confete visível; fontes ok.
