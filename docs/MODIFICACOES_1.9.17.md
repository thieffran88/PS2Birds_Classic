# 1.9.17 — LIGHTNING_EXPLOSION_0/_1, METAL_PARTICLE_1-5

- LIGHTNING_EXPLOSION_0: BlackBirdAbility.lua desenha o sprite sobre todo objeto eletrocutado (escala aleatória 0,5-2, ângulo aleatório). Agora cada porco eletrocutado pela onda do pássaro Short Fuse / power-up Shockwave pisca com ele (GameObject.anim=2).
- LIGHTNING_EXPLOSION_1: Powerup_Shockwave.lua (drawShockwavePowerUpIntro) mostra-o pulsando (sin, 0,75 s) no estilingue ao ativar o power-up Shockwave (L2). Ambos no pacote FX BURST (ids 184-185; UI_TOTAL=198).
- LIGHTNING_EXPLOSION_2/_3: nenhum script os usa (não portados).
- METAL_PARTICLE_1-5: só são usados por metalBuff.lua, partícula do material "metal" de blocks.lua. Nenhum bloco/fase do APK usa esse material (a palavra aparece uma única vez, na declaração do material; os blocos "METAL" usam o material light). Não usados pelo original; não portados.
- Teste: PCSX2 (fase 481): UI e fontes carregam (VRAM 4171776/4188672). O efeito em porcos eletrocutados e a intro do Shockwave não foram vistos em quadro.
