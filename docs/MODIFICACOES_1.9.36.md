# 1.9.36 — sprite 3555 (PARTICLE_SLINGDOT)
Original: Slingshot.lua drawSlingScopeTrajectory -> drawSlingScopeNative (libAngryBirdsClassic.so 0x105940). Só o power-up Mira Telescópica
(Powerup_SlingScope.lua: scopeLength 11, alpha decay, fator 1.2) desenha os pontos; sem power-up não há pontos.
Port: novo item SHOP_SCOPE na loja; pontos em t = fmod(0.2*timer,0.2)+0.2k, escala 1-t/11, alpha 1.2*(1-t/11). Removida a trajetória sempre ligada de 1.9.20.
Pendente: efeito de ativação de 1,5 s (UI_POWERUPS_SLINGSCOPE + som super_slingshot); aimAidSprite das aves (King Sling / Mighty Feathers).
Teste PCSX2: fase 332 com a mira ligada (capturas em docs/evidencias não incluídas); sem controle real/PS2 real.
