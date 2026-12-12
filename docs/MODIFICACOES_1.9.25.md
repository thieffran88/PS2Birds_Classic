# 1.9.25 — P_EASTEREGG_1-6, P_FLOWER_1,2,3,6,7,8,9,12,13,14

- easterEggPuff.lua (bloco EASTER_EGG1; EASTER_EGG2/3 não têm partícula) usa P_EASTEREGG_1-6; flower1Buff..flower7Buff (FLOWER1..FLOWER7) usam: F1 P_FLOWER_1/2, F2 7/8, F3 13, F4 3/6, F5 9, F6 12, F7 14. Ao quebrar o bloco, 6 pedaços sobem (vy -225..-375, vx ±75, escala do original) e caem girando. Os sprites ficaram no pacote FSCORE (ids 229-244; UI_TOTAL=266), selecionado nas fases com EASTER_EGG1 e FLOWER*.
- P_FLOWER_4, _5, _10, _11: nenhum script os referencia. Não portados.
- windthingBuff.lua (WIND_THING, usa P_FLOWER_1/7/3) – o bloco WIND_THING não existe no port.
- Teste PCSX2 fase 576 (Farm2_balloons, EASTER_EGG1): carrega, fontes ok; partículas pequenas, sem quadro conclusivo. Fase com FLOWER* não rodada.
