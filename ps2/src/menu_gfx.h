/* Menu graphics from MENU.BIN (tools/extract_menu.py): logo, PLAY button, episode cards,
   level buttons, stars and dots of the original, uploaded into the stage texture slots while
   a menu is open. */
#ifndef PS2BIRDS_MENU_GFX_H
#define PS2BIRDS_MENU_GFX_H
#include <gsKit.h>
enum {MG_LOGO,MG_PLAY_LEFT,MG_PLAY_MIDDLE,MG_PLAY_RIGHT,MG_SCOREBOX,MG_SCOREBOX_TEXT,MG_STARBOX,
      MG_ARROW_LEFT,MG_ARROW_RIGHT,MG_BACK,MG_LEVEL_CLOSED,MG_LEVEL_LOCK,MG_LEVEL_OPEN_1,
      MG_STARS_1=MG_LEVEL_OPEN_1+7,MG_DOT_WHITE=MG_STARS_1+3,MG_DOT_BLACK,
      MG_OPTIONS,MG_SOUNDS,MG_ABOUT,MG_OFF,MG_ABOUT_BIRDS,MG_NEWS_BUTTON,
      MG_FLY_BIRD,MG_YELL_BIRD=MG_FLY_BIRD+7,MG_CARDS=MG_YELL_BIRD+7};   /* MG_YELL_BIRD..+6: the same birds yelling (<bird>_YELL) */   /* MG_FLY_BIRD..+6: red, blue, yellow, grey, green, big brother, boomerang */
#define MG_CARD(e) (MG_CARDS+2*(e))
#define MG_TITLE(e) (MG_CARDS+2*(e)+1)
/* main_menu.lua buildBirdList rewards (extract_menu.py REWARDS), after the 22 episode cards:
   completion sprite, three-star sprite, per episode. */
#define MG_REWARD_COUNT 12
#define MG_REWARD(r) (MG_CARDS+2*22+2*(r))
#define MG_REWARD_STAR(r) (MG_CARDS+2*22+2*(r)+1)
#define MG_MAX 128
void menu_gfx_set_data_path(const char *path);
/* RovioNewsFeedPopup.lua pack (NEWS.BIN, ids NG_*): on=1 loads it over the menu slots, on=0 brings MENU.BIN back. */
enum {NG_CLOSE,NG_TAB_ON,NG_TAB_OFF,NG_ICON_1,NG_ICON_2,NG_BOOK,NG_BOX};   /* NG_BOX..+8: ME_POPUP_001..009 */
int menu_gfx_news_show(GSGLOBAL *gs,int on);
int menu_gfx_show(GSGLOBAL *gs);    /* uploads the menu pages if needed; 0 without MENU.BIN */
int menu_gfx_active(void);
void menu_gfx_release(void);         /* frees the RAM copy once a stage bank is back */
int menu_gfx_count(void);
/* credits.lua TEXT_ABOUT (pt_BR, UTF-8) read with the pages; "" without it. */
const char *menu_gfx_about(void);
/* Centred at (x,y) plus the composition offset of the sprite; scale 1 = extracted size. */
void menu_gfx_draw(GSGLOBAL *gs,int id,float x,float y,float scale,unsigned int rgba);
/* Stretched between x0 and x1 (the PLAY button middle). */
/* Stretched to the rectangle x0,y0..x1,y1 (popup frame slices and the book). */
void menu_gfx_draw_rect(GSGLOBAL *gs,int id,float x0,float y0,float x1,float y1,unsigned int rgba);
void menu_gfx_draw_span(GSGLOBAL *gs,int id,float x0,float x1,float y,float scale);
int menu_gfx_width(int id);
int menu_gfx_height(int id);
#endif
