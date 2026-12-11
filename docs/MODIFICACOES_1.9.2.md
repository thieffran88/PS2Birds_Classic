# 1.9.2 — ELECTRIC_BUGALOO_1-6

`sprites2` da `electricity` do pássaro Short Fuse (`blocks.lua`, `BlackBirdAbility.lua`: `electricitySpriteSet` 1 = `BLACK_ELECTRO_TOP`, 2 = `ELECTRIC_BUGALOO`). A cada poucos quadros enquanto o pavio queima o jogo sorteia o conjunto: TOP sobre o pássaro ou um raio BUGALOO, maior, girado, sobre ele.
Os 6 sprites formam o terceiro pacote do `UI_FX.BIN` (`UI_FX_ELECTRIC`, ids 105-110), carregado só enquanto um pássaro de choque com pavio aceso está em cena (vale também para o power-up de onda de choque em qualquer fase); depois volta o pacote da fase. `UI_TOTAL=111`.
Teste no PCSX2: fase 481.
