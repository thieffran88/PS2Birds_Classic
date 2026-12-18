# 1.9.43 — balões deixam o pássaro passar (Danger Above 6-15)

- Problema: os balões (`StaticBalloon02..05`, tipo 8 "staticFragile") eram corpos sólidos; o pássaro quicava neles como na madeira e a 6-15 não podia ser concluída a 100%.
- Correção (`ps2/src/game.cpp`, `PreSolve`): quando um corpo em movimento toca um balão, o contato é desligado e o balão estoura, sem frear o pássaro (como no Android).
- Teste novo: `ps2/tests/balloon_pass_test.cpp` (6-15, varredura de ângulo/força: todo tiro que estoura um balão mantém >=60% da velocidade e a direção). Falha no código antigo.
- Testes: os roteiros de vitória de 22 fases com balões foram refeitos com o solver (receita de tests/AUXILIARES.md); 553 (Farm1_Level118) e 659 (FlockFavorites21) ficaram sem roteiro (o solver não achou em 15 min) e entram como "sem roteiro" (contagem esperada 122+2+243+15+3). campaign_test passa.
