# Água do Rio: a fórmula de arrasto lida do Water.lua

Do `Water.lua` descompilado (função de recorte da superfície e laço de forças):
- **Flutuação:** `-20 × massa × min(profundidade, 4) / 4 × (1,1 se o objeto sobe, para pássaros; 1 caso contrário) × floatability`, com a profundidade medida no centroide da parte submersa. (Já implementado.)
- **Arrasto** (só peças, `controllable` falso): `x: -sinal(vx) × 0,5 × vx² × Cx × L`; `y: flutuação - 0,5 × vy² × Cy × L` (sem o sinal de vy no Lua) e, se `vy < -18`, a força vertical inteira é zerada.
- **L**, o comprimento submerso: círculo = corda na superfície (2r quando o centro está debaixo); caixa e polígono = extensão horizontal da parte abaixo da superfície.
- **C**: círculo 0,47; caixa `0,8 + |0,25 × cos(2 × ângulo)|`; polígono 0,8.

## O que testei
Troquei o arrasto do port (`0,5 v² × altura × 0,1`, escala minha) por essa fórmula (com e sem o limite que impede o arrasto de passar de `massa × |v| / dt`). A fase 335 (Hidden Harbor, com bombas d'água e pontões) passou a travar o Box2D (tempo de impacto sem fim) e, com o arrasto escalado por 0,05 a 0,3, os destroços voam a mais de 10 000 unidades (no port atual, 1 000). Voltei ao arrasto antigo; nenhuma mudança no jogo. A unidade de tempo do original (força aplicada por quadro do Lua, não por passo da física) pode explicar a diferença de escala, mas não consegui confirmar.
