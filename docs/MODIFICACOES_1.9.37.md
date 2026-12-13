# 1.9.37 — sprite 3749 (P_STAR_1)
Original: particles/levelCompleteStars1/2/3.lua (particleList), disparados por menus/level_end.lua (addParticles('levelCompleteStarsN',40,x,y,w/3,h/3,...)).
Parâmetros: 40 partículas por estrela; ângulos (graus, 0=direita, y p/ baixo) 160..260 / -150..-30 / 20..-70 (estrela 1/2/3: esquerda, cima, direita);
velocidade 400-1600 / 300-1000 / 400-1600; gravidade Y 300; vida 5 s; escala 0,5..2 -> 0,2; ângulo inicial -180..180; vel. angular 2..8; sprites P_STAR_1-5 + P_SMOKE_3.
Port: substitui a rajada antiga (20 partículas, círculo completo, 1 s, fade) por esses parâmetros. Suposições não verificadas no binário: unidade da velocidade angular (rad/s) e área de emissão (w/3 x h/3).
Pendente: giftBoxClaimBuff.lua (caixa de presente, não portada); levelCompleteStars4.
