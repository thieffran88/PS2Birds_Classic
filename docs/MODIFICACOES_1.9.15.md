# 1.9.15 — FLOWER_n_SCORE_1, FLOWER_7_SCORE_bone, FLOWER_PARTICLE_1/2, FLOWER_BLUE_PARTICLE, FLOWER_RED_PARTICLE

- Pétalas (flowerBuffBlue.lua / flowerBuffRed.lua): ao destruir FlowerBlue / FlowerRed (Egg Defender, 57/55 fases) saem 3 pétalas (FLOWER_PARTICLE_1/2 e a azul ou vermelha) em leque para cima, vel 75–210, vida 0,7 s. Ficam no pack de potions (que o Egg Defender já carrega).
- Sprites de pontos (blocks.lua): FLOWER3-7 → FLOWER_3..7_SCORE_1, DINO_SCORE_FRUIT_RED → FLOWER_1_SCORE_1, DINO_SCORE_NECKLACE → FLOWER_7_SCORE_bone (FLOWER2 → FLOWER_2_SCORE_1; esse bloco não está em nenhuma fase). Pack novo UI_FX_FSCORE (pack 7), carregado nas fases que têm esses blocos (e sem outro pack). Quando o pack não está carregado o número volta.
- Também corrigido: o sprite de pontos do bolo (BirthdayCake_1) estava excluído por `<=5`; agora `<=6`.
- Verificado no PCSX2: os sprites de pontos ("3000" coloridos) e as 4 pétalas renderizam (posição fixa). Não vi a explosão de pétalas num bloco real.
- FLOWER_7_SCORE_blue / FLOWER_7_SCORE_green: nenhum script os referencia (só a folha) — não portados.
