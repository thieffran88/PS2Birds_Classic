# Classic 1.8.0: dano de colisão exato entre peças e com o chão (C1)

- **Fórmula** (lida do bytecode de `AdventureModeCollisions.lua`): peça × peça = `|vA − vB| × massaA × damageMultiplier(A, padrão 1) / 10 − defesa da peça atingida`; peça × chão ou peça fixa = `|v| × damageMultiplier(chão, padrão 20) / 10 − defesa`. Só dano positivo tira `strength`; os pontos são `floor(dano aplicado) × 10`.
- **A unidade que faltava** (investigação 0.94.12/0.94.13): `xVel`/`yVel` que o nativo passa ao Lua (`updateObjectProperties`, `libAngryBirdsClassic.so` x86) são a velocidade linear do `b2Body` em unidades de física (m/s), **sem escala**. O experimento da 0.94.13 usava ×20 (unidades de mundo), o que explicava os 40 de dano por m/s no chão.
- **Pássaros** (`useLegacyCollisionPath`) continuam com a regra do impulso: o caminho legado não está nos scripts. `PS2BIRDS_APPROX_COLLISION` compila a regra antiga também para peças.
- **Teste:** com a fórmula exata e a busca rápida repetindo um tiro, 30 de 40 fases amostradas vencem (29 de 40 com a antiga): a fórmula não torna o jogo impossível.
- **Roteiros:** 468 dos 745 roteiros verificados deixaram de vencer; refeitos pela busca (um tiro repetido, depois a grade fina, depois a busca em feixe de 90 s): 389 novos, **79 fases sem roteiro** (agora 122 do jogo base sem roteiro, além de Mighty League, Year of the Goat e Siege). `make test` passa.
- **Frequência:** continua o dano uma vez por contato com aproximação acima de 0,5 (como a regra antiga); não se sabe se o nativo chama `onCollision` a cada passo.
