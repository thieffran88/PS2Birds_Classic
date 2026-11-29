# Rio 0.59.0: animações dos macacos

- **Quadros novos** (tools/rio/extract_sprites_rio.py, `monkey_frames`): para cada macaco (em pé, na parede e pendurado, nas duas versões) entram no banco o 3º quadro padrão, o piscar, o riso (2 quadros), o escorregar (2 quadros) e o cair. Custo: cerca de 0,5 MB de textura por episódio que tem macacos.
- **Tabela** `monkey_frames` em ps2/src/rio/definition_sprites.h (gerada por pack_sprites_rio.py).
- **Estado de animação** (`GameObject.anim`, game.cpp): 0 parado, 1 prestes a soltar (andando a mais de 3 por menos de 0,3 s), 2 soltou e cai.
- **Desenho** (`monkey_frame`, main.c): padrão alternando dois quadros a cada 0,75 s; pisca por cerca de 8 quadros a cada 300 (cada macaco em um momento diferente); escorrega com 2 quadros; cai com o quadro de queda; ri (2 quadros) quando a fase é perdida.
- **Teste:** monkey_test confere anim 0 em repouso, 1 antes de soltar e 2 depois.
- **Resultado:** no emulador, Jungle Escape 1 perdida mostra o macaco rindo; no host, High Dive 5 (bd_05) tem 12 macacos parados em repouso e eles escorregam e caem depois de um tiro.
- **Ainda falta (R5):** a animação `getting_up` (levantar), a mudança do tempo por quadro de cada definição, o riso sonoro e os sons em laço, e as animações do chefe dos macacos.
