# 1.9.11 — EXPLOSION, EXPLOSION_PARTICLE1, EXPLOSION_SEQUENCE2_1-5

- EXPLOSION (particles/explosion.lua, addParticles em gamelogic.lua createExplosion): flash que gira (11 rad/s) e encolhe em 0,25 s no ponto de cada explosão (TNT, bombas...), junto das nuvens que já existiam. Na página principal (UI.BIN), guardado a 0.3.
- EXPLOSION_PARTICLE1 (powerupBurst.lua / PowerupEffect.lua): 40 faíscas (vel 125–500, gravidade 300) ao ativar um power-up (L2 / R2). Página principal, guardado a 0.4.
- EXPLOSION_SEQUENCE2_1-5 (powerupBuff.lua): animação de fumaça de 5 quadros (0,72 s, gravidade -10) na ativação. Pack novo UI_FX_BURST (pack 6), carregado por 1,2 s após a ativação.
- Não usado no port: saberBuff (bloco com sabre de luz, sem fase) e superSlingBurst/King Sling (esse usa EXPLOSION_PARTICLE1 em outra direção; não ligado).
- Fontes continuam carregando ("fonts loaded").
