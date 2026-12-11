# Modificações 1.8.7

- `BAT_FRAME_1-3` entram no `UI.BIN` (`UI_BAT` 97-99; `UI_COUNT` 100), guardados a 0,3 (`BAT_SCALE`) e desenhados ×2,5.
- Motivo de estarem de fora: só são usados por `particles/batBuff.lua`, a partícula de quebra do bloco `SCORE_PUMPKIN` (a abóbora das fases de Halloween), uma animação de 3 quadros de morcegos que sobem.
- Ao destruir um `SCORE_PUMPKIN` saem 5 morcegos que sobem sem gravidade e batem as asas (quadros trocados a 12 por segundo); não saem fragmentos de madeira (`break_frag` = 3).
- Correção: desde a 1.8.5 os fragmentos de âmbar e ametista saíam sem gravidade (herdavam a regra da fumaça dos frascos); agora só a fumaça dos frascos sobe e os fragmentos caem.
- Os `AB_POTION_*` passam de 0,12 para 0,1 (a página continua 100% cheia) e são desenhados ×7,5.
- Testado no PCSX2 (fase 590, Farm3_pumpkinparty): morcegos animados subindo.
