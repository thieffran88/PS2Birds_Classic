# 1.9.20 — PARTICLE_SLINGDOT, PINK_FEATHER_1-3

- PARTICLE_SLINGDOT: Slingshot.lua (`dotSpriteName`) desenha a trajetória com esse sprite. O port usava discos; agora usa o sprite (guardado a 0,2) sobre um anel escuro (legibilidade em céus claros). Cai nos discos se o sprite faltar.
- PINK_FEATHER_1-3: pinkBuff.lua, penas do pássaro rosa (Stella) ao colidir; antes soltava as vermelhas. Guardadas a 0,5; a página principal do UI.BIN ficou em 960/960 linhas (fontes ok).
- PARTICLE_SILVER, _SILVER_BURST, _SILVER_DIAMOND, _SILVER_SMALL, PARTICLE_SIMPLE_WHITE: brilhos de UIGlimmer (oferta especial, cartão do jogador, liga). O port não tem esses menus. Não portados.
- PARTY_STRIPE_GREEN/_PINK/_YELLOW_ORANGE e PINK_IN_BUBBLE_1: nenhum script/definição do APK os referencia. Não portados.
- Teste: PCSX2 fase 332: pontos da trajetória vistos; fontes/interface carregam (VRAM 4171776/4188672). Penas rosa não vistas em jogo.
