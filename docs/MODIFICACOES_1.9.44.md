# 1.9.44 – relatório de bugs do testador

* **Fases se desfazendo sozinhas (1-14, 2-2, 3-5, 3-14 e outras):** as peças da fase eram criadas acordadas e a pilha de blocos
  assentava, escorregava e caía antes do primeiro tiro (no PC e no emulador, até 240 px de deriva em 10 s). Agora as peças
  nascem **dormindo** (`SCENE_STARTS_ASLEEP 1`) e só acordam ao serem tocadas, como no jogo original. Medido com
  `tests/settle_one.cpp`: deriva 0 nas quatro fases (antes 90–207 px), com arredondamento normal e com arredondamento para zero (FPU do EE).
* **Porcos sem dano em quedas:** o dano só contava contatos com peças "perturbadas" pelo pássaro; uma peça ou porco que perdia o apoio
  e caía não era perturbado e seu impacto não machucava. Agora qualquer corpo móvel com velocidade > 2 u/s após o lançamento conta.
* **Ícone do cartão de memória:** os texels da textura agora têm o bit 15 ligado (opaco); com o bit desligado o navegador do cartão
  deixa o azul de fundo aparecer. **Não foi possível conferir no console.**
* Posição dos pássaros nas fases: **não tratado** (precisa de exemplos).
* Roteiros de vitória do `campaign_test` recalculados (mudou o início das fases); 30 fases sem roteiro (eram 0 a mais).
  `make test` passa, exceto `sprite_test.py` (já falhava antes).
