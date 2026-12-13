# sprite 3 FREE — evidencias
## main_menu.lua (escolha do logo, linhas 177-186 do disassembly)
  0181 [linha 0] LOADK      R10 K('MENU_LOGO')
  0182 [linha 0] CALL       R8 args=2 results=0
  0183 [linha 0] JMP        -> 187
  0184 [linha 0] SELF       R8 R4 K('setImage')
  0185 [linha 0] LOADK      R10 K('MENU_LOGO_FREE')
  0186 [linha 0] CALL       R8 args=2 results=0
5:  0177 [linha 0] GETGLOBAL  R8 _G['g_is_free_version']
## options.lua
34:  0031 [linha 0] SETTABLE   R0 K('g_is_free_version') K(False)
73:  constantes: 0='gamelua', 1='g_updateCheckEnabled', 2=False, 3='releaseBuild', 4=True, 5='useDynamicAssets', 6='showEditor', 7='customerString', 8='amazon', 9='g_use_daily_challenge', 10='g_use_ingame_ads', 11='bingIsEnabled', 12='enableAssertions', 13='g_use_mighty_league', 14='disableShopButton', 15='svnRevisionNumber', 16='50097', 17='g_registrationEnabled', 18='androidPackageName', 19='com.rovio.angrybirds', 20='hasIaps', 21='g_is_free_version', 22='g_hasWebBrowser', 23='isPremium', 24='applyChinaRestrictions', 25='timeMachineServer', 26='dev', 27='g_rovio_account_enabled', 28='gameVersionNumber', 29='8.0.3', 30='isSeasonsAvailable', 31='cloudCatalogBundleId', 32='AmazonStorePremium', 33='g_touchScreenGestures', 34='useScaling', 35='gameId', 36='abc', 37='g_separate_powerup_highscore', 38='applyLocalization', 39='oldModeOnly', 40='isKorea', 41='isHDVersion', 42='cheatsEnabled', 43='g_use_ads'
## MENU.compo.json: MENU_LOGO_FREE = FREE(305,158)+MENU_LOGO; MENU_LOGO_FREE_HD = HD_ICON+FREE+MENU_LOGO; *_CN = variantes chinesas
## SPLASHES.compo.json: SPLASH_ANGRY_BIRDS_FREE(_HD) nao referenciados por nenhum script (splashes.dis.txt usa so SPLASH_ANGRY_BIRDS_BACKGROUND)
