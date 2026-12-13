# 1.9.28 — P_SMOKE_3 (P_SMOKE_1/2 e REDSUITS_EXPLOSION_01-09 não portados)

- **P_SMOKE_3**: levelCompleteStars1-3.lua (e giftBoxClaimBuff.lua) misturam P_SMOKE_3 aos P_STAR_1-5 na explosão de estrelas da tela de nível concluído. Agora um em cada seis fragmentos da explosão é a fumaça. O sprite entrou na página principal do UI.BIN (id 106, 960/960 linhas: guardado a 0,3x e desenhado a 1,8x; os ids dos pacotes de efeitos andaram +1, UI_COUNT=107, UI_TOTAL=291).
- **P_SMOKE_1 e P_SMOKE_2**: nenhum script do APK os referencia (só P_SMOKE_3 aparece nas listas de sprites). Não portados.
- **REDSUITS_EXPLOSION_01-09**: partícula `redSlingActivation` (delay 1,26 s, 9 quadros em 0,5 s, escala 3), disparada por `powerups/Powerup_RedsMightyFeathers.lua` quando o power-up da loja Red's Mighty Feathers é ativado. Esse power-up não existe no port (ver docs/REDS_MIGHTY_FEATHERS_POWERUP.md: falta a opção da loja, o botão na HUD, a troca do pássaro e o estilingue vermelho), então não há onde exibir a animação. Não portados; dependem de decisão sobre implementar o power-up.
- Teste PCSX2 fase 1 (Level1): na tela de nível concluído vi a explosão de estrelas com os pontinhos brancos de fumaça.
