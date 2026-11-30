# Playtest no emulador (autoplay + `tools/emu_playtest.py`)

Uma rotina que abre fases no PCSX2 sem ninguém no controle, dá tiros e relata o que aconteceu. Serve para pegar travamentos, fases que não carregam ou não assentam, e para tirar capturas de cada episódio.

## Como funciona
- **No jogo (`ps2/src/main.c`):** se existir um `AUTOPLAY.TXT` junto dos arquivos de dados (no disco, ou na pasta do ELF), o jogo, depois de ~240 quadros de boot, abre a fase pedida, espera, dá os tiros e imprime no console linhas `AUTOPLAY ...`. Formato do arquivo: `level N` (número da fase, a partir de 1, na ordem do `CAMPAIGN.BIN`), `shots K` (padrão 3), `wait S` (segundos de espera entre os tiros, padrão 6). Sem o arquivo nada muda.
- **Os tiros** são uma lista fixa de ângulos e forças (32/75, 40/78, 26/72, 45/80, 36/76). Não é um solucionador: uma fase não vencida só mostra que carrega, assenta, aguenta os tiros e termina sem travar.
- **Na máquina de desenvolvimento (`tools/emu_playtest.py`):** para cada fase monta uma ISO de teste (ELF + dados + `AUTOPLAY.TXT`), roda o PCSX2 sem janela (`-batch -fastboot -logfile`), espera a linha `AUTOPLAY RESULT`, tira capturas da abertura e do fim e grava `report.md` e `report.json`.

## Uso
```
python3 tools/emu_playtest.py --game rio --elf PS2BIRDS_RIO.ELF --data PASTA_DOS_BIN \
        --pcsx2 pcsx2-qt --out saida [--levels episodes | 1,181,278] [--shots 3] [--timeout 300] [--display :91]
```
- `--levels episodes` (padrão) joga a primeira fase de cada episódio.
- Precisa de `pycdlib`, de um display X (por exemplo `Xvfb :91 -screen 0 1280x800x24`), do `import` do ImageMagick para as capturas e, opcionalmente, do `xdotool` (fecha o aviso de "sem dispositivo de áudio" do PCSX2 antes da primeira captura).
- A linha `AUTOPLAY` só aparece no log do PCSX2 com `-logfile` (a ferramenta já usa).

## Resultado de referência (Rio 0.58.0, uma fase de cada episódio, 3 tiros)
17 de 17 episódios correram até o fim sem travar. Fases que terminaram "LOST" com 3 tiros (essas fases têm 3 pássaros e a rotina dá 3 tiros): Jungle Escape 1, Airfield Chase 1, Rocket Rumble 1, High Dive 1, Timber Tumble 1, Hidden Harbor 1 e Treasure Hunt 1; as demais ficaram abertas com um pássaro sobrando. Nenhuma foi vencida (os tiros são fixos).

## Resultado no Classic (1.7.2)

22 de 22 fases (uma por episódio) correram até o fim. Vencidas com os tiros fixos: Poached Eggs 1-1, Mighty Hoax 4-1, Big Setup 9-1, Birdday 2-1, Surf and Turf 1-1, Short Fuse 1-1 e Tutorial 1. Siege 1 terminou LOST; as demais ficaram abertas.

## Fases escolhidas: `--levels spread`
Joga a fase do meio e a última de cada episódio (além das primeiras, de `--levels episodes`); também aceita uma lista (`--levels 315,458`).

Resultado (Classic 1.7.2 / Rio 0.58.1):
- **Classic:** 44 de 44 fases correram até o fim. Vencidas: Danger Above 7-8, Ham 'Em High 14-15, Birdday 6-8, Bad Piggies 2-8 e Flock Favorites 2-15.
- **Rio:** 33 de 34. Nenhuma vencida (tiros fixos).
- **Achado:** Rio fase 315 (Timber Tumble 20) não termina no emulador. É a fase mais pesada do Rio (436 objetos, 208 peças, 17 macacos). No PCSX2 cada passo de física passou a levar segundos e o jogo praticamente para; no host (mesmo código) a fase roda normal em ~1 s para 3000 passos. Não sei se é lentidão do emulador sem GPU (software) ou um problema real de desempenho no PS2: testei limitar a 4 passos por quadro e não mudou, então não incluí essa mudança. Registrado como pendência.
- **Diagnóstico no host (fase 315):** 106 corpos ligados por 357 juntas (muitas de solda) nunca dormem, e cada passo custa 0,28 ms contra 0,06 ms na fase vizinha (314). O gdb mostra o Box2D (`b2World::SolveTOI`, colisão contínua) acordando corpos a cada passo. Relaxar a condição `positionSolved` do sono e só acordar corpos adormecidos no `SolveTOI` não resolveram, e desligar a colisão contínua desmonta a estrutura (188 corpos acordados, 3000 contatos). Nenhuma dessas tentativas foi mantida.
- **Refinando:** os tempos de impacto vêm de 4 peças dinâmicas (3 `MACHINE_PART_WHEEL` e uma `MACHINE_PART_09`, todas em juntas de revolução) contra peças estáticas, um a cada passo, com alfa 0,01 a 0,03. Pular o tempo de impacto quando os dois corpos são lentos fez o Box2D ficar lento demais e foi descartado.

## Correção parcial da fase 315 (Classic 1.7.3 / Rio 0.58.2)
- Causa do custo alto no host: a estrutura (357 juntas) nunca passava no teste de sono do Box2D e ficava com ~100 corpos sempre acordados.
- Correção: quando todas as peças ficam paradas por 1 s (estado de mira), o jogo põe o conjunto para dormir de uma vez; um toque as acorda. Na fase 315 o custo médio por passo caiu de 0,28 para 0,17 ms e, parada, a estrutura não custa mais nada. Cinco fases do Rio refeitas no emulador deram os mesmos resultados de antes.
- A fase 315 continua sem terminar no PCSX2 sem GPU. O pico de física é um único passo de 22 ms (passo 26), então o atraso de dezenas de segundos vem provavelmente do desenho (436 objetos mais as folhas grandes, em renderização por software), e não da física. Só um teste em hardware real ou com GPU confirma.

## Roteiros que vencem (`--script`)
1. Compilar o `tests/solver4.cpp` com o `game.cpp` do Rio (`-DPS2BIRDS_RIO -DSCENE_STARTS_ASLEEP=1`) e rodar `PS2BIRDS_CAMPAIGN=CAMPAIGN.BIN solver4 INDICE 3 30 > PASTA/INDICE.txt` (índice começa em 0; 4 processos em paralelo; ~1 hora para as 458 fases).
2. `emu_playtest.py ... --script PASTA --levels N,M,...` escreve no `AUTOPLAY.TXT` as linhas `shot ÂNGULO FORÇA HABILIDADE ESPERA` e o jogo dá exatamente esses tiros, em ticks inteiros de 1/120 s (como a busca) e tocando a habilidade pelo tempo de voo.
3. Resultado (Rio 0.60.1): a busca achou roteiro para 104 das 458 fases (30 s por fase, largura 3); no PCSX2, **63 das 104 venceram**, 41 divergiram (a física do PS2 difere um pouco da do PC; a fase 3, por exemplo, termina com um alvo em pé). Nenhuma travou. A lista está em `docs/rio/ROTEIROS_VITORIA_RIO.txt`.

## Por que o PS2 diverge do PC
Rastro do voo do primeiro pássaro da fase 3 do Rio (`--trace`, 10 em 10 ticks) contra o PC: a velocidade horizontal é igual, mas a posição do PS2 anda um pouco menos a cada tick (diferença de 0,0007 após 10 ticks, 0,011 após 130). A causa é o arredondamento: a FPU do EE arredonda **em direção a zero**, o PC arredonda para o mais próximo. Com `fesetround(FE_TOWARDZERO)` no PC a diferença cai para 0,001 em 130 ticks (a variável `RTZ=1` do `solver4` liga isso). Mesmo assim o choque com as peças amplifica o resto e o resultado final difere em parte das fases: a busca com o arredondamento do PS2 achou 97 roteiros e 60 venceram no PCSX2 (62%), contra 63 de 104 (61%) da busca normal. Ou seja, o arredondamento explica o desvio do voo, mas não basta para garantir a repetição: o único teste confiável é rodar o roteiro no emulador (ou no console), e `docs/rio/ROTEIROS_VITORIA_RIO.txt` guarda só os que venceram lá.
