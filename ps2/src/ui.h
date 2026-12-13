/* Interface and particle sprites from UI.BIN (tools/extract_ui.py): one 128 x 960 PSMT8 page with a
   256-colour CT32 palette, kept in the VRAM left over by the stage texture slots. */
#ifndef PS2BIRDS_UI_H
#define PS2BIRDS_UI_H
#include <gsKit.h>
enum {UI_STAR_1,UI_STAR_2,UI_STAR_3,UI_NEW_HIGHSCORE,UI_MENU,UI_RESTART,UI_NEXT,UI_FAILED_PIG,UI_RESUME,UI_SOUND,UI_SOUND_OFF,
      /* PARTICLES_1: fragments (3 wood, 5 glass, 3 rock), 3 feathers per bird (red, blue, yellow,
         black, green, big brother, boomerang), 3 smoke puffs, score sprites. */
      UI_WOOD=11,UI_LIGHT=14,UI_ROCK=19,UI_FEATHER=22,UI_SMOKE=43,UI_SCORE_5K=46,
      UI_SCORE_10K=47,   /* red, blue, yellow, black, white, boomerang */
      UI_PSTAR=53,       /* P_STAR_1-5 (levelCompleteStars) */
      UI_CLOUD=58,       /* EXPLOSION_CLOUD_1-6 (explosionBuff), stored at 0.35 */
      UI_SCORE_10K_ORANGE=64,UI_SCORE_10K_PINK=65,   /* 10K_ORANGE (the globe bird) and 10K_PINK, stored after the clouds */
      UI_SCORE_1K_BLUE=66,UI_SCORE_1K_ORANGE=67,UI_SCORE_1K_PINK=68,UI_SCORE_3K_GREEN=69,UI_SCORE_3K_ORANGE=70,   /* blocks.lua block score sprites */
      UI_ELECTRO=71,UI_PUFF=76,   /* BUBBLE_PARTICLE1-5 (powerPotionExplosion, superSeedActivationBurst) */
      UI_BURP=81,   /* BURP_BUBBLE_1-4 (powerPotionBubbles) */
      UI_SCORE_CAKE=85,UI_DOUBLE=86,UI_DROP=87,UI_SHELL=88,UI_FLASH=91,UI_SPARK=92,UI_RFEATHER=93,   /* DOUBLE_SCORE_1, DROP_SMALL, EARTHQUAKE_SMOKE, EGG_SHELL_1-3 */   /* CAKE_SCORE_1 */
      UI_OFEATHER=99,   /* ORANGE_FEATHER_1-3 (orangeBuff, globe bird) */
      UI_PFEATHER=102,UI_DOT=105,   /* PINK_FEATHER_1-3 (pinkBuff), PARTICLE_SLINGDOT (trajectory dot) */
      UI_COUNT=106,   /* core sprites (UI.BIN, always in VRAM); the ids from here on are the effect packs of UI_FX.BIN */
      UI_POTION_BROKEN=106,UI_POTION_BLACK=108,UI_POTION_BLUE=112,UI_POTION_ORANGE=116,UI_POTION_EXPA=120,UI_POTION_MULTI=123,   /* AB_POTION_*: vial glass (2), smoke (4 each) and top buffs */
      UI_FLAME=125,   /* BLACK_FLAME_TOP_1-6 (Bunsen burner), in the potions pack */
      UI_BUBBLE=131,UI_CANNON=136,UI_PETAL=139,UI_FPART=143   /* CANNON_PARTICLE_1-3 (cannonShotExplosion) */,   /* BP_BUBBLE_PARTICLE_1-5 (growing bubble), in the potions pack */
      UI_AMBER=150,   /* AMBER_PARTICLE_1-3 (INGAME_BLOCKS_2) */
      UI_AMETHYST=153,   /* AMETHYST_PARTICLE_1-4 */
      UI_BAT=157,   /* BAT_FRAME_1-3 (batBuff.lua, animated) */
      UI_ELECTRIC=160,   /* ELECTRIC_BUGALOO_1-6 */
      UI_FLAG=166,UI_FLAG_EFFECT=167,   /* CHECKPOINT_FLAG, CHECKPOINT_FLAG_EFFECT */
      UI_PAPER=168,UI_RIBBON=174,   /* GIFT_WRAP_PAPER_1-6, EPISODE_CARD_GIFT_WRAP_RIBBON (1,2,3-11) */
      UI_QSMOKE=185,   /* EARTHQUAKE_SMOKE, own pack */
      UI_SEQ=186,   /* EXPLOSION_SEQUENCE2_1-5 */
      UI_LTNG=191,   /* LIGHTNING_EXPLOSION_0, _1 (burst pack) */
      UI_FSCORE=193,UI_CHOCO=205,UI_PINK=209,UI_MINT=212,UI_COIN=215,UI_CONF=220,UI_PEGG=229,UI_PFL=235,UI_GEM=245,UI_GIFTR=248,UI_GIFTB=253,UI_GIFTW=258,UI_PLANK=263,UI_PEARL=265,UI_POT=266,   /* P_EASTEREGG_1-6; P_FLOWER_1,2,3,6,7,8,9,12,13,14 */   /* P_CONFETTI_BLUE/GREEN/SILVER_1-3 (confettis* level particles) */   /* FLOWER_1-7_SCORE_1, FLOWER_7_SCORE_bone, 192: GIFT_SCORE_BLUE/RED/WHITE, GOLDPOT_SCORE_1, 201: PARTICLE_CHOCO_1-4 (cake1Break), 205: PARTICLE_PINK_1-3 (cake2Break), 208: PARTICLE_MINT_1-3 (cake3Break) */
      UI_KSEQ=269,UI_POP=278,   /* POWERUP_SEQUENCE_1-9, POP_PIG */
      UI_PSEQ=279,UI_PTRANS=282,UI_BBL=284,UI_BPOP=287,   /* POWER_POTION_SEQUENCE_1-3, POWER_POTION_TRANSFORMATION_1-2 */
      UI_TOTAL=290};
#define UI_FX_NONE (-1)
#define UI_FX_POTIONS 0   /* AB_POTION_* */
#define UI_FX_ELECTRIC 2  /* ELECTRIC_BUGALOO, while a Short Fuse bird burns */
#define UI_FX_QUAKE 5     /* EARTHQUAKE_SMOKE while Bird Quake runs */
#define UI_FX_BURST 6     /* power-up activation smoke */
#define UI_FX_PPOT 9      /* Power Potion bird trail and transformation */
#define UI_FX_KSLING 8    /* King Sling activation, POP_PIG */
#define UI_FX_FSCORE 7    /* flower block score sprites */
#define UI_FX_GIFT 4      /* episode card gift wrap burst */
#define UI_FX_FLAG 3      /* checkpoint notice */
#define UI_FX_GEMS 1      /* AMBER, AMETHYST, BAT */
void ui_set_data_path(const char *path);
int ui_init(GSGLOBAL *gs);   /* 0 without UI.BIN or VRAM: the screens fall back to text */
int ui_ready(void);
/* Loads one effect pack of UI_FX.BIN (128 x 128) into its fixed VRAM region; the sprites of the other pack are not drawn. */
void ui_fx_select(int pack);
/* Centred at (x,y); rgba 0x80808080 is the original colour. */
void ui_draw(GSGLOBAL *gs,int id,float x,float y,float scale,unsigned int rgba);
/* Rotated (radians) about its centre. */
float ui_width(int id);   /* width in pixels of the sprite at scale 1; 0 when not loaded */
void ui_draw_rotated(GSGLOBAL *gs,int id,float x,float y,float scale,float angle,unsigned int rgba);
#endif
