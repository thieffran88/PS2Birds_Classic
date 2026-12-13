# 1.9.40 — ovos dourados salvos; Triângulo abre o baú
- Em POACHED EGGS 1-8, **Triângulo** abre o baú (enquanto o ovo ainda está nele; depois disso o Triângulo volta a reiniciar a fase). A dica na tela diz "TRIANGULO: ABRIR O BAU".
- O ovo achado é gravado no cartão de memória: o bit 30 da pontuação da fase é a marca do ovo (`SAVE_EGG_FLAG`), a pontuação fica nos 30 bits baixos (`SAVE_SCORE_MASK`). O tamanho e a versão do save não mudam, então saves antigos continuam válidos. O carregamento junta as marcas (nunca apaga um ovo).
- O jogo grava assim que o ovo é achado (`save_mc_request`) e nas gravações normais.
- Limites: um ELF anterior à 1.9.40 rejeita um save com ovo (valor acima de 1e9); o som é o das estrelas; só o ovo do baú da fase 1-8 foi portado.
- Teste novo em `tests/save_test.cpp` (marca do ovo no codec). Não testei no emulador o aperto do Triângulo nem a gravação no cartão.
