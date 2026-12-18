# 1.9.43 — balões deixam o pássaro passar (Danger Above 6-15)

- Problema: os balões (`StaticBalloon02..05`, tipo 8 "staticFragile") eram corpos sólidos; o pássaro quicava neles como na madeira e a 6-15 não podia ser concluída a 100%.
- Correção (`ps2/src/game.cpp`, `PreSolve`): quando um corpo em movimento toca um balão, o contato é desligado e o balão estoura, sem frear o pássaro (como no Android).
- Teste novo: `ps2/tests/balloon_pass_test.cpp` (6-15, varredura de ângulo/força: todo tiro que estoura um balão mantém >=60% da velocidade e a direção). Falha no código antigo.
- Pendente: os roteiros de vitória de 24 fases com balões em `campaign_test.cpp` precisam ser recalculados (receita em `tests/AUXILIARES.md`); em andamento.
