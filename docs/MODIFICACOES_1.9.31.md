# 1.9.31 — STALAKTITE_PARTICLE_1-4 e SUPERSEED_SEQUENCE_1-7 (STAR sem uso)

- **STALAKTITE_PARTICLE_1-4**: `particles/stalaktiteBreak.lua` (blocks.lua, estalactites `ExtraStalaktite_*`). Ao quebrar saem 4 tipos de fragmentos (gravidade 500, vida 3,5 s). Código de quebra 27; os sprites entram no pacote GEMS, carregado nas fases com estalactite. Visto no PCSX2 com disparo fixo temporário (removido); a quebra de uma estalactite real não foi testada.
- **SUPERSEED_SEQUENCE_1-7**:
  - `starBurst.lua` (level_end.lua): quando uma estrela aparece num recorde novo (`new_highscore`), 6 brilhos animados com os 7 quadros em 1,5 s (escala 0,3-0,81 até 0, gravidade 100) saem da estrela. Os sprites ficam no pacote de efeitos BURST, carregado nessa hora. No PCSX2 forcei a condição de recorde (hack temporário, removido) e o brilho aparece sobre a estrela, mas é sutil; não vi um recorde novo de verdade.
  - `goldenRain.lua`: o SUPERSEED_SEQUENCE_1 em chuva dourada quando o `BP_GOLDEN_BALLOON` (Egg Defender) estoura (código 26, pacote POTIONS). Não testado em fase.
  - Não portados: `rocketSparks`/`green_rocket` (ativação dos foguetes do Egg Defender: o port não expõe a ativação ao desenhista), `superSlingTrail` (rastro do King Sling, que o port não desenha), `redBirdFeatherTrail` (Red's Mighty Feathers, não implementado), `giftBoxGlitter`/`shopPowerupReceived`/`dailyReward*`/`cheaterStamp` (menus e lojas que o port não tem).
- **STAR**: nenhum script usa o sprite `STAR` (só aparece a string "STAR" como identificador de itens e `EPISODEG_STAR` em `starBuff.lua`). Sem uso, não portado.
- Ids dos pacotes andaram (UI_TOTAL=320).
