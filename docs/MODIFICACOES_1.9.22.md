# 1.9.22 — POWER_POTION_SEQUENCE_1-3, POWER_POTION_TRANSFORMATION_1-2

- POWER_POTION_SEQUENCE_1-3: powerPotionTrail.lua (Slingshot.lua, `shotWithPowerPotion`): rastro animado de 3 quadros atrás do pássaro com a Poção. Um por 0,05 s, escala 0,6 -> 0,12.
- POWER_POTION_TRANSFORMATION_1-2: superSeedActivation.lua (Powerup_SuperSeed.lua): animação de 2 quadros no ponto da ativação (escala 0,2 -> 1).
- Novo pacote FX 9 (ids 225-229; UI_TOTAL=230); carregado só enquanto os efeitos duram. UI_FX.BIN 175 KB.
- POWER_POTION_SEQUENCE_4-7: só aparecem em shopPowerPotionReceived.lua (recebimento de poção na loja); o port não tem loja. Não portados.
- Teste PCSX2 (fase 710): com a condição de ativação forçada temporariamente (o pássaro da poção não aumentou na harness de teste), o rastro roxo e a transformação aparecem; o teste foi removido. O caminho real da poção em jogo não foi verificado.
