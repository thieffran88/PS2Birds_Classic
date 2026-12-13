# 1.9.35 - sprite 100 (BUTTON_ROVIONEWS) e a correção da fonte

## Sprite principal 100 e o que foi recuperado
- `scripts/menus/main_menu.lua` cria `rovioNewsFeedButton` (ImageButton, `returnValue = GOTO_ROVIO_NEWS_FEED`, som `menu_confirm`, imagem BUTTON_ROVIONEWS) e o posiciona no `layout` ao lado do botão de opções: x = x das opções + largura do botão x 1,1 x escala, mesmo y. O mesmo botão existe em `episode_selection.lua` e `level_selection.lua`; o port não tem essas telas com o botão (cartões/níveis próprios), então só o menu principal o recebe.
- Ao soltar o botão: `showRovioNewsFeedPopup()` (RovioNewsFeedPopup.lua): `g_hideRovioNewsIndicator = true` e abre a janela `RovioNewsFeedPopup` em `notificationsFrame`.
- A janela: sombra preta com alfa 0,75; caixa 0,85 x 0,65 da tela, centrada em 0,55 da altura, que entra de baixo (2 x altura) em 0,33 s; botão de fechar (MENU_NO, escala 0,65) no canto superior direito; duas abas acima da caixa (RNEWS_ICON001 + NEWSFEED_GAMES "Games", RNEWS_ICON002 + NEWSFEED_FANSHOP "Fan Shop"; aba ativa RNEWS_TAB_ACTIVE, inativa RNEWS_TAB_INACTIVE); página 1 com STICKER_BOOK como fundo; BACK/ESC fecha; `selectPage` troca de aba.
- O conteúdo das abas vem de `adSystem` (canais `NewsFeed.xp` e `NewsFeed.cpl`, `changeRovioNewsFeedChannel`): é carregado da rede e não existe no APK. Offline a janela fica sem conteúdo; o port reproduz exatamente esse estado e não inventa notícias.
- O indicador de "novidade" (`addNewStickersNotificationMarker` com `latch`) só aparece quando há conteúdo novo; sem rede nunca aparece, e não foi portado.

## Port (PS2)
- `tools/extract_menu.py`: BUTTON_ROVIONEWS entra no MENU.BIN (0,5; desenhado a 1,24 para igualar a engrenagem, porque os quatro blocos de VRAM estão cheios) e um novo `NEWS.BIN` guarda o resto (fechar, abas, ícones, STICKER_BOOK, ME_POPUP_001..009).
- `ps2/src/menu_gfx.c/.h`: `menu_gfx_news_show()` carrega o NEWS.BIN nos mesmos blocos enquanto a janela está aberta e recarrega o MENU.BIN ao fechar; `menu_gfx_draw_rect()` estica fatias.
- `ps2/src/main.c`: `news_draw()` e a navegação (engrenagem -> Direita = botão; X abre; Esquerda/Direita trocam de aba; X ou O fecham).
- Fidelidade: o menu atrás da janela não é desenhado (o NEWS.BIN ocupa os blocos); o original o mostra escurecido. Posições do ícone e do texto dentro da aba são aproximadas (o motor nativo decide a âncora).

## Correção: a fonte era recusada desde a 1.9.30
Na 1.9.30 a página de interface foi para 1024 linhas e, com a segunda paleta de 8 KiB, sobraram só 14 336 bytes de VRAM; FONT.BIN (precisa de ~17 KB) era recusado ("FONT.BIN rejected"), os textos caíam para a fonte reserva e o jogo abria direto na seleção de fases, sem o menu principal. Duas mudanças:
- `ui.c`: a paleta do pacote de efeitos divide o bloco da paleta da página (1 KiB cada).
- `tools/extract_ui.py`: empacotamento por prateleiras com primeiro encaixe (todas as prateleiras abertas), 871 linhas usadas; página de 960 linhas (`ui.c` confere h==960), de volta ao tamanho da 1.9.29.
Verificado no PCSX2: "fonts loaded (VRAM 4187648)" e o menu principal aparece.
