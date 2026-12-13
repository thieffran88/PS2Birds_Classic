# 1.9.32 — UMBRELLA_YELLOW_PARTICLE_1-4 (TRAIL_BLACK/FLOWER/WHITE sem uso no jogo)

- **UMBRELLA_YELLOW_PARTICLE_1-4**: `particles/umbrellaBuff.lua`, usada pelo guarda-chuva `BP_UMBRELLA_*` do Egg Defender (blocks.lua). Ao quebrar solta 6 fragmentos amarelos (gravidade 150, vida 1,3 s). Código de quebra 28; sprites no pacote POTIONS (Egg Defender). Visto no PCSX2 com disparo fixo temporário (removido); a quebra de um guarda-chuva real não foi testada.
- **TRAIL_WHITE_1-3**: usados só por `TrajectoryRenderer.lua` (via `MuseumBirdTrajectoryRenderer`/`MuseumMode`, ou seja, o modo Museu), pelo editor de fases e pelo tutorial animado dos menus. O modo Museu não existe no port; fora disso o rastro do pássaro nas fases comuns é o PARTICLE_SLINGDOT, que já está no port. Não portados.
- **TRAIL_BLACK_1-3 e TRAIL_FLOWER_1-3**: nenhum script de jogo os usa; TRAIL_FLOWER só aparece no editor (`editor.lua`, linhas de junta) e TRAIL_BLACK em nenhum script. Sem uso, não portados.
- Ids dos pacotes andaram +4 (UI_TOTAL=324).
