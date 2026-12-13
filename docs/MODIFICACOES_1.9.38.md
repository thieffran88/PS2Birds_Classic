# 1.9.38 — correção do clarão de explosão no canto da tela
Bug: o clarão giratório (UI_FLASH) da explosão ficava fora do `if` do evento GAME_EVENT_EXPLOSION em main.c e nascia a cada quadro na última posição de explosão (0,0 = canto superior esquerdo). Ao explodir um pássaro bomba ele passava a ser desenhado no local da explosão.
Correção: o clarão agora só é criado junto com as nuvens, dentro do mesmo `if`. Compila; não testado no emulador.
