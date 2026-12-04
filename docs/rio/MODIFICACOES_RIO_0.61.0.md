# Rio 0.61.0: estados de velocidade dos macacos (R5, getting_up)

Os macacos deixam de usar a regra única "acima de 3 por 0,3 s solta" e passam a seguir a máquina de estados por velocidade de cada definição (`animations` do `blocks.lua`, lidas no catálogo):
- **Estados:** `default`, `standing`, `getting_up` (velocidade 3 a 5), `slipping` (5 a 20), `slipping_fatal` (20 em diante). Cada um vale enquanto a velocidade fica no intervalo `[minVel, maxVel)`.
- **Troca:** o macaco entra em outro estado quando a velocidade fica no intervalo dele por `thresholdTime` (0,2 a 0,5 s conforme a definição; macacos de parede e de teto têm 0,3 a 0,5 s e `default` até a velocidade 5).
- **Soltar:** entrar em um estado com `destroyJoints` solta o que prende o macaco (grito `monkey near falling`, uma vez). Depois, se a velocidade volta para baixo do intervalo, ele volta ao estado `default`: levanta de novo.
- **Tabela:** `ps2/src/rio/monkey_states.h`, gerada por `tools/rio/pack_sprites_rio.py` (`write_monkey_states`); `game.cpp` usa a máquina genérica (`default` até 3, `slipping` acima) para definições fora da tabela.
- **Quadros:** `getting_up` mostra `MONKEY_GETUP_1` e `_3` (2 quadros por conjunto, no banco de cada episódio com macacos), `slipping` os de escorregar, `slipping_fatal` o de queda. `GameObject.anim`: 0 parado, 1 levantando, 2 escorregando, 3 queda.
- **Teste:** `monkey_test` confere a saída de repouso, a passagem por `getting_up`/`slipping`, o grito único, a solta e o retorno ao estado parado depois de pousar.
- **Verificação:** suíte completa passa; Jungle Escape 1, High Dive 5 e Market Mayhem 1 rodam até o fim no PCSX2.
- **Ainda falta (R5):** o tempo por quadro de cada definição (hoje fixo), o chefe dos macacos (`leap`) e os sons em laço.
