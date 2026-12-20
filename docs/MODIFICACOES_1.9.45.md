# 1.9.45 – peças flutuando (relato do testador)

* **Causa:** desde a 1.9.44 as peças nascem dormindo. Quando um apoio era destruído, as peças que estavam em cima continuavam
  dormindo e ficavam penduradas no ar (um quadro de madeira com um porco, sem nada embaixo).
* **Correção:** (1) ao destruir uma peça, quem estava encostado nela ou ligado por junta acorda; (2) depois do primeiro lançamento,
  a cada 0,25 s toda peça dormindo sem apoio a menos de 0,4 unidades acorda e cai. O apoio é medido pela distância entre as formas,
  porque contatos de corpos dormindo nunca ganham manifold (`IsTouching()` é falso para tudo que está parado).
* O cenário continua parado antes do primeiro tiro (deriva 0 em 1-14, 2-2, 3-5, 3-14).
* `tests/support_test.cpp` (fora do `make test`): `support_test PRIMEIRA ULTIMA` dá um tiro em cada fase e conta peças dormindo
  no ar; 0 nas 1006 fases (com só o primeiro conserto eram 84 fases).
* Roteiros do `campaign_test` recalculados de novo (a física mudou): 242 refeitos, 9 fases sem roteiro além das já conhecidas.
  A asserção de eventos de porco aceita "um porco morre e outro nasce no mesmo passo" (Short Fuse 2-13).
* **Não visto no console.** No emulador 3-5 segue firme; o caso do vídeo (fase desconhecida) não foi reproduzido.
