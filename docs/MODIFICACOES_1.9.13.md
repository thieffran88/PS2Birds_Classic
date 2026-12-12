# 1.9.13 — Fundos: composições de elementos repetidas (THEMES.BIN)

- Bug: `extract_themes.compose` repetia cada camada com o período = largura do primeiro sprite. Nas camadas que são composições de elementos espalhados (ex.: THEME_20_PARALLAX*_ELEMENTS do Egg Defender / Mighty Feathers 1) o período ficava minúsculo e as dezenas de cópias se sobrepunham: faixas de estrelas e torres em fila.
- Correção: quando o primeiro sprite tem menos da metade da largura da composição, o período passa a ser a largura da composição.
- 24 temas mudaram (theme2-8, 10-15, 18, 21, 23-28, themeUGC, themeUGC_NASA, themeBD7); conferidos lado a lado (antes/depois) em 6 deles e no jogo (Mighty Feathers 1).
