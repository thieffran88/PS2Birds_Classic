# 1.9.42 — som original do ovo dourado
- `goldenegg.ogg` do APK entra no banco de sons como o efeito 105 (`SFX_GOLDEN_EGG`, canal 7, sem espera), depois das variantes, então nenhum id anterior mudou (os 105 primeiros efeitos continuam byte a byte iguais ao banco da 1.9.41). Convertido pelo `tools/extract_audio.py` (lista `CLASSIC_LAST`) para ADPCM do SPU2; banco total 1.021.696 B (limite 1.048.576).
- O banner "OVO DOURADO!" (baú da 1-8 e ovos escondidos) toca esse som em vez do som das estrelas.
- Os pacotes trazem o `SOUNDS.BIN` novo; quem gera a ISO pelo gerador já recebe o som, pois o gerador lê o APK.
- Teste de ativos de áudio atualizado para 106 efeitos; testes de áudio passam. O emulador não tem saída de som aqui: confirmei que o jogo carrega o banco novo sem erro, mas **não ouvi** o som.
