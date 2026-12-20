/* Version shown on the title and in the diagnostics (the Rio port has its own repository, PS2Birds-Rio). */
#define GAME_VERSION "1.9.45"
#define GAME_NAME "PS2Birds Classic"
#include <tamtypes.h>
#include <kernel.h>
#include <timer.h>
#include <sifrpc.h>
#include <loadfile.h>
#include <libpad.h>
#include <gsKit.h>
#include <dmaKit.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include "game.h"
#include "menu.h"
#include "level_end.h"
#include "music.h"
#include "ui.h"
#include "font.h"
#include "menu_gfx.h"
#include "background.h"
#include "cutscene.h"
#include "scenes.h"
#include "sprites.h"
/* Piece-to-sprite table of the Classic. */
#ifndef PS2BIRDS_DEFINITION_SPRITES
#define PS2BIRDS_DEFINITION_SPRITES "definition_sprites.h"
#endif
#include PS2BIRDS_DEFINITION_SPRITES
#include "save_mc.h"
#include "audio.h"
#include "save_assets.h"

static GSGLOBAL *gs;
static char pad_buffer[256] __attribute__((aligned(64)));
static int pad_open;

/* Small built-in 5x7 alphabet: no external fonts or files needed to boot. */
static const char alphabet[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789:.-/+*";
static const unsigned char glyphs[][7] = {
 {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},{14,17,16,16,16,17,14},
 {30,17,17,17,17,17,30},{31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
 {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},{14,4,4,4,4,4,14},
 {7,2,2,2,2,18,12},{17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
 {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},{14,17,17,17,17,17,14},
 {30,17,17,30,16,16,16},{14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
 {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},{17,17,17,17,17,17,14},
 {17,17,17,17,17,10,4},{17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
 {17,17,10,4,4,4,4},{31,1,2,4,8,16,31},
 {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},{14,17,1,2,4,8,31},
 {30,1,1,14,1,1,30},{2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
 {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},{14,17,17,14,17,17,14},
 {14,17,17,15,1,1,14},{0,4,4,0,4,4,0},{0,0,0,0,0,4,4},
 {0,0,0,31,0,0,0},{1,2,2,4,8,8,16},{0,4,4,31,4,4,0},
 {4,4,31,14,14,27,17}
};

static u64 color(int r, int g, int b) { return GS_SETREG_RGBAQ(r,g,b,0x80,0); }
static void rect(float x, float y, float w, float h, u64 c)
{ gsKit_prim_sprite(gs, x,y,x+w,y+h,1,c); }

/* The built-in 5 x 7 pixel font: crisp at small sizes (used on the pills of the button prompts). */
static void pixel_text(float x, float y, int scale, u64 c, const char *s)
{
    for (; *s; s++, x += scale * 6) {
        const char *at = strchr(alphabet, *s);
        if (!at || *s == ' ') continue;
        const unsigned char *glyph = glyphs[at - alphabet];
        for (int row=0; row<7; row++)
            for (int col=0; col<5; col++)
                if (glyph[row] & (16 >> col))
                    rect(x+col*scale,y+row*scale,scale,scale,c);
    }
}
static void text(float x, float y, int scale, u64 c, const char *s)
{
    if(font_ready()){
        /* Original FONT_BASIC (white fill, black outline) tinted with the colour. */
        unsigned r=(unsigned)(c&255),gr=(unsigned)((c>>8)&255),b=(unsigned)((c>>16)&255);
        font_draw(gs,FONT_BASIC,x,y-2*scale,0.23f+0.48f*scale,FONT_LEFT,(r/2)|((gr/2)<<8)|((b/2)<<16)|(0x80u<<24),s);
        return;
    }
    pixel_text(x,y,scale,c,s);
}

static void disk(float x, float y, float radius, u64 c)
{
    /* Scanline sprites share the same GS path as text and UI rectangles. */
    for (int row=-(int)radius; row<(int)radius; row++) {
        float offset=row+0.5f;
        float half=sqrtf(fmaxf(0,radius*radius-offset*offset));
        rect(x-half,y+row,half*2,1,c);
    }
}

/* ---- Button prompts. The PlayStation glyphs are drawn with primitives (a coloured ring and symbol
   on a dark centre, like the face-button icons of a PlayStation prompt set; the d-pad and
   shoulder buttons in pale blue-grey), so they need no texture and work on every screen. A hint
   string marks them with braces: "{X} CONFIRMAR   {PADLR} ESCOLHER". ---- */
enum {G_CROSS,G_CIRCLE,G_TRIANGLE,G_SQUARE,G_PAD,G_PAD_UD,G_PAD_LR,G_L1,G_L2,G_R1,G_R2,G_R3,G_START,G_SELECT,G_NONE};
/* The functions below are kept out of line on purpose. Inlined into the very large render(), the
   build showed a black screen in PCSX2 from the first frame (the cause was not found; keeping them
   separate fixed it, and unrelated size changes to the program did not bring it back). */
static int glyph_of(const char *t,int n){
    static const struct {const char *name;int g;} tab[]={{"X",G_CROSS},{"O",G_CIRCLE},{"T",G_TRIANGLE},{"Q",G_SQUARE},
        {"PAD",G_PAD},{"PADUD",G_PAD_UD},{"PADLR",G_PAD_LR},{"L1",G_L1},{"L2",G_L2},{"R1",G_R1},{"R2",G_R2},{"R3",G_R3},
        {"START",G_START},{"SELECT",G_SELECT}};
    for(unsigned i=0;i<sizeof(tab)/sizeof(tab[0]);i++)if((int)strlen(tab[i].name)==n && !strncmp(tab[i].name,t,(size_t)n))return tab[i].g;
    return G_NONE;
}
static const char *const glyph_label[]={"L1","L2","R1","R2","R3","START","SELECT"};
static int glyph_pixels(float s){int ps=(int)(s/16+0.5f);return ps<1?1:ps;}   /* pixel-font scale that suits a glyph of size s */
static float glyph_width(int g,float s){
    if(g<G_L1 || g>G_SELECT)return s;
    int ps=glyph_pixels(s);return (float)strlen(glyph_label[g-G_L1])*6*ps+6*ps;
}
static void glyph_triangle(float cx,float cy,float r,u64 c){   /* apex up; r = circumradius */
    float top=cy-r,bottom=cy+r*0.5f,half=r*0.866f;
    for(float y=top;y<bottom;y+=1){float t=(y-top)/(bottom-top);rect(cx-half*t,y,half*2*t,1,c);}
}
__attribute__((noinline)) static void glyph_draw(int g,float cx,float cy,float s){
    const u64 dark=color(26,30,42),light=color(174,189,208),dim=color(92,106,128);
    if(g<=G_SQUARE){
        static const unsigned char rgb[4][3]={{122,132,196},{224,88,84},{0,190,168},{224,112,150}};   /* cross, circle, triangle, square */
        u64 c=color(rgb[g][0],rgb[g][1],rgb[g][2]);
        float ring=fmaxf(1.5f,s*0.09f),r=s*0.27f,t=fmaxf(1.6f,s*0.11f);
        disk(cx,cy,s/2,c);disk(cx,cy,s/2-ring,dark);
        if(g==G_CROSS){for(float i=-r;i<=r;i+=0.6f){rect(cx+i-t/2,cy+i-t/2,t,t,c);rect(cx+i-t/2,cy-i-t/2,t,t,c);}}
        else if(g==G_CIRCLE){disk(cx,cy,r,c);disk(cx,cy,r-t,dark);}
        else if(g==G_SQUARE){rect(cx-r,cy-r,2*r,2*r,c);rect(cx-r+t,cy-r+t,2*(r-t),2*(r-t),dark);}
        else{glyph_triangle(cx,cy+r*0.1f,r*1.15f,c);glyph_triangle(cx,cy+r*0.1f+t*0.6f,r*1.15f-t*1.7f,dark);}
        return;
    }
    if(g<=G_PAD_LR){   /* d-pad: a plus; the arms the hint stands for are bright, the others dim */
        float a=s*0.36f;
        rect(cx-s/2,cy-a/2,s,a,g==G_PAD_UD?dim:light);
        rect(cx-a/2,cy-s/2,a,s,g==G_PAD_LR?dim:light);
        return;
    }
    /* shoulder buttons, START and SELECT: a rounded pill with the name on it */
    const char *l=glyph_label[g-G_L1];int ps=glyph_pixels(s);float w=glyph_width(g,s),h=(float)(7*ps+6*ps),r=h/2;
    rect(cx-w/2+r,cy-h/2,w-2*r,h,light);disk(cx-w/2+r,cy,r,light);disk(cx+w/2-r,cy,r,light);
    pixel_text(cx-((float)strlen(l)*6*ps-ps)/2,cy-3.5f*ps,ps,dark,l);
}
static float text_px(int scale,const char *s){return font_ready()?font_width(FONT_BASIC,s,0.23f+0.48f*scale):(float)strlen(s)*6*scale;}
/* Draws (or only measures) a hint line and returns its width. y is the text() y. */
__attribute__((noinline)) static float hint_run(float x,float y,int scale,u64 col,const char *s,int draw){
    float size=16.0f*scale,cx=x;
    for(const char *p=s;*p;){
        if(*p=='{'){
            const char *e=strchr(p,'}');int g=e?glyph_of(p+1,(int)(e-p-1)):G_NONE;
            if(g!=G_NONE){float w=glyph_width(g,size);if(draw)glyph_draw(g,cx+w/2,y+5.5f*scale,size);cx+=w+size*0.2f;p=e+1;continue;}
        }
        char seg[96];int n=0;seg[n++]=*p++;
        while(*p && *p!='{' && n<95)seg[n++]=*p++;
        seg[n]=0;if(draw)text(cx,y,scale,col,seg);cx+=text_px(scale,seg);
    }
    return cx-x;
}
__attribute__((noinline)) static void hint(float x,float y,int scale,int center,u64 col,const char *s){
    float w=hint_run(0,0,scale,col,s,0);hint_run(center?x-w/2:x,y,scale,col,s,1);
}
/* The memory-card status ("... - L1: TENTAR") with the L1 prompt as a glyph. */
__attribute__((noinline)) static void mc_status(float x,float y,u64 col){
    char buf[96];size_t n=0;
    for(const char *p=save_mc_status();*p && n<88;){
        if(!strncmp(p,"L1:",3)){memcpy(buf+n,"{L1}",4);n+=4;p+=3;}
        else buf[n++]=*p++;
    }
    buf[n]=0;hint(x,y,1,0,col,buf);
}

static unsigned int visual_frame;
static int monkeys_laugh;   /* unused since the Rio left (kept so the ELF stays identical) */
static float render_scale,render_pixels,render_ground,render_sling_x,render_sling_y;
static void ui_fx_for_level(const Game *g);
static int confetti_mask(const char *script);
static int act_seq;   /* power-up activations (L2 / R2): powerupBurst sparks + powerupBuff smoke */
static int lt_on,lt_loaded;   /* LIGHTNING_EXPLOSION_* (burst pack) shown on electrocuted pigs */
static int elec_on,elec_loaded;   /* the electricity pack is in VRAM while a Short Fuse bird burns */
static void bird(float x,float y,float radius,int type,float angle,int collided,float fuse,int special_used)
{
    /* GlobeBird: puffed sprite is stored at half resolution; fuse carries the puffed size (0..1). */
    if(type==BIRD_PUFFER_TYPE && fuse>0){sprite_draw(gs,SPR_BIRD_PUFFER_2,x,y,(render_scale/render_pixels)*SPRITE_MASK_SCALE*fuse,angle);return;}
    int id=type==BIRD_SHOCK_TYPE?(collided?SPR_BIRD_GREY_BLUE_FLYING:SPR_BIRD_GREY_BLUE):type==BIRD_PINK_TYPE?(special_used?SPR_BIRD_PINK_RELEASE:SPR_BIRD_PINK):type==BIRD_PUFFER_TYPE?SPR_BIRD_PUFFER_1:type==BIRD_BIG_TYPE?SPR_BIRD_BIG_BROTHER:type==BIRD_EGG_TYPE?SPR_DROPPABLE_EGG:type==BIRD_WHITE_TYPE?((collided || special_used)?SPR_BIRD_GREEN_COLLISION:fuse==-2?SPR_BIRD_GREEN:SPR_BIRD_GREEN_FLYING):type==BIRD_BLACK_TYPE?(fuse>=0?(fuse<0.33f?SPR_BIRD_GREY_1:fuse<0.66f?SPR_BIRD_GREY_2:SPR_BIRD_GREY_3):fuse==-2?SPR_BIRD_GREY:SPR_BIRD_GREY_FLYING):type==BIRD_GREEN_TYPE?(collided?SPR_BIRD_BOOMERANG_COLLISION:special_used?SPR_BIRD_BOOMERANG_SPECIAL:SPR_BIRD_BOOMERANG):type==BIRD_BLUE_TYPE?(collided?SPR_BIRD_BLUE_COLLISION:SPR_BIRD_BLUE):type==BIRD_YELLOW_TYPE?(collided?SPR_BIRD_YELLOW_COLLISION:SPR_BIRD_YELLOW):SPR_BIRD_RED;
    sprite_draw(gs,id,x,y,(render_scale/render_pixels)*(radius/6.0f),angle);
    /* showFlame (BlackBirdAbility.lua, blocks.lua electricity): once its fuse is lit the Short Fuse bird crackles; one of the five
       BLACK_ELECTRO_TOP sprites on top of it, changed every few frames. Stored at 0.5, drawn at the size of the bird sprite. */
    if(type==BIRD_SHOCK_TYPE && collided){static unsigned tick;static int set,frame;
        if(tick++%4==0){set=rand()%2;frame=rand()%(set?6:5);}   /* electricitySpriteSet 1 (TOP, above) or 2 (BUGALOO, over the bird) */
        elec_on=1;ui_fx_select(UI_FX_ELECTRIC);
        if(set)ui_draw_rotated(gs,UI_ELECTRIC+frame,x,y,0.9f*(radius/6.0f),(frame*1.3f+tick/4)*0.5f,0x80808080);
        else ui_draw(gs,UI_ELECTRO+frame,x,y-radius*1.6f,2.0f*(radius/6.0f),0x80808080);}
}
static void pig(const GameObject *o)
{
    typedef struct {const char *name;int normal,blink,hurt;} PigSprites;
    static const PigSprites pig_sprites[]={
     {"MediumPiglette",SPR_PIG_BASIC_MEDIUM_01,SPR_PIG_BASIC_MEDIUM_01_BLINK,SPR_PIG_BASIC_MEDIUM_02},
     {"LargePiglette",SPR_PIG_BASIC_BIG_01,SPR_PIG_BASIC_BIG_01_BLINK,SPR_PIG_BASIC_BIG_02},
     {"HelmetPiglette",SPR_PIG_HELMET_01,SPR_PIG_HELMET_01_BLINK,SPR_PIG_HELMET_02},
     {"GrandpaPiglette",SPR_PIG_MUSTACHE_01,SPR_PIG_MUSTACHE_01_BLINK,SPR_PIG_MUSTACHE_02},
     {"KingPiglette",SPR_PIG_KING_01,SPR_PIG_KING_01,SPR_PIG_KING_02},
     {"SmallPiglette",SPR_PIG_BASIC_SMALL_01,SPR_PIG_BASIC_SMALL_01_BLINK,SPR_PIG_BASIC_SMALL_02},
    };
    /* Pigs added from blocks.lua (e.g. the bearded king of Bird Island) use their own sprite. */
    for(const DefinitionSprite *d=definition_sprites;d->definition;d++)if(!strcmp(o->definition,d->definition)){sprite_draw(gs,d->sprite,o->x,o->y,(render_scale/render_pixels)*d->scale,o->angle);return;}
    /* Unknown pig definitions fall back to the small pig (last entry). */
    const PigSprites *set=&pig_sprites[sizeof(pig_sprites)/sizeof(pig_sprites[0])-1];
    for(unsigned int i=0;i<sizeof(pig_sprites)/sizeof(pig_sprites[0]);i++)if(!strcmp(o->definition,pig_sprites[i].name)){set=&pig_sprites[i];break;}
    int id=o->health<0.5f?set->hurt:(visual_frame%240<8)?set->blink:set->normal;
    /* The king pig frames are stored at half resolution. */
    float scale=(render_scale/render_pixels)*(!strcmp(set->name,"KingPiglette")?SPRITE_MASK_SCALE:1);
    sprite_draw(gs,id,o->x,o->y,scale,0);
    /* BlackBirdAbility.lua: an electrocuted pig flickers with LIGHTNING_EXPLOSION_0 (random scale 0.5-2, random angle, redrawn every few frames). */
    if(o->anim==2){static unsigned lt;lt++;lt_on=1;ui_fx_select(UI_FX_BURST);
        if(ui_width(UI_LTNG)>0){const float s=0.55f+((lt/3+(unsigned)(o->x*7))%7)*0.16f;ui_draw_rotated(gs,UI_LTNG,o->x,o->y,s,((lt/3)%5)*0.35f,0x80808080);}}
}
typedef struct {const char *name;int frames[4];} BlockSprites;
static const BlockSprites block_sprites[]={
 {"WoodBlock1",{SPR_BLOCK_WOOD_1_1,SPR_BLOCK_WOOD_2_1,SPR_BLOCK_WOOD_3_1,SPR_BLOCK_WOOD_4_1}},
 {"WoodBlock2",{SPR_BLOCK_WOOD_1_2,SPR_BLOCK_WOOD_2_2,SPR_BLOCK_WOOD_3_2,SPR_BLOCK_WOOD_4_2}},
 {"WoodBlock3",{SPR_BLOCK_WOOD_1_3,SPR_BLOCK_WOOD_2_3,SPR_BLOCK_WOOD_3_3,SPR_BLOCK_WOOD_4_3}},
 {"WoodBlock4",{SPR_BLOCK_WOOD_1_4,SPR_BLOCK_WOOD_2_4,SPR_BLOCK_WOOD_3_4,SPR_BLOCK_WOOD_4_4}},
 {"WoodBlock5",{SPR_BLOCK_WOOD_1_5,SPR_BLOCK_WOOD_2_5,SPR_BLOCK_WOOD_3_5,SPR_BLOCK_WOOD_4_5}},
 {"WoodBlock6",{SPR_BLOCK_WOOD_1_6,SPR_BLOCK_WOOD_2_6,SPR_BLOCK_WOOD_3_6,SPR_BLOCK_WOOD_4_6}},
 {"WoodBlock7",{SPR_BLOCK_WOOD_1_7,SPR_BLOCK_WOOD_2_7,SPR_BLOCK_WOOD_3_7,SPR_BLOCK_WOOD_4_7}},
 {"WoodBlock8",{SPR_BLOCK_WOOD_1_8,SPR_BLOCK_WOOD_2_8,SPR_BLOCK_WOOD_3_8,SPR_BLOCK_WOOD_4_8}},
 {"WoodBlock9",{SPR_BLOCK_WOOD_4X4_1,SPR_BLOCK_WOOD_4X4_2,SPR_BLOCK_WOOD_4X4_3,SPR_BLOCK_WOOD_4X4_4}},
 {"WoodBlock10",{SPR_BLOCK_WOOD_10X1_1,SPR_BLOCK_WOOD_10X1_2,SPR_BLOCK_WOOD_10X1_3,SPR_BLOCK_WOOD_10X1_4}},
 {"WoodBlock11",{SPR_BLOCK_WOOD_TRIANGLE_L_1,SPR_BLOCK_WOOD_TRIANGLE_L_2,SPR_BLOCK_WOOD_TRIANGLE_L_3,SPR_BLOCK_WOOD_TRIANGLE_L_4}},
 {"WoodBlock12",{SPR_BLOCK_WOOD_TRIANGLE_M_1,SPR_BLOCK_WOOD_TRIANGLE_M_2,SPR_BLOCK_WOOD_TRIANGLE_M_3,SPR_BLOCK_WOOD_TRIANGLE_M_4}},
 {"LightBlock9",{SPR_BLOCK_LIGHT_4X4_1,SPR_BLOCK_LIGHT_4X4_2,SPR_BLOCK_LIGHT_4X4_3,SPR_BLOCK_LIGHT_4X4_4}},
 {"LightBlock10",{SPR_BLOCK_LIGHT_10X1_1,SPR_BLOCK_LIGHT_10X1_2,SPR_BLOCK_LIGHT_10X1_3,SPR_BLOCK_LIGHT_10X1_4}},
 {"LightBlock11",{SPR_BLOCK_LIGHT_TRIANGLE_L_1,SPR_BLOCK_LIGHT_TRIANGLE_L_2,SPR_BLOCK_LIGHT_TRIANGLE_L_3,SPR_BLOCK_LIGHT_TRIANGLE_L_4}},
 {"LightBlock12",{SPR_BLOCK_LIGHT_TRIANGLE_M_1,SPR_BLOCK_LIGHT_TRIANGLE_M_2,SPR_BLOCK_LIGHT_TRIANGLE_M_3,SPR_BLOCK_LIGHT_TRIANGLE_M_4}},
 {"StoneBlock9",{SPR_BLOCK_ROCK_4X4_1,SPR_BLOCK_ROCK_4X4_2,SPR_BLOCK_ROCK_4X4_3,SPR_BLOCK_ROCK_4X4_4}},
 {"StoneBlock10",{SPR_BLOCK_ROCK_10X1_1,SPR_BLOCK_ROCK_10X1_2,SPR_BLOCK_ROCK_10X1_3,SPR_BLOCK_ROCK_10X1_4}},
 {"StoneBlock11",{SPR_BLOCK_ROCK_TRIANGLE_L_1,SPR_BLOCK_ROCK_TRIANGLE_L_2,SPR_BLOCK_ROCK_TRIANGLE_L_3,SPR_BLOCK_ROCK_TRIANGLE_L_4}},
 {"StoneBlock12",{SPR_BLOCK_ROCK_TRIANGLE_M_1,SPR_BLOCK_ROCK_TRIANGLE_M_2,SPR_BLOCK_ROCK_TRIANGLE_M_3,SPR_BLOCK_ROCK_TRIANGLE_M_4}},
 {"StoneBlock1",{SPR_BLOCK_ROCK_1_1,SPR_BLOCK_ROCK_2_1,SPR_BLOCK_ROCK_3_1,SPR_BLOCK_ROCK_4_1}},
 {"StoneBlock2",{SPR_BLOCK_ROCK_1_2,SPR_BLOCK_ROCK_2_2,SPR_BLOCK_ROCK_3_2,SPR_BLOCK_ROCK_4_2}},
 {"LightBlock1",{SPR_BLOCK_LIGHT_1_1,SPR_BLOCK_LIGHT_2_1,SPR_BLOCK_LIGHT_3_1,SPR_BLOCK_LIGHT_4_1}},
 {"LightBlock2",{SPR_BLOCK_LIGHT_1_2,SPR_BLOCK_LIGHT_2_2,SPR_BLOCK_LIGHT_3_2,SPR_BLOCK_LIGHT_4_2}},
 {"LightBlock3",{SPR_BLOCK_LIGHT_1_3,SPR_BLOCK_LIGHT_2_3,SPR_BLOCK_LIGHT_3_3,SPR_BLOCK_LIGHT_4_3}},
 {"StoneBlock3",{SPR_BLOCK_ROCK_1_3,SPR_BLOCK_ROCK_2_3,SPR_BLOCK_ROCK_3_3,SPR_BLOCK_ROCK_4_3}},
 {"StoneBlock7",{SPR_BLOCK_ROCK_1_7,SPR_BLOCK_ROCK_2_7,SPR_BLOCK_ROCK_3_7,SPR_BLOCK_ROCK_4_7}},
 {"StoneBlock8",{SPR_BLOCK_ROCK_1_8,SPR_BLOCK_ROCK_2_8,SPR_BLOCK_ROCK_3_8,SPR_BLOCK_ROCK_4_8}},
 {"LightBlock4",{SPR_BLOCK_LIGHT_1_4,SPR_BLOCK_LIGHT_2_4,SPR_BLOCK_LIGHT_3_4,SPR_BLOCK_LIGHT_4_4}},
 {"LightBlock5",{SPR_BLOCK_LIGHT_1_5,SPR_BLOCK_LIGHT_2_5,SPR_BLOCK_LIGHT_3_5,SPR_BLOCK_LIGHT_4_5}},
 {"LightBlock7",{SPR_BLOCK_LIGHT_1_7,SPR_BLOCK_LIGHT_2_7,SPR_BLOCK_LIGHT_3_7,SPR_BLOCK_LIGHT_4_7}},
 {"LightBlock8",{SPR_BLOCK_LIGHT_1_8,SPR_BLOCK_LIGHT_2_8,SPR_BLOCK_LIGHT_3_8,SPR_BLOCK_LIGHT_4_8}},
 {"LightBlock6",{SPR_BLOCK_LIGHT_1_6,SPR_BLOCK_LIGHT_2_6,SPR_BLOCK_LIGHT_3_6,SPR_BLOCK_LIGHT_4_6}},
 {"StoneBlock4",{SPR_BLOCK_ROCK_1_4,SPR_BLOCK_ROCK_2_4,SPR_BLOCK_ROCK_3_4,SPR_BLOCK_ROCK_4_4}},
 {"StoneBlock5",{SPR_BLOCK_ROCK_1_5,SPR_BLOCK_ROCK_2_5,SPR_BLOCK_ROCK_3_5,SPR_BLOCK_ROCK_4_5}},
 {"StoneBlock6",{SPR_BLOCK_ROCK_1_6,SPR_BLOCK_ROCK_2_6,SPR_BLOCK_ROCK_3_6,SPR_BLOCK_ROCK_4_6}},
 {"ExtraStrongBall",{SPR_BLOCK_STEEL_BALL,SPR_BLOCK_STEEL_BALL,SPR_BLOCK_STEEL_BALL,SPR_BLOCK_STEEL_BALL}},
};
static void block_unflipped(const GameObject *o);
static void block(const GameObject *o)
{
    sprites_set_flip(o->mirror&OBJECT_MIRROR_X,o->mirror&OBJECT_MIRROR_Y);block_unflipped(o);sprites_set_flip(0,0);
}
static int terrain_baked;   /* the stage's fixed ground masks are painted into the background picture */
/* GROUND_BLOCK mask of a fixed (kind 3) terrain piece, -1 for every other piece. */
static int ground_mask(const GameObject *o)
{
    if(o->kind==OBJECT_KIND_FRAGILE_GROUND && !strcmp(o->definition,"StaticFragileBlock06"))return SPR_GROUND_BLOCK_06;   /* breakable terrain: textured too, and repainted when one breaks */
    if(o->kind!=3)return -1;
    for(const DefinitionSprite *d=definition_sprites;d->definition;d++)
        if(!strcmp(o->definition,d->definition) && d->sprite!=SPR_GROUND_BLOCK_05 && d->sprite!=SPR_GROUND_BLOCK_01 && d->sprite!=SPR_GROUND_BLOCK_02 && d->sprite!=SPR_GROUND_BLOCK_03 && d->sprite!=SPR_GROUND_BLOCK_04 && d->sprite!=SPR_GROUND_BLOCK_06)return -1;
    if(!strcmp(o->definition,"StaticBlock_06"))return SPR_GROUND_BLOCK_06;
    if(!strcmp(o->definition,"StaticBlock_01"))return SPR_GROUND_BLOCK_01;
    if(!strcmp(o->definition,"StaticBlock_02"))return SPR_GROUND_BLOCK_02;
    if(!strcmp(o->definition,"StaticBlock_03"))return SPR_GROUND_BLOCK_03;
    if(!strcmp(o->definition,"StaticBlock_04"))return SPR_GROUND_BLOCK_04;
    if(!strcmp(o->definition,"StaticBlock_05"))return SPR_GROUND_BLOCK_05;
    return -1;
}
static void block_unflipped_(const GameObject *o);
static void block_unflipped(const GameObject *o)
{
    if(o->grow>0 && !strncmp(o->definition,"BP_BUBBLE",9)){   /* growing at the muzzle: frames 1-5, then the whole bubble */
        int f=(int)(o->grow*5);if(f>4)f=4;
        ui_draw_rotated(gs,UI_BUBBLE+f,o->x,o->y,render_scale/render_pixels/0.75f,o->angle,0x80808080);return;}
    block_unflipped_(o);
    if(!strcmp(o->definition,"BUNSEN_BURNER")){float fy=0.8f*render_scale,sn=sinf(o->angle),cs=cosf(o->angle);   /* blocks.lua flame: 6 BLACK_FLAME_TOP frames 1.6 m above */
        ui_draw(gs,UI_FLAME+(int)((visual_frame/5+(unsigned)(o->x*0.1f))%6),o->x+sn*fy,o->y-cs*fy,2.2f*render_scale/render_pixels,0x80808080);}
}
static void block_unflipped_(const GameObject *o)
{
    if(terrain_baked && ground_mask(o)>=0)return;
    if(o->kind==3 || o->kind==OBJECT_KIND_FRAGILE_GROUND){
        /* Fixed pieces added from blocks.lua with their own colour sprite (rulers, pencils...). */
        for(const DefinitionSprite *d=definition_sprites;d->definition;d++)
            if(!strcmp(o->definition,d->definition) && d->sprite!=SPR_GROUND_BLOCK_05 && d->sprite!=SPR_GROUND_BLOCK_01 && d->sprite!=SPR_GROUND_BLOCK_02 && d->sprite!=SPR_GROUND_BLOCK_03 && d->sprite!=SPR_GROUND_BLOCK_04 && d->sprite!=SPR_GROUND_BLOCK_06){
                sprite_draw(gs,d->sprite,o->x,o->y,(render_scale/render_pixels)*d->scale,o->angle);return;}
        int id=(!strcmp(o->definition,"StaticBlock_06")||!strcmp(o->definition,"StaticFragileBlock06"))?SPR_GROUND_BLOCK_06:!strcmp(o->definition,"StaticBlock_01")?SPR_GROUND_BLOCK_01:!strcmp(o->definition,"StaticBlock_02")?SPR_GROUND_BLOCK_02:!strcmp(o->definition,"StaticBlock_03")?SPR_GROUND_BLOCK_03:!strcmp(o->definition,"StaticBlock_04")?SPR_GROUND_BLOCK_04:!strcmp(o->definition,"StaticBlock_05")?SPR_GROUND_BLOCK_05:!strcmp(o->definition,"Estrade01")?SPR_ESTRADE_01:!strcmp(o->definition,"Estrade03")?SPR_ESTRADE_03:!strcmp(o->definition,"ExtraTrampoline2")?SPR_BLOCK_TRAMPOLINE_01:!strcmp(o->definition,"ExtraSuperBowl")?SPR_B_EGG_SUPER_BOWL:SPR_ESTRADE_02;
        int estrade=id==SPR_ESTRADE_01 || id==SPR_ESTRADE_02 || id==SPR_ESTRADE_03 || id==SPR_BLOCK_TRAMPOLINE_01 || id==SPR_B_EGG_SUPER_BOWL;
        unsigned int tint=estrade?0x80808080:0x80284466;
        /* Ground masks are stored at 1/SPRITE_MASK_SCALE resolution. */
        sprite_draw_tint(gs,id,o->x,o->y,(render_scale/render_pixels)*(estrade?1:SPRITE_MASK_SCALE),o->angle,tint);return;
    }
    if(o->kind==OBJECT_KIND_FRAGILE){
        int id=!strcmp(o->definition,"StaticBalloon01")?SPR_BLOCK_PIG_BALLOON_1:!strcmp(o->definition,"StaticBalloon02")?SPR_BLOCK_PIG_BALLOON_2:!strcmp(o->definition,"StaticBalloon04")?SPR_BLOCK_BALLOON_2:!strcmp(o->definition,"StaticBalloon05")?SPR_BLOCK_BALLOON_3:SPR_BLOCK_BALLOON_1;
        sprite_draw(gs,id,o->x,o->y,render_scale/render_pixels,o->angle);return;
    }
    if(o->kind==OBJECT_KIND_TNT){sprite_draw(gs,SPR_BLOCK_EXTRA_TNT,o->x,o->y,render_scale/render_pixels,o->angle);return;}
    if(o->kind==6){
        for(const DefinitionSprite *d=definition_sprites;d->definition;d++)if(!strcmp(o->definition,d->definition)){sprite_draw(gs,d->sprite,o->x,o->y,(render_scale/render_pixels)*d->scale,o->angle);return;}
        int id=!strcmp(o->definition,"ExtraHam")?SPR_BLOCK_HAM:!strcmp(o->definition,"ExtraGoldenEgg")?SPR_BLOCK_GOLDEN_EGG:!strcmp(o->definition,"ExtraBlockFlag02")?SPR_BLOCK_EXTRA_FLAG_02:!strcmp(o->definition,"ExtraBlockFlag01")?SPR_BLOCK_EXTRA_FLAG_01:!strcmp(o->definition,"ExtraBlockStairs")?SPR_ESTRADE_STAIRS:!strcmp(o->definition,"ExtraTire02")?SPR_BLOCK_TIRE_02:!strcmp(o->definition,"ExtraBlockDice")?SPR_BLOCK_EXTRA_DICE_6:!strcmp(o->definition,"ExtraStolenEgg")?SPR_BLOCK_STOLEN_EGG:!strcmp(o->definition,"ExtraDonut01")?SPR_BLOCK_DONUT:!strcmp(o->definition,"ExtraDiamond")?SPR_BLOCK_DIAMOND:!strcmp(o->definition,"ExtraHolyGrail")?SPR_BLOCK_HOLYGRAIL:!strcmp(o->definition,"ExtraPillar")?SPR_BLOCK_PILLAR:!strcmp(o->definition,"ExtraBanana")?SPR_BLOCK_BANANA:!strcmp(o->definition,"ExtraMelon")?SPR_BLOCK_WATERMELON:!strcmp(o->definition,"ExtraTire01")?SPR_BLOCK_TIRE_01:!strcmp(o->definition,"ExtraTire03")?SPR_BLOCK_TIRE_03:!strcmp(o->definition,"ExtraStrawberry")?SPR_BLOCK_STRAWBERRY:!strcmp(o->definition,"ExtraApple")?SPR_BLOCK_APPLE:!strcmp(o->definition,"ExtraRopeThick01")?SPR_BLOCK_ROPE_THICK_1:!strcmp(o->definition,"ExtraCowboyHelmetSmall_1")?SPR_COWBOY_HAT_SMALL_1:!strcmp(o->definition,"ExtraCowboyHelmet_1")?SPR_COWBOY_HAT_BIG_1:!strcmp(o->definition,"ExtraSheriffHat_1")?SPR_SHERIFF_HAT_1:!strcmp(o->definition,"ExtraSheriffHat_2")?SPR_SHERIFF_HAT_2:!strcmp(o->definition,"ExtraBanditoHat_1")?SPR_BANDITO_HAT_1:!strcmp(o->definition,"BP_ROPE_THICK")?SPR_SHORT_THICK_ROPE:!strcmp(o->definition,"ExtraHelmetSmall")?SPR_HELMET_SMALL:!strcmp(o->definition,"ExtraHelmetBig")?SPR_HELMET_BIG:!strcmp(o->definition,"ExtraHelmetBoss")?SPR_HELMET_BOSS:!strcmp(o->definition,"ExtraTrampoline")?SPR_BLOCK_SUPER_BALL:!strcmp(o->definition,"BlockCarpet")?SPR_BLOCK_CARPET:!strcmp(o->definition,"ExtraBoomerangBird")?SPR_BIRD_BOOMERANG:!strcmp(o->definition,"ExtraBeachBall")?SPR_BLOCK_BEACHBALL:!strcmp(o->definition,"ExtraRubberDuck")?SPR_BLOCK_RUBBERDUCK:!strcmp(o->definition,"ExtraBlockSmiley")?(o->health<0.5f?SPR_BLOCK_SMILEY_3:SPR_BLOCK_SMILEY_1):SPR_BLOCK_TREASURE_CHEST;
        sprite_draw(gs,id,o->x,o->y,render_scale/render_pixels,o->angle);return;
    }
    /* Themed blocks added from blocks.lua (e.g. the Birdday 7 wood set) use their own sprite. */
    for(const DefinitionSprite *d=definition_sprites;d->definition;d++)if(!strcmp(o->definition,d->definition)){sprite_draw(gs,d->sprite,o->x,o->y,(render_scale/render_pixels)*d->scale,o->angle);
        return;}
    int stage=o->health>0.75f?0:o->health>0.5f?1:o->health>0.25f?2:3;
    for(unsigned int i=0;i<sizeof(block_sprites)/sizeof(block_sprites[0]);i++)
        if(!strcmp(o->definition,block_sprites[i].name)){
            sprite_draw(gs,block_sprites[i].frames[stage],o->x,o->y,render_scale/render_pixels,o->angle);return;
        }
}

static Menu menu_state;
static int menu_yell_request;
/* cutscenes.lua pack1_intro: plays before Poached Eggs 1-1 until that stage has a score; X/Start skips. */
static int boot_splash;   /* 0 not started, 1 Rovio logo, 2 loading splash, 3 done */
static float cutscene_time=-1;static int cutscene_music_pending;   /* start the music after the first frame is up: reading the track stalls the game for seconds */
static int world_pending;   /* stage index + 1 whose first win may complete a world */
/* Shop power-ups: the selection screen before a stage (menu "PLAY"). shop_open: stage index + 1 while it is shown. */
static int shop_open,shop_row;
static const int shop_bird_types[3]={BIRD_RED_TYPE,BIRD_YELLOW_TYPE,BIRD_BLUE_TYPE};
static const char *const shop_bird_names[3]={"VERMELHO","AMARELO","AZUL"};
static int shop_bird_index(int type){for(int i=0;i<3;i++)if(shop_bird_types[i]==type)return i;return 0;}
static int intro_pending;   /* stage index + 1 just reached with "next": its opening (episode or world) plays once no scene is running */
/* cutscenes.lua scenes, tied to the port's stages (episodes.lua lists each scene next to the levels it follows).
   Entering the first stage of an episode with no score yet plays its opening; entering the first stage of a world
   with no score in it plays that world's opening; the first score that completes a world (every stage with the same
   title prefix "<EPISODE> N-") plays that world's scene after the win screen. Titles carry the world number.
   Mighty Feathers and Egg Defender have an episode opening and an episode ending (panels, still).
   A scene that is not in CUTSCENE.BIN is skipped. */
static int play_scene(const char *name){
    if(!cutscene_start(name))return 0;
    cutscene_time=0;cutscene_music_pending=1;return 1;
}
static int episode_intro(int level,const int *highscores){return scenes_episode_intro(level,highscores,play_scene);}
static void world_complete(int level,const int *highscores){scenes_world_complete(level,highscores,play_scene);}   /* main menu: Triangle stands for the touch that makes a bird yell */
static LevelEnd level_end;
/* gamelogic.lua: each bird left gives 10000 shown over it, 0.5 s apart (birdBuffTimer), then
   the level-complete screen opens; won_wait counts down that pause. */
static float won_wait;
/* Pause panel cursor: 0 resume, 1 restart, 2 menu, 3 sound. */
static int pause_choice;
/* Win/lose pop-up cursor, like the menus: the d-pad chooses, X confirms. 0 menu, 1 restart, 2 next (win only). */
static int end_choice;
__attribute__((noinline)) static void end_buttons(const int *id,const char *const *label,int n,const float *x,float y){
    /* The chosen button is a little bigger, with a slim light ring, and its name under it. */
    for(int b=0;b<n;b++){
        int sel=b==end_choice;float k=sel?1.12f:1.0f;
        if(sel)disk(x[b],y,ui_width(id[b])*k*0.37f+3,color(255,236,150));   /* the button art has a transparent margin: ring just wider than the visible circle */
        ui_draw(gs,id[b],x[b],y,k,sel?0x80909090:0x80606060);
    }
    text(x[end_choice]-text_px(1,label[end_choice])/2,y+30,1,color(246,191,65),label[end_choice]);
}
/* main_menu.lua: 0 PLAY, 1 the options gear; with the gear open also 2 sound and 3 about. */
static int main_choice,options_open;
/* RovioNewsFeedPopup.lua: the Rovio news popup of the BUTTON_ROVIONEWS button (main_choice 4). */
static int news_open,news_tab;static float news_t;
static void news_draw(void){
    /* layout(): box 0.85 x 0.65 of the screen, centred at 0.55 H, slides in from 2 H in 0.33 s while the shade (0.75) fades in. */
    const float W=640,H=448;
    if(news_t<0.33f)news_t+=1.0f/60;
    float p=news_t/0.33f;if(p>1)p=1;p=1-(1-p)*(1-p);
    gsKit_prim_sprite(gs,0,0,W,H,2,GS_SETREG_RGBAQ(0,0,0,(int)(0x60*p),0));
    float bw=0.85f*W,bh=0.65f*H,cy=2*H+(0.55f*H-2*H)*p,x0=W/2-bw/2,y0=cy-bh/2;
    if(news_tab==0)menu_gfx_draw_rect(gs,NG_BOOK,x0,y0,x0+bw,y0+bh,0x80808080);   /* STICKER_BOOK, the page-1 backgroundSprite */
    else{
        /* The initial NewBGBox: ME_POPUP_001..009, nine slices. */
        float cw=menu_gfx_width(NG_BOX),ch=menu_gfx_height(NG_BOX),rw=menu_gfx_width(NG_BOX+2),bh2=menu_gfx_height(NG_BOX+6);
        float xs[4]={x0,x0+cw,x0+bw-rw,x0+bw},ys[4]={y0,y0+ch,y0+bh-bh2,y0+bh};
        for(int r=0;r<3;r++)for(int c=0;c<3;c++)menu_gfx_draw_rect(gs,NG_BOX+r*3+c,xs[c],ys[r],xs[c+1],ys[r+1],0x80808080);
    }
    static const char *const label[2]={"Games","Fan Shop"};
    float tw=menu_gfx_width(NG_TAB_ON),th=menu_gfx_height(NG_TAB_ON);
    for(int i=0;i<2;i++){
        float left=x0+0.01f*bw+i*0.99f*tw,ty=y0+0.005f*bh-th/2,tc=left+tw/2;
        menu_gfx_draw(gs,i==news_tab?NG_TAB_ON:NG_TAB_OFF,tc,ty,1.0f,0x80808080);
        menu_gfx_draw(gs,NG_ICON_1+i,left+tw*0.27f,ty,1.0f,0x80808080);
        font_draw(gs,FONT_BASIC,left+tw*0.64f,ty-9,0.8f,FONT_CENTER,0x80808080,label[i]);
    }
    disk(x0+bw,y0,19,color(255,236,150));
    menu_gfx_draw(gs,NG_CLOSE,x0+bw,y0,0.65f,0x80909090);
    hint(320,432,1,1,color(255,255,255),"{PADLR} ABA   {X}/{O} FECHAR");
}

/* Level button of each episode's first page (episodes.lua level_button, translated by hand). */
static const unsigned char episode_button[]={1,4,6,1,1,1,6,5,6,6,7,1,1,1,1,1,1,1,1};
static void sunburst(u64 a,u64 b,float cx,float cy)
{
    /* level_selection.lua / episode_selection.lua backdrop: rays from the sun at the bottom. */
    gsKit_clear(gs,a);
    /* Drawn as 2-pixel scanline spans (like disk()): ray i covers angles [a0,a1) above the sun. */
    for(int y=0;y<(int)cy && y<448;y+=2){
        float h=cy-y;
        for(int i=0;i<18;i+=2){
            float a0=3.14159f-(i+1)*3.14159f/18,a1=3.14159f-i*3.14159f/18;   /* angle from +x, upward */
            float x0=cx+h*cosf(a1)/sinf(a1),x1=cx+h*cosf(a0)/sinf(a0);
            if(x0>x1){float t=x0;x0=x1;x1=t;}
            if(x1<0||x0>640)continue;
            if(x0<0)x0=0;
            if(x1>640)x1=640;
            rect(x0,y,x1-x0,2,b);
        }
    }
    disk(cx,cy,70,color(255,236,120));disk(cx,cy,56,color(255,250,190));
}
/* The power-up selection screen shown over the stage grid ("PLAY" on a stage): see game.h SHOP_*. */
static void shop_panel(const Game *g)
{
    static const char *const bird_names[3]={"Vermelho","Amarelo","Azul"};
    const u64 edge=color(246,191,65),back=color(18,44,40),row_on=color(70,120,96),on_mark=color(120,220,140);
    rect(96,96,448,276,edge);rect(100,100,440,268,back);
    font_draw(gs,FONT_BASIC,320,112,1.0f,FONT_CENTER,0x80808080,"Power-ups");
    char line[96];
    for(int r=0;r<5;r++){
        float y=156+r*44;
        if(r==shop_row)rect(112,y-6,416,38,row_on);
        if(r<4 && (g->shop_mask&(r==0?SHOP_DOUBLE:r==1?SHOP_EXTRA_BIRD:r==2?SHOP_HOMING:SHOP_SCOPE)))rect(118,y+4,10,18,on_mark);
        if(r==0)snprintf(line,sizeof(line),"Dobro de pontos: %s",g->shop_mask&SHOP_DOUBLE?"ligado":"desligado");
        else if(r==1)snprintf(line,sizeof(line),"Pássaro extra (%s): %s",bird_names[shop_bird_index(g->shop_bird)],g->shop_mask&SHOP_EXTRA_BIRD?"ligado":"desligado");
        else if(r==2)snprintf(line,sizeof(line),"Chapéu teleguiado (R2): %s",g->shop_mask&SHOP_HOMING?"ligado":"desligado");
        else if(r==3)snprintf(line,sizeof(line),"Mira telescópica: %s",g->shop_mask&SHOP_SCOPE?"ligado":"desligado");
        else snprintf(line,sizeof(line),"Jogar");
        font_draw(gs,FONT_BASIC,r==4?320:140,y,0.8f,r==4?FONT_CENTER:FONT_LEFT,0x80808080,line);
    }
    hint(320,346,1,1,color(255,255,255),"{PADUD} ESCOLHER   {PADLR}/{X} MUDAR   {O} VOLTAR");
}
static void menu_screens(const Game *g)
{
    const Menu *m=&menu_state;char line[64];
    if(m->screen==MENU_MAIN){
        /* main_menu.lua: sky, clouds, ground, MENU_LOGO and the PLAY button. */
        /* The main menu stands on the first theme's picture, as in the original. */
        if(background_prepare(0,388,-1,0,0))background_draw(gs);
        else{
        for(int y=0;y<400;y+=8){float t=y/400.0f;rect(0,y,640,8,color((int)(122+110*t),(int)(196+44*t),(int)(222+26*t)));}
        for(int i=0;i<8;i++){disk(40+i*85,250+(i%2)*10,42,color(236,244,250));}
        rect(0,262,640,140,color(236,244,250));
        for(int i=0;i<6;i++){float x=60+i*110;rect(x,300-(i%3)*18,26,100,color(196,212,236));disk(x+13,292-(i%3)*18,30,color(196,212,236));}
        rect(0,394,640,54,color(32,44,96));rect(0,388,640,8,color(105,190,40));
        }
        if(news_open){news_draw();return;}   /* NEWS.BIN occupies the menu slots: no menu sprite behind the shade */
        /* main_menu.lua animateBirds: while fewer than 0.75 x the bird list fly, a 1-in-5 chance
           per frame throws one from below the screen (layer 3..5, scale 0.2 x layer, speed
           100..350 sideways and 150..400 up scaled by the layer), pulled down at 150 px/s^2. */
        {
            enum {FLY_MAX=12,BIRD_KINDS=7};
            static struct {float x,y,vx,vy,scale,yell;int kind,layer,alive;} fly[FLY_MAX];
            const float W=640,H=448,dt=1.0f/60;int n=0;
            /* buildBirdList: the birds, plus each episode's reward_completion sprite once every
               stage has a score, or its reward_three_stars sprite once every stage has 3 stars. */
            static const char *reward_episode[MG_REWARD_COUNT]={"POACHED EGGS","MIGHTY HOAX","DANGER ABOVE","BIG SETUP",
                "HAM EM HIGH","MINE AND DINE","BIRDDAY","BAD PIGGIES","SHORT FUSE","SURF AND TURF","PIGGY FARM","DINO"};
            int kinds[BIRD_KINDS+MG_REWARD_COUNT],nk=0;
            for(int k=0;k<BIRD_KINDS;k++)kinds[nk++]=MG_FLY_BIRD+k;
            for(int e=0;e<menu_episode_count();e++){
                const char *name=menu_episode_name(e);int r=-1;
                for(int k=0;k<MG_REWARD_COUNT;k++)if(!strcmp(name,reward_episode[k]))r=k;
                if(r<0)continue;
                int f=menu_episode_first(e),size=menu_episode_size(e),done=size>0,three=size>0;
                for(int l=f;l<f+size;l++){int hs=g->highscores[l];if(hs<=0)done=0;if(game_level_stars(l,hs)<3)three=0;}
                if(three)kinds[nk++]=MG_REWARD_STAR(r);else if(done)kinds[nk++]=MG_REWARD(r);
            }
            for(int i=0;i<FLY_MAX;i++)n+=fly[i].alive;
            if(n<0.75f*nk && rand()%5==0)for(int i=0;i<FLY_MAX;i++)if(!fly[i].alive){
                int layer=3+rand()%3;float sc=layer*0.2f;
                fly[i].alive=1;fly[i].yell=0;fly[i].layer=layer;fly[i].kind=kinds[rand()%nk];fly[i].scale=sc;
                fly[i].x=-0.75f*W+(rand()%1000)/1000.0f*1.5f*W;
                fly[i].y=H+30*H/320+(H/320*20)*(5-layer);
                fly[i].vx=(100+rand()%251)*sc*(W/480+1)/2;
                fly[i].vy=-(150+rand()%251)*sc*(H/320+1)/2;
                break;
            }
            /* Touching a flying bird in the original swaps it to its <bird>_YELL sprite with its cry;
               here Triangle picks the nearest bird to the screen centre that is on screen. */
            if(menu_yell_request){
                menu_yell_request=0;int best=-1;float bd=1e9f;
                for(int i=0;i<FLY_MAX;i++){
                    if(!fly[i].alive || fly[i].kind<MG_FLY_BIRD || fly[i].kind>=MG_FLY_BIRD+BIRD_KINDS || fly[i].y<0 || fly[i].y>H)continue;
                    float d=(fly[i].x-W/2)*(fly[i].x-W/2)+(fly[i].y-H/2)*(fly[i].y-H/2);if(d<bd){bd=d;best=i;}
                }
                if(best>=0){
                    static const int cry[BIRD_KINDS]={SFX_LAUNCH_RED,SFX_LAUNCH_BLUE,SFX_LAUNCH_YELLOW,SFX_LAUNCH_BLACK,SFX_LAUNCH_RED,SFX_LAUNCH_RED,SFX_LAUNCH_RED};
                    fly[best].yell=0.7f;audio_play(cry[fly[best].kind-MG_FLY_BIRD]);
                }
            }
            for(int layer=3;layer<=5;layer++)for(int i=0;i<FLY_MAX;i++){
                if(!fly[i].alive || fly[i].layer!=layer)continue;
                fly[i].vy+=150*dt;fly[i].x+=fly[i].vx*dt;fly[i].y+=fly[i].vy*dt;
                if(fly[i].y>H+80*H/320){fly[i].alive=0;continue;}
                if(fly[i].yell>0)fly[i].yell-=dt;
                menu_gfx_draw(gs,fly[i].yell>0?fly[i].kind+(MG_YELL_BIRD-MG_FLY_BIRD):fly[i].kind,fly[i].x,fly[i].y,fly[i].scale*(fly[i].kind>=MG_FLY_BIRD+BIRD_KINDS?1.6f:fly[i].yell>0?1.0f:0.8f),0x80808080);
            }
        }
        menu_gfx_draw(gs,MG_LOGO,320,96,1.0f,0x80808080);
        font_draw(gs,FONT_BASIC,320,150,1.25f,FONT_CENTER,0x60707880,"CLASSIC");
        float k=main_choice==0?1.1f:1.0f,half=74*k,cy=262;int lw=menu_gfx_width(MG_PLAY_LEFT);
        unsigned play_tint=main_choice==0?0x80909090:0x80707070;
        menu_gfx_draw(gs,MG_PLAY_LEFT,320-half,cy,k,play_tint);
        menu_gfx_draw_span(gs,MG_PLAY_MIDDLE,320-half+lw*k/2.0f,320+half-lw*k/2.0f,cy,k);
        menu_gfx_draw(gs,MG_PLAY_RIGHT,320+half,cy,k,play_tint);
        font_draw(gs,FONT_BASIC,320,cy-24*k,1.9f*k,FONT_CENTER,0x80808080,"JOGAR");
        /* The options gear at the bottom left opens sound and about above it (TOGGLE_OPTIONS). */
        static const int ids[4]={0,MG_OPTIONS,MG_SOUNDS,MG_ABOUT};static const float ys[4]={0,404,330,256};
        for(int b=1;b<4;b++){
            if(b>1 && !options_open)continue;
            int sel=b==main_choice;float kk=sel?1.15f:1.0f;
            if(sel)disk(46,ys[b],32*kk,color(255,236,150));
            menu_gfx_draw(gs,ids[b],46,ys[b],kk,sel?0x80909090:0x80707070);
            if(b==2 && strcmp(audio_status(),"SOM LIGADO"))menu_gfx_draw(gs,MG_OFF,46,ys[b],kk,0x80808080);
        }
        {   /* main_menu.lua layout: rovioNewsFeedButton beside the gear, x + w * 1.1 (BUTTON_ROVIONEWS drawn 0.5 in MENU.BIN, shown 1.24 x to the gear's size) */
            int sel=main_choice==4;float kk=(sel?1.15f:1.0f)*1.24f,nx=46+menu_gfx_width(MG_OPTIONS)*1.1f;
            if(sel)disk(nx,404,32*(kk/1.24f),color(255,236,150));
            menu_gfx_draw(gs,MG_NEWS_BUTTON,nx,404,kk,sel?0x80909090:0x80707070);
        }
        hint(360,416,1,1,color(255,255,255),"{PADUD} ESCOLHER   {X} CONFIRMAR   {T} GRITO");
        return;
    }
    if(m->screen==MENU_CREDITS){
        /* credits.lua: ABOUT_BIRDS_3, the TEXT_ABOUT of the APK and the back arrow. */
        if(background_prepare(0,388,-1,0,0))background_draw(gs);else gsKit_clear(gs,color(120,194,205));
        gsKit_prim_sprite(gs,40,40,600,380,1,GS_SETREG_RGBAQ(10,24,30,0x60,0));
        menu_gfx_draw(gs,MG_ABOUT_BIRDS,130,200,1.0f,0x80808080);
        float y=70;const char *t=menu_gfx_about();char row[96];
        while(*t && y<340){
            /* One line per text line, wrapped near 34 characters, the version filled in. */
            int n=0;while(t[n] && t[n]!='\n')n++;
            char src[300];int m2=n<299?n:299;memcpy(src,t,m2);src[m2]=0;
            char out[320];const char *v=strstr(src,"$GAME_VERSION");
            if(v){snprintf(out,sizeof(out),"%.*s%s%s",(int)(v-src),src,GAME_VERSION " (" GAME_NAME ")",v+13);}else snprintf(out,sizeof(out),"%s",src);
            const char *o=out;
            if(!*o)y+=12;
            while(*o){
                int len=(int)strlen(o),cut=len;
                if(len>34){cut=34;while(cut>0 && o[cut]!=' ')cut--;if(cut==0)cut=34;}
                snprintf(row,sizeof(row),"%.*s",cut,o);
                font_draw(gs,FONT_BASIC,240,y,0.75f,FONT_LEFT,0x80808080,row);y+=20;
                o+=cut;while(*o==' ')o++;
            }
            t+=n;if(*t=='\n')t++;
        }
        font_draw(gs,FONT_BASIC,240,y+10,0.7f,FONT_LEFT,0x80c0d0b0,"Port não oficial para PlayStation 2:");
        font_draw(gs,FONT_BASIC,240,y+30,0.7f,FONT_LEFT,0x80c0d0b0,GAME_NAME " (usa o APK do jogador).");
        menu_gfx_draw(gs,MG_BACK,44,404,1.0f,0x80808080);
        hint(360,416,1,1,color(255,255,255),"{O} VOLTAR");
        return;
    }
    sunburst(color(70,150,40),color(96,176,52),320,470);
    menu_gfx_draw(gs,MG_BACK,44,404,1.0f,0x80808080);
    if(m->screen==MENU_EPISODES){
        /* episode_selection.lua: one card per episode (EPx background + title), score and stars. */
        int n=menu_episode_count();
        for(int d=-3;d<=3;d++){
            int e=m->episode+d;if(e<0||e>=n)continue;
            int f=menu_episode_first(e),size=menu_episode_size(e),score=0,stars=0,open=f<g->unlocked;
            for(int i=f;i<f+size;i++){score+=g->highscores[i];stars+=game_level_stars(i,g->highscores[i]);}
            float x=320+d*124,y=202,k=d==0?1.08f:0.94f;unsigned tint=open?0x80808080:0x80404040;
            menu_gfx_draw(gs,MG_CARD(e),x,y,k,tint);
            if(menu_gfx_width(MG_TITLE(e)))menu_gfx_draw(gs,MG_TITLE(e),x,y,k,tint);
            else font_draw(gs,FONT_BASIC,x,y-112*k,0.95f*k,FONT_CENTER,tint,menu_episode_name(e));
            snprintf(line,sizeof(line),"%d.",e+1);font_draw(gs,FONT_BASIC,x-38*k,y-128*k,0.8f*k,FONT_LEFT,0x80808080,line);
            if(!open){menu_gfx_draw(gs,MG_LEVEL_LOCK,x,y+20,k,0x80808080);continue;}
            menu_gfx_draw(gs,MG_SCOREBOX,x,y+44*k,k,0x80808080);
            menu_gfx_draw(gs,MG_SCOREBOX_TEXT,x,y+38*k,k*0.8f,0x80808080);
            snprintf(line,sizeof(line),"%d",score);font_draw(gs,FONT_BASIC,x,y+44*k,0.75f*k,FONT_CENTER,0x80808080,line);
            menu_gfx_draw(gs,MG_STARBOX,x,y+78*k,k,0x80808080);
            snprintf(line,sizeof(line),"%d/%d",stars,size*3);font_draw(gs,FONT_BASIC,x,y+80*k,0.75f*k,FONT_CENTER,0x80808080,line);
        }
        {   /* EpisodeButtonUGC.lua: the Birdday gift-wrapped card bursts into paper and ribbon pieces (giftBoxUnwrapBuff) the first time it is reached */
            static struct {float x,y,vx,vy,a,s,life,sc;int id;} gp[40];static int gp_done;
            const char *t=menu_episode_name(m->episode);
            if(!gp_done && ui_ready() && !strcmp(t,"BIRDDAY") && menu_episode_first(m->episode)<g->unlocked){
                gp_done=1;for(int i=0;i<40;i++){float an=(rand()%628)/100.0f,v=90+rand()%160;gp[i].x=320;gp[i].y=202;gp[i].vx=cosf(an)*v;gp[i].vy=sinf(an)*v-60;gp[i].a=an;gp[i].s=(rand()%100-50)/10.0f;gp[i].life=1.4f+(rand()%60)/100.0f;gp[i].sc=0.19f*(0.7f+(rand()%70)/100.0f);gp[i].id=UI_PAPER+rand()%17;}ui_fx_select(UI_FX_GIFT);
            }
            {int any=0;for(int i=0;i<40;i++)if(gp[i].life>0)any=1;static int was;if(was && !any)ui_fx_select(UI_FX_NONE);was=any;}
            for(int i=0;i<40;i++){if(gp[i].life<=0)continue;gp[i].life-=1.0f/60;gp[i].vy+=200.0f/60;gp[i].x+=gp[i].vx/60;gp[i].y+=gp[i].vy/60;gp[i].a+=gp[i].s/60;
                unsigned al=(unsigned)(0x80*(gp[i].life<0.4f?gp[i].life/0.4f:1));ui_draw_rotated(gs,gp[i].id,gp[i].x,gp[i].y,gp[i].sc,gp[i].a,0x00808080u|(al<<24));}
        }
        if(m->episode>0)menu_gfx_draw(gs,MG_ARROW_LEFT,30,202,1.0f,0x80808080);
        if(m->episode<n-1)menu_gfx_draw(gs,MG_ARROW_RIGHT,610,202,1.0f,0x80808080);
        hint(380,412,1,1,color(255,255,255),"{PADLR} EPISÓDIO   {X} ABRIR   {O} VOLTAR");
        return;
    }
    /* level_selection.lua: 5 x 3 buttons (the episode's LS_LEVEL_BG_NORMAL_OPEN_n), number,
       LS_STARS_n, closed button with a lock, page dots. */
    int f=menu_episode_first(m->episode),size=menu_episode_size(m->episode);
    int page=m->level/MENU_PER_PAGE,pages=(size+MENU_PER_PAGE-1)/MENU_PER_PAGE;
    int button=MG_LEVEL_OPEN_1+(m->episode<(int)sizeof(episode_button)?episode_button[m->episode]:1)-1;
    font_draw(gs,FONT_BASIC,320,14,1.1f,FONT_CENTER,0x80808080,menu_episode_name(m->episode));
    for(int c=0;c<MENU_PER_PAGE;c++){
        int l=page*MENU_PER_PAGE+c;if(l>=size)break;
        int i=f+l,open=i<g->unlocked,sel=l==m->level;
        float x=140+(c%MENU_COLUMNS)*90,y=110+(c/MENU_COLUMNS)*98,k=sel?1.14f:1.0f;
        if(open){
            menu_gfx_draw(gs,button,x,y,k,sel?0x80909090:0x80808080);
            font_draw(gs,FONT_BASIC,x,y-26*k,1.35f*k,FONT_CENTER,0x80808080,menu_level_label(i));
            int st=game_level_stars(i,g->highscores[i]);
            if(st)menu_gfx_draw(gs,MG_STARS_1+st-1,x,y+28*k,k,0x80808080);
        }else{
            menu_gfx_draw(gs,MG_LEVEL_CLOSED,x,y,k,sel?0x80909090:0x80808080);
            menu_gfx_draw(gs,MG_LEVEL_LOCK,x,y,k*0.75f,0x80808080);
        }
    }
    for(int d=0;d<pages && d<24;d++)menu_gfx_draw(gs,d==page?MG_DOT_WHITE:MG_DOT_BLACK,320-(pages-1)*8+d*16,382,1.0f,0x80808080);
    int i=f+m->level;
    if(i<g->unlocked)snprintf(line,sizeof(line),"%s   Recorde: %d",game_level_title(i),g->highscores[i]);
    else snprintf(line,sizeof(line),"%s   (bloqueada)",game_level_title(i));
    font_draw(gs,FONT_BASIC,320,346,0.8f,FONT_CENTER,0x80808080,line);
    hint(380,412,1,1,color(255,255,255),"{PAD} FASE   {L2}{R2} PÁGINA   {X} JOGAR   {O} VOLTAR");
    if(shop_open)shop_panel(g);
}

/* Hidden golden egg of Poached Eggs 1-8 (level_scripts.lua, Level5): the original reveals it with a double tap on the
   ExtraTreasureChest (or the keys O-P-E-N) and shows the GOLDEN_EGG reward popup. Here Triangle opens the chest and the egg is saved. */
static float egg_popup;                       /* seconds left of the "golden egg found" banner */
/* The other hidden eggs (level_scripts.lua: onRemoveBlock -> goldenEggAchieved): destroying the marked piece of the stage gives the egg. */
static const struct {const char *script,*definition;} egg_hidden[]={
    {"Level34","ExtraBeachBall"},{"LevelP2_64","ExtraGoldenEgg"},{"LevelP2_67","ExtraGoldenEgg"},{"LevelP3_220","StaticBalloon03"},{"LevelP3_313","ExtraGoldenEgg"},
    {"LevelP4_440","ExtraGoldenEgg"},{"LevelP4_444","ExtraRubberDuck"},{"LevelP4_478","ExtraGoldenEgg"},{"LevelP5_357","ExtraHolyGrail"},{"LevelP5_650","ExtraGoldenEgg"},
    {"LevelP5_354","ExtraSuperBowl"},{"LevelP5_364","ExtraGoldenEgg"},{"Level695","ExtraGoldenEgg"},{"Level697","ExtraGoldenEgg"},{"LevelP6_7","ExtraTreasureChest"},
    {"LevelH564","ExtraGoldenEgg"},{"Level974","ExtraGoldenEgg"}};
static int egg_hidden_seen_level=-1,egg_hidden_seen;   /* the marked piece was seen standing in this stage */
/* 1 when the marked piece of this stage has just been destroyed. */
static int egg_hidden_check(const Game *g){
    const char *script=game_level_script(g->level),*def=0;
    if(!script)return 0;
    for(unsigned i=0;i<sizeof(egg_hidden)/sizeof(egg_hidden[0]);i++)if(!strcmp(egg_hidden[i].script,script)){def=egg_hidden[i].definition;break;}
    if(!def){egg_hidden_seen_level=-1;return 0;}
    if(egg_hidden_seen_level!=g->level){egg_hidden_seen_level=g->level;egg_hidden_seen=0;}
    GameObject o;for(int i=0;i<game_object_count(g);i++)if(game_get_object(g,i,&o) && o.definition && !strcmp(o.definition,def)){
        if(o.alive){egg_hidden_seen=1;return 0;}
        return egg_hidden_seen;}
    return 0;
}
static int egg_chest_level(const Game *g){return !strcmp(game_level_title(g->level),"POACHED EGGS 1-8");}
static int egg_chest_present(const Game *g){GameObject o;for(int i=0;i<game_object_count(g);i++)if(game_get_object(g,i,&o) && o.alive && o.definition && !strcmp(o.definition,"ExtraTreasureChest"))return 1;return 0;}
static void egg_overlay(const Game *g){
    if(egg_popup>0){float a=egg_popup>0.5f?1.0f:egg_popup/0.5f;unsigned al=(unsigned)(0x80*a)&0xff;
        gsKit_prim_sprite(gs,150,150,490,262,2,GS_SETREG_RGBAQ(0x20,0x18,0x04,al*3/4,0));
        gsKit_prim_sprite(gs,150,150,490,154,2,GS_SETREG_RGBAQ(0xf0,0xc0,0x20,al,0));
        font_draw(gs,FONT_BASIC,320,190,1.3f,FONT_CENTER,0x00408080u|(al<<24),"OVO DOURADO!");
        font_draw(gs,FONT_BASIC,320,226,0.6f,FONT_CENTER,0x00808080u|(al<<24),"VOCE ENCONTROU UM OVO DOURADO");}
    else if(g->state==AIMING && egg_chest_level(g) && egg_chest_present(g) && !(g->golden_egg[g->level>>3]&(1<<(g->level&7))))
        font_draw(gs,FONT_BASIC,320,424,0.5f,FONT_CENTER,0x60707880,"TRIANGULO: ABRIR O BAU");
}
static void render(const Game *g, int connected, int paused,int menu)
{
    /* Menus with the original art take the texture slots; a stage brings its bank back. */
    /* Clip to the 640 x 448 frame: pieces of sprites drawn off the bottom (the menu birds start
       below the screen) would otherwise land in the VRAM after the frame buffer. */
    gsKit_set_scissor(gs,GS_SETREG_SCISSOR(0,639,0,447));
    if(menu && font_ready() && menu_gfx_show(gs)){menu_screens(g);gsKit_queue_exec(gs);gsKit_sync_flip(gs);return;}
    /* Swap texture banks when the active stage belongs to another episode. */
    sprites_select_bank(gs,game_level_bank(g->level));menu_gfx_release();
    render_scale=g->view_scale;render_pixels=g->pixels;render_ground=g->ground_y;
    render_sling_x=g->sling_x;render_sling_y=g->sling_y;
    if(!paused && !menu)visual_frame++;
    monkeys_laugh=g->state==LOST;
    u64 cream=color(248,240,210), dark=color(23,53,58), gold=color(246,191,65);
    char line[64];
    /* themes.lua: the stage's theme picture (sky, layers, ground) copied into the frame. */
    {
        /* The theme's ground texture on the stage's fixed terrain pieces (painted once per stage). */
        static BackgroundPiece pieces[MAX_LEVEL_OBJECTS];int count=0,fragile_alive=0;
        for(int i=0;i<game_object_count(g) && count<MAX_LEVEL_OBJECTS;i++){
            GameObject o;if(!game_get_object(g,i,&o)||!o.alive)continue;
            int id=ground_mask(&o);if(id<0)continue;
            if(o.kind==OBJECT_KIND_FRAGILE_GROUND)fragile_alive++;
            BackgroundPiece *p=&pieces[count++];p->sprite=id;p->x=o.x;p->y=o.y;p->angle=o.angle;
            p->scale=(render_scale/render_pixels)*SPRITE_MASK_SCALE;p->flip_x=(o.mirror&OBJECT_MIRROR_X)!=0;p->flip_y=(o.mirror&OBJECT_MIRROR_Y)!=0;
        }
        background_set_scroll(menu?0:(int)(g->cam_x*0.35f));   /* the scenery moves slower than the stage (0 on fixed-camera stages) */
        terrain_baked=background_prepare(game_level_theme(g->level),(int)render_ground,g->level+1024*fragile_alive+65536*((int)(g->user_zoom*40)+(int)(g->user_pan/8)*4096),pieces,count);
    }
    if(terrain_baked)background_draw(gs);
    else{
    gsKit_clear(gs,color(120,194,205));
    disk(555,158,24,color(255,221,121));
    disk(75,156,16,color(219,238,219)); disk(96,148,21,color(219,238,219));
    disk(120,157,15,color(219,238,219));
    for (int y=245;y<render_ground;y++) {
        float t=(y-245)/(render_ground-245);
        rect(200-200*t,y,380*t,1,color(97,158,129));
    }
    for (int y=271;y<render_ground;y++) {
        float t=(y-271)/(render_ground-271);
        rect(448-183*t,y,375*t,1,color(81,144,119));
    }
    rect(0,render_ground,640,448-render_ground,color(119,81,53));
    rect(0,render_ground,640,8,color(133,180,67));
    rect(0,render_ground+8,640,3,color(69,113,56));
    }
    sprite_draw(gs,SPR_SLING_SHOT_01_BACK,render_sling_x,render_sling_y,render_scale/render_pixels,0);
    for(int pass=0;pass<2;pass++) for(int i=0;i<game_object_count(g);i++) {
        GameObject o;if(!game_get_object(g,i,&o)||!o.alive)continue;
        if(o.kind==4){if(pass==1)pig(&o);}
        else if(pass==0)block(&o);
    }
    /* Slingshot.lua drawSlingScopeTrajectory -> drawSlingScopeNative (libAngryBirdsClassic.so, 0x105940): only the Sling Scope
       power-up draws the dots. Its scope table (Powerup_SlingScope.lua): scopeLength 11, hasAlphaDecay, alphaFactor 1.2. The
       native loop starts at t = fmod(0.2 * timer, 0.2) and steps 0.2 s while t < scopeLength; each dot is PARTICLE_SLINGDOT
       scaled by 1 - t/scopeLength with alpha alphaFactor * (1 - t/scopeLength). */
    {
        static float scope_timer;
        if(g->state==AIMING && (g->shop_mask&SHOP_SCOPE)){
            const float length=11.0f,factor=1.2f;
            scope_timer+=1.0f/60;
            float t=fmodf(0.2f*scope_timer,0.2f);
            for(;t<length;t+=0.2f){
                if(t==0)continue;
                float x,y;game_preview(g,t,&x,&y);
                if(y>render_ground-3 || x>620)break;
                float k=1-t/length,a=factor*k;if(a>1)a=1;
                if(ui_ready() && ui_width(UI_DOT)>0)ui_draw(gs,UI_DOT,x,y,k,((unsigned)(128*a)<<24)|0x808080);
                else disk(x,y,4.2f*k,color(255,252,228));
            }
        }
    }
    for(int i=0;i<game_projectile_count(g);i++){
        GameBird projectile;if(game_get_projectile(g,i,&projectile))bird(projectile.x,projectile.y,6*projectile.scale,projectile.type,projectile.angle,projectile.collided,projectile.fuse,projectile.special_used);
    }
    if(elec_loaded && !elec_on){ui_fx_for_level(g);elec_loaded=0;}else if(elec_on)elec_loaded=1;   /* back to the level's own pack once the fuse is gone */
    if(lt_loaded && !lt_on){ui_fx_for_level(g);lt_loaded=0;}else if(lt_on)lt_loaded=1;
    lt_on=0;
    elec_on=0;
    GameBlast blast;
    if(game_get_blast(g,&blast)){
        float t=1-blast.life/BLACK_VISUAL_SECONDS,r=blast.radius*(0.2f+0.8f*t);
        if(blast.y>130 && blast.y<370)disk(blast.x,blast.y,6+12*t,color(69,64,58));
        for(int i=0;i<24;i++){
            float a=i*6.2831853f/24,b=(i+1)*6.2831853f/24;
            float y1=blast.y+sinf(a)*r,y2=blast.y+sinf(b)*r;
            if(y1>=109 && y1<391 && y2>=109 && y2<391)gsKit_prim_line(gs,blast.x+cosf(a)*r,y1,blast.x+cosf(b)*r,y2,3,GS_SETREG_RGBAQ(255,188,65,(int)(128*(1-t)),0));
        }
    }
    /* Particles (PARTICLES_1): fragments of the destroyed piece's material, a smoke puff for a
       pig, feathers of the bird's colour on its first impact. Drawn only: they do not touch the
       physics. A fresh popup (time 0) marks a destruction this frame. */
    {
        enum {PARTICLES=192};
        static struct {float x,y,vx,vy,angle,spin,life,max,scale;int sprite,kind;} part[PARTICLES];static int next;   /* kind: 0 plain, 1 Power Potion bubble (powerPotionExplosion), 2 rising seed bubble (superSeedActivationBurst) */
        static int prev_hit[16];
        #define SPAWN(spr,px,py,sp,sc,lf) do{int _i=next;next=(next+1)%PARTICLES;float _a=(rand()%628)/100.0f,_v=(sp)*(0.4f+(rand()%60)/100.0f);\
            part[_i].x=(px);part[_i].y=(py);part[_i].vx=cosf(_a)*_v;part[_i].vy=sinf(_a)*_v-(sp)*0.5f;part[_i].angle=_a;\
            part[_i].spin=((rand()%200)-100)/20.0f;part[_i].life=part[_i].max=(lf);part[_i].scale=(sc);part[_i].sprite=(spr);part[_i].kind=0;}while(0)
        for(int k=0;k<GAME_POPUPS;k++){
            const GamePopup *pp=&g->popups[k];if(pp->time!=0 || pp->life<=0)continue;
            int m=pp->kind==POPUP_PIECE?pp->material&255:pp->material;
            if(pp->kind==POPUP_PIG){for(int i=0;i<4;i++)SPAWN(UI_SMOKE+rand()%3,pp->x,pp->y,40,1.0f,0.7f);
                /* smokeBuff (pigMaterial): SMOKE_CLOUD_1-6 played over 0.35 s at scale 1.5 */
                SPAWN(UI_SMOKECLOUD,pp->x,pp->y,0,5.1f,0.35f);{int _l=(next+PARTICLES-1)%PARTICLES;part[_l].vx=part[_l].vy=0;part[_l].spin=0;part[_l].angle=0;part[_l].kind=5;}}
            else if(pp->kind==POPUP_PIECE){
                int base=m==2?UI_LIGHT:m==5?UI_ROCK:UI_WOOD,kinds=m==2?5:3;
                if(((pp->material>>16)&255)==1){base=UI_AMBER;kinds=3;}   /* amberBreak.lua */
                else if(((pp->material>>16)&255)==2){base=UI_AMETHYST;kinds=4;}
                else if(((pp->material>>16)&255)==26){for(int i=0;i<8;i++){SPAWN(UI_GSPARK,pp->x,pp->y,100,1.3f,1.5f);}base=-1;}   /* goldenRain.lua: SUPERSEED_SEQUENCE_1 sparks */
                else if(((pp->material>>16)&255)==27){for(int i=0;i<5;i++)SPAWN(UI_STALAK+rand()%4,pp->x,pp->y,60,1.0f,3.0f);base=-1;}   /* stalaktiteBreak.lua */
                else if(((pp->material>>16)&255)==28){for(int i=0;i<6;i++)SPAWN(UI_UMBRELLA+rand()%4,pp->x,pp->y,120,1.4f,1.3f);base=-1;}   /* umbrellaBuff.lua */
                else if(((pp->material>>16)&255)==29){base=UI_WSTAL;kinds=3;}   /* stalaktiteWhiteBreak.lua */
                else if(((pp->material>>16)&255)==25){base=UI_SAND;kinds=3;}   /* sandBuff.lua */
                else if(((pp->material>>16)&255)==23){base=UI_RUBY;kinds=3;}   /* rubyBreak.lua */
                else if(((pp->material>>16)&255)==24){base=UI_RUST;kinds=5;}   /* rustBuff.lua */
                else if(((pp->material>>16)&255)==3){for(int i=0;i<5;i++){SPAWN(UI_BAT,pp->x,pp->y,60,1.0f,1.5f);{int _l=(next+PARTICLES-1)%PARTICLES;part[_l].vy=-60-rand()%60;part[_l].angle=0;part[_l].spin=0;}}base=-1;}      /* batBuff.lua: bats fly up */   /* amberBreak.lua */
                else if(((pp->material>>16)&255)==4 || ((pp->material>>16)&255)==5){   /* flowerBuffBlue / flowerBuffRed: petals fan upwards */
                    for(int i=0;i<3;i++){int r3=rand()%3,spr=r3==2?UI_PETAL+(((pp->material>>16)&255)==4?2:3):UI_PETAL+r3;
                        SPAWN(spr,pp->x,pp->y,0,1.0f,0.7f);{int _l=(next+PARTICLES-1)%PARTICLES;float an=(-135+rand()%90)*0.01745329f,v=(75+rand()%135)*0.62f;part[_l].vx=cosf(an)*v;part[_l].vy=sinf(an)*v;part[_l].spin=(rand()%100-50)/10.0f;}}
                    base=-1;}
                else if(((pp->material>>16)&255)==6){base=UI_CHOCO;kinds=4;}
                else if(((pp->material>>16)&255)==18){   /* treasureChest: gems burst up with the coins (moneyBuff) */
                    for(int i=0;i<8;i++)SPAWN(UI_COIN+rand()%5,pp->x,pp->y,170,1.5f,1.2f);
                    for(int i=0;i<6;i++){static const int ch[6]={UI_PLANK,UI_PLANK+1,UI_GEM,UI_GEM+1,UI_GEM+2,UI_PEARL};SPAWN(ch[rand()%6],pp->x,pp->y,0,2.86f,1.5f);{int _l=(next+PARTICLES-1)%PARTICLES;part[_l].vx=(rand()%50-25)*0.62f;part[_l].vy=-(128+rand()%84)*0.62f;part[_l].spin=(rand()%100-50)/10.0f;}}
                    base=-1;}
                else if(((pp->material>>16)&255)==22){   /* goldPotBuff: coins and P_POT_1-3 */
                    for(int i=0;i<8;i++)SPAWN(UI_COIN+rand()%5,pp->x,pp->y,170,1.5f,1.2f);
                    for(int i=0;i<3;i++){SPAWN(UI_POT+i,pp->x,pp->y,170,2.86f,1.2f);}
                    base=-1;}
                else if(((pp->material>>16)&255)>=19 && ((pp->material>>16)&255)<=21){   /* giftRedBuff / giftBlueBuff: P_GIFT_* drift out slowly */
                    int b2=((pp->material>>16)&255)==19?UI_GIFTR:((pp->material>>16)&255)==20?UI_GIFTB:UI_GIFTW;
                    for(int i=0;i<6;i++){SPAWN(b2+rand()%5,pp->x,pp->y,0,2.86f,1.6f);{int _l=(next+PARTICLES-1)%PARTICLES;part[_l].vx=(rand()%50-25)*0.62f;part[_l].vy=(rand()%50-25)*0.62f;part[_l].spin=(rand()%100-50)/10.0f;}}
                    base=-1;}
                else if(((pp->material>>16)&255)==9){for(int i=0;i<8;i++)SPAWN(UI_COIN+rand()%5,pp->x,pp->y,170,1.5f,1.2f);base=-1;}   /* moneyBuff / goldPotBuff: P_COIN_1-5 */
                else if(((pp->material>>16)&255)>=10 && ((pp->material>>16)&255)<=17){   /* easterEggPuff / flower1-7Buff: they puff upwards, wobbling down */
                    int c=((pp->material>>16)&255)-10;
                    for(int i=0;i<6;i++){int spr;
                        if(c==0)spr=UI_PEGG+rand()%6;
                        else{static const int ix[7][2]={{0,1},{4,5},{8,8},{2,3},{6,6},{7,7},{9,9}};
                             spr=UI_PFL+ix[c-1][(c==1||c==2||c==4)?rand()%2:0];}
                        SPAWN(spr,pp->x,pp->y,0,1.0f,1.6f);{int _l=(next+PARTICLES-1)%PARTICLES;part[_l].vx=(rand()%150-75)*0.6f;part[_l].vy=-(225+rand()%150)*0.6f;part[_l].spin=(rand()%100-50)/10.0f;}}
                    base=-1;}
                else if(((pp->material>>16)&255)==7){base=UI_PINK;kinds=3;}   /* cake2Break.lua */
                else if(((pp->material>>16)&255)==8){base=UI_MINT;kinds=3;}   /* cake3Break.lua */   /* cake1Break.lua: PARTICLE_CHOCO_1-4 */
                if(base>=0)for(int i=0;i<6;i++)SPAWN(base+rand()%kinds,pp->x,pp->y,160,0.9f,0.9f);
            }
        }
        for(int i=0;i<game_projectile_count(g) && i<16;i++){
            GameBird b;if(!game_get_projectile(g,i,&b))continue;
            if(b.collided && !prev_hit[i]){
                static const int feather[11]={0,1,2,3,-1,-1,6,5,0,-3,-2};   /* -2: the globe bird's ORANGE_FEATHER_1-3 (orangeBuff) */
                int f=b.type>=0 && b.type<11?feather[b.type]:0;
                if(f==-3)for(int j=0;j<6;j++)SPAWN(UI_PFEATHER+rand()%3,b.x,b.y,120,0.8f,1.2f);   /* pinkBuff: PINK_FEATHER_1-3 */
                else if(f==-2)for(int j=0;j<6;j++)SPAWN(UI_OFEATHER+rand()%3,b.x,b.y,120,0.8f,1.2f);
                else if(f>=0)for(int j=0;j<6;j++)SPAWN(UI_FEATHER+f*3+rand()%3,b.x,b.y,120,0.8f,1.2f);
            }
            prev_hit[i]=b.collided;
        }
        for(int i=game_projectile_count(g);i<16;i++)prev_hit[i]=0;
        /* explosionBuff: clouds EXPLOSION_CLOUD_1-6 spread from the blast, growing as they fade. */
        if((g->events&GAME_EVENT_EXPLOSION) && g->explosion_x>-200 && g->explosion_x<840 && g->explosion_y>-200 && g->explosion_y<650){for(int i=0;i<8;i++)SPAWN(UI_CLOUD+rand()%6,g->explosion_x,g->explosion_y,70,2.2f,0.8f);SPAWN(UI_FLASH,g->explosion_x,g->explosion_y,0,5.2f,0.25f);int l=(next+PARTICLES-1)%PARTICLES;part[l].vx=part[l].vy=0;part[l].spin=11.0f;}   /* particles/explosion.lua */
        /* VialEffects.lua: a broken vial scatters AB_POTION_BROKEN1/2 glass (vialGlassBuff) and a coloured smoke puff (vial*SmokeBuff); the pigs it marked
           keep puffing that smoke (orange: vialOrangeSmokeBuff, pink: vialBlackSmokeBuff) with a top buff (EXPA / SKULL-like ring) until they pop. */
        {
            static int last_vial;static float aura;
            if(g->vial_seq!=last_vial){
                last_vial=g->vial_seq;
                const int smoke=g->vial_type==VIAL_ORANGE?UI_POTION_ORANGE:g->vial_type==VIAL_PINK?UI_POTION_BLACK:UI_POTION_BLUE;
                for(int i=0;i<10;i++)SPAWN(UI_POTION_BROKEN+rand()%2,g->vial_x,g->vial_y,200,0.9f,0.9f);
                for(int i=0;i<6;i++)SPAWN(smoke+rand()%4,g->vial_x,g->vial_y,30,1.2f,1.6f);
            }
            aura+=1.0f/60;
            if(aura>=0.25f && !paused && !menu){
                aura=0;
                for(int i=0;i<game_object_count(g);i++){
                    GameObject o;if(!game_get_object(g,i,&o) || !o.alive || !o.vial)continue;
                    const int smoke=o.vial==VIAL_ORANGE?UI_POTION_ORANGE:UI_POTION_BLACK;
                    SPAWN(smoke+rand()%4,o.x,o.y,20,1.0f,1.6f);
                    SPAWN(UI_POTION_EXPA+rand()%3,o.x,o.y-o.height*0.5f,12,0.8f,1.2f);
                }
            }
        }
        const float dt=1.0f/60;
        {   /* Powerup_SuperSeed.lua (the Power Potion bird) -> powerPotionExplosion x40; Powerup_HomingHat.lua -> superSeedActivationBurst x5;
               BUBBLE_PARTICLE1-5 animate over the particle's life, scale begin -> end, no gravity (the seed burst rises, gravityY -300) */
            static int pot_on,last_homing=-1;GameBird b;static float pt_x[24],pt_y[24],pt_life[24];static int pt_kind[24],pt_n,pt_loaded;const float k=render_scale/render_pixels/0.75f;
            if(game_projectile_count(g)>0 && game_get_projectile(g,0,&b)){
                if(b.scale>1.001f && !paused && !menu && rand()%4==0){SPAWN(UI_BURP,b.x+(rand()%100-50)*0.3f*k*0.75f,b.y+(rand()%100-50)*0.3f*k*0.75f,0,k*(0.1f+(rand()%20)/100.0f),1.2f);int l=(next+PARTICLES-1)%PARTICLES;part[l].vx=(rand()%20-10)*0.5f;part[l].vy=-(30+rand()%10)*0.5f;part[l].kind=3;}   /* powerPotionBubbles: rising bubbles on the Power Potion bird */
                if(b.scale>1.001f && !pot_on){pot_on=1;pt_x[pt_n%24]=b.x;pt_y[pt_n%24]=b.y;pt_life[pt_n%24]=0.5f;pt_kind[pt_n%24]=1;pt_n++;for(int n=0;n<40;n++){SPAWN(UI_PUFF,b.x,b.y,0,k*(1.2f+(rand()%30)/100.0f),0.8f);int l=(next+PARTICLES-1)%PARTICLES;float a=(-230+(rand()%280))*0.01745329f,v=(130+rand()%80)*0.5f;part[l].vx=cosf(a)*v;part[l].vy=sinf(a)*v;part[l].kind=1;}}
                if(b.scale>1.001f && !paused && !menu){   /* powerPotionTrail (SEQUENCE_1-3 animated trail) and superSeedActivation (TRANSFORMATION_1-2) */
                    static float tr_t;tr_t-=dt;if(tr_t<=0){tr_t=0.05f;pt_x[pt_n%24]=b.x;pt_y[pt_n%24]=b.y;pt_life[pt_n%24]=0.5f;pt_kind[pt_n%24]=0;pt_n++;}
                }
                if(b.scale<=1.001f)pot_on=0;
                if(last_homing>=0 && g->homing_seq!=last_homing)for(int n=0;n<5;n++){SPAWN(UI_PUFF,b.x,b.y,0,k*(0.4f+(rand()%20)/100.0f),0.8f);int l=(next+PARTICLES-1)%PARTICLES;float a=(-230+(rand()%280))*0.01745329f,v=(130+rand()%80)*0.5f;part[l].vx=cosf(a)*v;part[l].vy=sinf(a)*v;part[l].kind=2;}
            }else pot_on=0;
            last_homing=g->homing_seq;
            {   /* confettis* (levelParticles of the Birdday 2 levels): P_CONFETTI_*_1-3 drift over the stage */
                static float cf_x[40],cf_y[40],cf_vx[40],cf_vy[40],cf_a[40],cf_s[40],cf_life[40];static int cf_spr[40],cf_n;static float cf_t;
                int mask=confetti_mask(game_level_script(g->level));
                if(mask && !paused && !menu){cf_t-=dt;
                    if(cf_t<=0){cf_t=0.2f;int col;do col=rand()%3;while(!(mask&(1<<col)));int j=cf_n++%40;
                        cf_x[j]=300+rand()%420;cf_y[j]=-10;cf_vx[j]=-(40+rand()%80);cf_vy[j]=35+rand()%50;cf_a[j]=(rand()%628)/100.0f;cf_s[j]=(rand()%160-80)/10.0f;cf_life[j]=9;cf_spr[j]=UI_CONF+col*3+rand()%3;}
                    for(int j=0;j<40;j++)if(cf_life[j]>0){cf_life[j]-=dt;cf_x[j]+=cf_vx[j]*dt+sinf(cf_life[j]*3+j)*0.6f;cf_y[j]+=cf_vy[j]*dt;cf_a[j]+=cf_s[j]*dt;}}
                if(mask){ui_fx_select(UI_FX_FSCORE);for(int j=0;j<40;j++)if(cf_life[j]>0 && cf_y[j]<500 && cf_x[j]>-20)ui_draw_rotated(gs,cf_spr[j],cf_x[j],cf_y[j],1.0f,cf_a[j],0x80808080);}
            }
            {   /* draw the Power Potion trail / transformation animations (pack UI_FX_PPOT is in VRAM only while they last) */
                static unsigned char bub_prev[1024];static float pop_x[8],pop_y[8],pop_t[8];static int pop_n;int bub_now=0;
                for(int i=0;i<game_object_count(g) && i<1024;i++){GameObject o;if(!game_get_object(g,i,&o))continue;
                    int on=o.alive && o.anim==3;if(on)bub_now=1;
                    if(!on && bub_prev[i] && o.alive && !paused){pop_x[pop_n%8]=o.x;pop_y[pop_n%8]=o.y;pop_t[pop_n%8]=0.3f;pop_n++;}   /* bubblePop (P_BUBBLE_POP_1-3) */
                    bub_prev[i]=(unsigned char)on;}
                int live=bub_now;for(int i=0;i<24;i++)if(pt_life[i]>0){live=1;break;}for(int i=0;i<8;i++)if(pop_t[i]>0)live=1;
                if(live){ui_fx_select(UI_FX_PPOT);pt_loaded=1;
                    for(int i=0;i<game_object_count(g) && i<1024;i++)if(bub_prev[i]){GameObject o;if(!game_get_object(g,i,&o))continue;   /* bubbles.lua drawIngameBubbles: P_BIRDBUBBLE_1-3 around what floats in a bubble */
                        float d=(o.width>o.height?o.width:o.height)*1.3f/(62*0.75f);if(d<0.6f)d=0.6f;if(d>3.5f)d=3.5f;
                        ui_draw(gs,UI_BBL+i%3,o.x,o.y,d,0x80808080);}
                    for(int i=0;i<8;i++)if(pop_t[i]>0){int fr=(int)((1-pop_t[i]/0.3f)*3);if(fr>2)fr=2;ui_draw(gs,UI_BPOP+fr,pop_x[i],pop_y[i],1.0f,0x80808080);if(!paused && !menu)pop_t[i]-=dt;}
                    for(int i=0;i<24;i++)if(pt_life[i]>0){
                        float t=pt_life[i]/0.5f;int fr=pt_kind[i]?(int)((1-t)*2):(int)((1-t)*3);if(fr>(pt_kind[i]?1:2))fr=pt_kind[i]?1:2;
                        float sc=pt_kind[i]?k*(0.2f+0.8f*(1-t))*0.9f:k*(0.45f*t+0.12f*(1-t))*1.6f;
                        ui_draw(gs,(pt_kind[i]?UI_PTRANS:UI_PSEQ)+fr,pt_x[i],pt_y[i],sc,((unsigned)(0x80*(t<0.3f?t/0.3f:1))<<24)|0x00808080u);
                        if(!paused && !menu)pt_life[i]-=dt;}
                }else if(pt_loaded){ui_fx_for_level(g);pt_loaded=0;}
            }
            {   /* cannonShotExplosion (EggDefenderGadget_Cannon.lua): CANNON_PARTICLE_3, 2, 1 at the muzzle when a cannon fires */
                static int last_cannon=-1;
                if(last_cannon>=0 && g->cannon_seq!=last_cannon && g->cannon_x>-100 && g->cannon_x<740)for(int n=0;n<2;n++){SPAWN(UI_CANNON+2,g->cannon_x,g->cannon_y,0,k*(0.7f+0.3f*n),0.46f);int l=(next+PARTICLES-1)%PARTICLES;part[l].vx=part[l].vy=0;part[l].kind=4;}
                last_cannon=g->cannon_seq;
            }
        }
        {   /* EggDefenderScoreHud.lua: CHECKPOINT_FLAG with CHECKPOINT_FLAG_EFFECT when a checkpoint is created (a wave after the first arrives) */
            {   /* eggShells (white bird egg burst), quake_smoke (Bird Quake), dropBuff (ambient drip of the CRACK blocks), Powerup_DoubleScore popup sprite */
                {static int last_red=-1;static float red_t;   /* redBirdPissed (30 feathers when the red bird charges) and redBirdPissedTrail */
                 if(last_red<0 || g->red_seq<last_red)last_red=g->red_seq;
                 if(g->red_seq!=last_red){last_red=g->red_seq;for(int n=0;n<30;n++){float an=(rand()%628)/100.0f,v=(100+rand()%100)*0.625f;SPAWN(UI_RFEATHER+rand()%6,g->red_x,g->red_y,0,1.4f+(rand()%140)/100.0f,0.9f);int l=(next+PARTICLES-1)%PARTICLES;part[l].vx=cosf(an)*v;part[l].vy=sinf(an)*v;part[l].spin=(rand()%100-50)/10.0f;}}
                 if(g->red_on && !paused){red_t-=dt;if(red_t<=0){red_t=0.1f;SPAWN(UI_RFEATHER+rand()%6,g->red_x,g->red_y,0,1.2f+(rand()%100)/100.0f,0.7f);int l=(next+PARTICLES-1)%PARTICLES;part[l].vx=(rand()%40-20);part[l].vy=(rand()%40-20);}}}
                {static int last_act=-1;static float burst_hold;static int bl;static float shock_intro;
                 if(last_act<0 || act_seq<last_act)last_act=act_seq;
                 if(act_seq!=last_act){last_act=act_seq;burst_hold=1.2f;if(game_powerup(g)==POWERUP_SHOCKWAVE)shock_intro=0.75f;
                    for(int n=0;n<40;n++){float an=(rand()%628)/100.0f,v=(125+rand()%375)*0.6f;SPAWN(UI_SPARK,g->x,g->y,0,1.56f*(0.5f+(rand()%150)/100.0f),1.0f);int l=(next+PARTICLES-1)%PARTICLES;part[l].vx=cosf(an)*v;part[l].vy=sinf(an)*v;part[l].spin=(rand()%160-80)/10.0f;}
                    SPAWN(UI_SEQ,g->x,g->y,0,2.08f,0.72f);{int l=(next+PARTICLES-1)%PARTICLES;part[l].vx=part[l].vy=0;part[l].spin=0;}}
                 {static int ks_level=-1;static float ks_t;   /* Powerup_KingSling.lua: superSlingActivation (POWERUP_SEQUENCE_1-9) at the slingshot when the stage starts */
                  if(g->level!=ks_level){ks_level=g->level;ks_t=game_powerup(g)==POWERUP_KING_SLING?1.0f:0;}
                  if(ks_t>0 && !paused && !menu){ui_fx_select(UI_FX_KSLING);int fr=(int)((1.0f-ks_t)*9.0f);if(fr>8)fr=8;
                     ui_draw(gs,UI_KSEQ+fr,g->sling_x,g->sling_y-30,1.3f,0x80808080);ks_t-=dt;if(ks_t<=0)ui_fx_for_level(g);}}
                 if(shock_intro>0 && !paused){   /* Powerup_Shockwave.lua drawShockwavePowerUpIntro: LIGHTNING_EXPLOSION_1 pulses over the slingshot for 0.75 s */
    float k=1.0f-shock_intro/0.75f;if(ui_width(UI_LTNG+1)>0)ui_draw_rotated(gs,UI_LTNG+1,g->x,g->y,1.3f*sinf(3.14159f*k),k*1.2f,0x80808080);shock_intro-=dt;}
 if(burst_hold>0 && !paused){if(!bl){ui_fx_select(UI_FX_BURST);bl=1;}burst_hold-=dt;if(burst_hold<=0){ui_fx_for_level(g);bl=0;}}}
                static int last_egg=-1;static float quake_t,drip_t[64];
                if(last_egg<0 || g->egg_seq<last_egg)last_egg=g->egg_seq;
                if(g->egg_seq!=last_egg){last_egg=g->egg_seq;for(int n=0;n<6;n++){SPAWN(UI_SHELL+rand()%3,g->egg_x,g->egg_y,0,1.0f,1.5f);int l=(next+PARTICLES-1)%PARTICLES;part[l].vx=(rand()%120-60)*0.8f;part[l].vy=(rand()%120-60)*0.8f;part[l].spin=(rand()%80-40)/10.0f;}}
                {static float qhold;static int ql;if(g->quake_on)qhold=2.5f;if(qhold>0 && !paused){if(!ql){ui_fx_select(UI_FX_QUAKE);ql=1;}qhold-=dt;if(qhold<=0){ui_fx_for_level(g);ql=0;}}}   /* the smoke lives in its own pack, loaded while the quake runs */
                if(g->quake_on && !paused && !menu){quake_t-=dt;if(quake_t<=0){quake_t=0.72f;for(int n=0;n<2;n++){SPAWN(UI_QSMOKE,rand()%640,g->ground_y-(rand()%100),0,0.5f+(rand()%30)/100.0f,2.0f);int l=(next+PARTICLES-1)%PARTICLES;part[l].vx=(rand()%40-20);part[l].vy=-(rand()%30);part[l].spin=(rand()%100-50)/10.0f;}}}
                {static float fl_t;fl_t+=dt;   /* BP_CANNON_FUSE_FLAME: FLAME_PARTICLE_1/4/5 flicker at the breech while the cannon's fuse burns */
                 for(int i=0;i<game_object_count(g);i++){GameObject o;if(!game_get_object(g,i,&o) || !o.alive || o.anim!=1)continue;
                    static const int fr[3]={0,3,4};float c=cosf(o.angle),s=sinf(o.angle);
                    ui_draw(gs,UI_FPART+fr[(int)(fl_t*12+i)%3],o.x+c*o.width*0.42f,o.y+s*o.width*0.42f-o.height*0.35f,0.8f,0x80808080);}}
                if(!paused && !menu)for(int i=0;i<game_object_count(g) && i<64;i++){
                    GameObject o;if(!game_get_object(g,i,&o) || !o.alive || !o.definition || strcmp(o.definition,"CRACK"))continue;
                    drip_t[i]-=dt;if(drip_t[i]<=0){drip_t[i]=3.02f+(rand()%200)/100.0f;SPAWN(UI_DROP,o.x,o.y+o.height*0.3f,0,1.0f,2.5f);int l=(next+PARTICLES-1)%PARTICLES;part[l].vx=0;part[l].vy=0;part[l].spin=0;part[l].angle=0;}
                }
            }
        #undef SPAWN
            static int last_cp;static float cp_t;
            if(g->cp_seq<last_cp)last_cp=g->cp_seq;
            if(cp_t>0){
                if(!paused)cp_t-=1.0f/60;
                float t=3.0f-cp_t,e=t<0.5f?t/0.5f:1.0f,bounce=e<1?1.0f+0.25f*sinf(e*3.14159f):1.0f;unsigned a=(unsigned)(0x80*(cp_t<0.8f?cp_t/0.8f:1));
                ui_draw_rotated(gs,UI_FLAG_EFFECT,320,96,0.75f*(0.6f+0.5f*e),t*0.8f,0x00808080u|(a<<24));
                ui_draw(gs,UI_FLAG,320,96,0.55f*bounce,0x00808080u|(a<<24));
                if(cp_t<=0)ui_fx_for_level(g);
            }
        }
        for(int i=0;i<PARTICLES;i++){
            if(part[i].life<=0)continue;
            if(!paused && !menu){part[i].life-=dt;if(part[i].kind==4)part[i].sprite=UI_CANNON+2-(int)((1-part[i].life/part[i].max)*2.99f);if(part[i].kind==5){int fr=(int)((1-part[i].life/part[i].max)*6);part[i].sprite=UI_SMOKECLOUD+(fr>5?5:fr);}else if(part[i].kind){if(part[i].kind==2)part[i].vy-=300*dt;part[i].x+=part[i].vx*dt;part[i].y+=part[i].vy*dt;if(part[i].kind!=4)part[i].sprite=(part[i].kind==3?UI_BURP:UI_PUFF)+(int)((1-part[i].life/part[i].max)*(part[i].kind==3?3.99f:4.99f));}else{part[i].vy+=((part[i].sprite>=UI_BAT && part[i].sprite<UI_BAT+3)?0.0f:(part[i].sprite>=UI_RFEATHER && part[i].sprite<UI_RFEATHER+6)?0.0f:(part[i].sprite>=UI_SEQ && part[i].sprite<UI_SEQ+5)?-10.0f:(part[i].sprite>=UI_SHELL && part[i].sprite<UI_SHELL+3)?-20.0f:part[i].sprite==UI_QSMOKE?30.0f:(part[i].sprite>=UI_POTION_BLACK && part[i].sprite<UI_FLAME)?-8.0f:300.0f)*dt;if(part[i].sprite>=UI_BAT && part[i].sprite<UI_BAT+3)part[i].sprite=UI_BAT+((int)((part[i].max-part[i].life)*12))%3;part[i].x+=part[i].vx*dt;part[i].y+=part[i].vy*dt;part[i].angle+=part[i].spin*dt;}}
            if(part[i].sprite>=UI_SEQ && part[i].sprite<UI_SEQ+5){int fr=(int)((1-part[i].life/part[i].max)*5);part[i].sprite=UI_SEQ+(fr>4?4:fr);}
            float t=part[i].life/part[i].max;unsigned a=(unsigned)(0x80*(t<0.3f?t/0.3f:1));
            ui_draw_rotated(gs,part[i].sprite,part[i].x,part[i].y,part[i].scale*((part[i].sprite>=UI_RFEATHER && part[i].sprite<UI_RFEATHER+6)?t:part[i].sprite==UI_FLASH?t:part[i].sprite==UI_SPARK?(0.2f+0.8f*t):1.0f)*(part[i].sprite==UI_QSMOKE?(0.6f+0.5f*t):(part[i].sprite>=UI_SHELL && part[i].sprite<UI_SHELL+3)?(1.0f-0.4f*(1-t)):1.0f)*(part[i].kind==1?(1.0f-0.75f*(1-t)):part[i].kind==2?(1.0f+2.0f*(1-t)):part[i].kind==3?(1.0f+4.0f*(1-t)):part[i].kind==4?(0.6f+0.5f*(1-t)):1.0f)*((part[i].sprite>=UI_CLOUD && part[i].sprite<UI_CLOUD+6)?0.35f/0.3f:1.0f)*(((part[i].sprite>=UI_SMOKE && part[i].sprite<UI_SMOKE+3)||(part[i].sprite>=UI_CLOUD && part[i].sprite<UI_CLOUD+6)||(part[i].sprite>=UI_POTION_BLACK && part[i].sprite<UI_FLAME))?1.6f-0.6f*t:1),part[i].angle,0x00808080u|(a<<24));
        }
    }
    /* gamelogic.lua floating scores: pieces in FONT_SCORE; pigs (5K_GREEN) and the birds left
       (10K_<bird>) with the original score sprites. */
    for(int k=0;k<GAME_POPUPS && font_ready();k++){
        const GamePopup *pp=&g->popups[k];float sc=game_popup_scale(pp);if(sc<=0)continue;
        if((g->shop_mask&SHOP_DOUBLE) && pp->kind==POPUP_PIECE && ui_ready())ui_draw(gs,UI_DOUBLE,pp->x+18,pp->y-14,sc*0.9f*(0.75f/0.4f),0x80808080);   /* Powerup_DoubleScore: doubleScoreSprite beside the score */
        if(pp->kind==POPUP_PIECE && ((pp->material>>8)&255)>=7 && ((pp->material>>8)&255)<=18 && ui_ready() && ui_width(UI_FSCORE+((pp->material>>8)&255)-7)>0){   /* FLOWER_n_SCORE_1 (pack UI_FX_FSCORE) */
            ui_draw(gs,UI_FSCORE+((pp->material>>8)&255)-7,pp->x,pp->y,sc*0.9f,0x80808080);continue;
        }
        if(pp->kind==POPUP_PIECE && ((pp->material>>8)&255)>=1 && ((pp->material>>8)&255)<=6 && ui_ready()){   /* the block's own score sprite instead of the number */
            ui_draw(gs,((pp->material>>8)&255)==6?UI_SCORE_CAKE:UI_SCORE_1K_BLUE+((pp->material>>8)&255)-1,pp->x,pp->y,sc*0.9f*(0.75f/0.4f),0x80808080);continue;
        }
        if(pp->kind!=POPUP_PIECE && ui_ready()){
            static const int ten_k[11]={0,1,2,3,4,4,5,0,0,0,3};
            int id=pp->kind==POPUP_PIG?UI_SCORE_5K:UI_SCORE_10K+(pp->material>=0 && pp->material<11?ten_k[pp->material]:0);
            if(pp->kind!=POPUP_PIG && pp->material==BIRD_PUFFER_TYPE)id=UI_SCORE_10K_ORANGE;   /* blocks.lua: the globe bird's score sprite is 10K_ORANGE */
            else if(pp->kind!=POPUP_PIG && pp->material==BIRD_PINK_TYPE)id=UI_SCORE_10K_PINK;
            ui_draw(gs,id,pp->x,pp->y,sc*0.9f*(0.75f/0.4f),0x80808080);continue;   /* stored at 0.4 instead of 0.75 (extract_ui.SCORE_SCALE) */
        }
        char num[16];snprintf(num,sizeof(num),"%d",pp->score);
        font_draw(gs,FONT_SCORE,pp->x,pp->y-font_line(FONT_SCORE,1.8f*sc)/2,1.8f*sc,FONT_CENTER,pp->kind==POPUP_PIG?0x80208030u:pp->kind==POPUP_BIRD?0x80303080u:0x80808080u,num);
    }
    if(g->state==AIMING)bird(g->x,g->y,6,game_queue_type(g,0),0,0,-2,0);
    sprite_draw(gs,SPR_SLING_SHOT_01_FRONT,render_sling_x,render_sling_y,render_scale/render_pixels,0);
    int waiting=g->birds-(g->state==AIMING?1:0);
    /* gamelogic.lua jumpTimer: the birds waiting by the slingshot hop now and then. The native
       timings are in compiled code; here each bird waits 1-4 s at random, then hops 10 px for
       0.35 s (approximation). */
    {
        enum {HOPPERS=16};static float wait[HOPPERS],hop[HOPPERS];
        for(int i=0;i<waiting;i++){
            float lift=0;
            if(i<HOPPERS){
                if(hop[i]>0){hop[i]-=1.0f/60;lift=hop[i]>0?10*sinf(3.14159265f*(1-hop[i]/0.35f)):0;}
                else if((wait[i]-=1.0f/60)<=0){hop[i]=0.35f;wait[i]=1.0f+(rand()%300)/100.0f;}
            }
            bird(49+i*24,render_ground-15-lift,7,game_queue_type(g,i+(g->state==AIMING?1:0)),0,0,-2,0);
        }
    }
    /* GameHud.lua: score at the top right ("Pontuação", then the number), the highscore below at
       70 %; the stage name at the top left. Texts are the original pt_BR TEXTS_BASIC entries. */
    if(font_ready()){
        font_draw(gs,FONT_BASIC,624,8,0.85f,FONT_RIGHT,0x80808080,"Pontuação");
        snprintf(line,sizeof(line),"%d",g->score);font_draw(gs,FONT_BASIC,624,26,1.5f,FONT_RIGHT,0x80808080,line);
        snprintf(line,sizeof(line),"Recorde: %d",g->highscores[g->level]);font_draw(gs,FONT_BASIC,624,60,0.8f,FONT_RIGHT,0x80808080,line);
        font_draw(gs,FONT_BASIC,16,8,1.0f,FONT_LEFT,0x80808080,game_level_title(g->level));
    }else{
        text(31,20,2,gold,game_level_title(g->level));
        snprintf(line,sizeof(line),"PONTOS %05d",g->score);text(430,22,1,cream,line);
    }
    if(sprites_load_failed())text(16,40,1,gold,"SPRITES.BIN AUSENTE: COPIE-O PARA A PASTA DO ELF");
    if(save_mc_busy())mc_status(16,40,gold);
    /* Pause button (GameHud.lua INGAME_BUTTON_PAUSE; START pauses): drawn with primitives, the interface page has no room left. */
    if(!paused){
        rect(16,34,36,36,color(120,70,20));rect(18,36,32,32,gold);rect(18,36,32,16,color(250,214,110));rect(18,52,32,16,color(236,160,40));
        rect(26,42,6,20,color(255,255,255));rect(36,42,6,20,color(255,255,255));
        hint(58,46,1,0,cream,"{START}");
    }
    {   /* the right stick moves the camera: shown for a few seconds at the start of each stage */
        static int hint_level=-1,hint_frames;
        if(g->level!=hint_level){hint_level=g->level;hint_frames=420;}
        if(!paused && !menu && hint_frames>0){hint_frames--;hint(320,426,1,1,cream,"ANALÓGICO DIREITO: ZOOM E CAMERA");}
    }
    /* Power-up visor (the original's power-up bar): the stage's own power-up and the shop power-ups chosen before the stage, each as a
       coloured disc with its label; grey while it cannot be used. King Sling is always on, Bird Quake / Power Potion / Shockwave on L2
       (once), the Homing Hat on R2 in flight (once), Double Score and the extra bird for the whole stage. */
    {
        float y=96;
        typedef struct {u64 disc;const char *mark;int on;const char *label;} Entry;
        Entry entry[5];int n=0;
        const u64 grey=color(110,118,120);
        int pu=game_powerup(g);
        if(pu==POWERUP_KING_SLING)entry[n++]=(Entry){color(220,150,30),"R",1,"ESTILINGUE REAL"};
        else if(pu==POWERUP_POWER_POTION)entry[n++]=(Entry){color(150,60,200),"P",game_powerup_available(g),"{L2} POÇÃO"};
        else if(pu==POWERUP_SHOCKWAVE)entry[n++]=(Entry){color(60,120,220),"O",game_powerup_available(g),"{L2} ONDA DE CHOQUE"};
        else if(pu==POWERUP_BIRD_QUAKE)entry[n++]=(Entry){color(190,110,50),"T",game_powerup_available(g),"{L2} TERREMOTO"};
        if(g->shop_mask&SHOP_HOMING)entry[n++]=(Entry){color(70,160,230),"H",game_homing_available(g),"{R2} CHAPÉU TELEGUIADO"};
        if(g->shop_mask&SHOP_DOUBLE)entry[n++]=(Entry){color(240,190,40),"2X",1,"PONTOS EM DOBRO"};
        if(g->shop_mask&SHOP_SCOPE)entry[n++]=(Entry){color(120,200,140),"M",1,"MIRA TELESCÓPICA"};
        if(g->shop_mask&SHOP_EXTRA_BIRD)entry[n++]=(Entry){g->shop_bird==BIRD_BLUE_TYPE?color(70,140,230):g->shop_bird==BIRD_YELLOW_TYPE?color(240,200,40):color(210,50,40),"+1",1,"PÁSSARO EXTRA"};
        for(int i=0;i<n;i++,y+=30){
            const Entry *e=&entry[i];
            disk(30,y,13,color(30,40,44));disk(30,y,11,e->on?e->disc:grey);
            text(30-(int)strlen(e->mark)*3,y-3,1,e->on?color(255,255,255):color(200,205,205),e->mark);
            hint(52,y-4,1,0,e->on?cream:color(150,158,160),e->label);
        }
    }
    if ((g->state==WON && won_wait<=0) || g->state==LOST || paused) {
        if(!paused && g->state==WON && ui_ready()){
            /* level_end.lua LevelComplete with the original sprites: stars at 0.4 of the height,
               spaced 1/8 of the width, the score below, the badge to its right, buttons at 0.8. */
            char line[48];
            rect(90,128,460,272,dark);
            text(172,138,2,gold,"NÍVEL CONCLUÍDO!");
            int shown=level_end_shown_stars(&level_end);
            for(int i=0;i<3;i++)ui_draw(gs,UI_STAR_1+i,220+i*100,i==1?192:200,i==1?0.95f:0.8f,i<shown?0x80808080:0x80202020);
            /* levelCompleteStars1-3: a burst of P_STAR_1-5 as each star appears (circle emitter,
               fast start, gravity pulling them down, spinning, fading out). */
            {
                enum {STARS=240};static struct {float x,y,vx,vy,a,spin,life,sc;int s,sq;} sp[STARS];static int sn,last;
                if(shown<last)last=0;
                for(;last<shown;last++){if(level_end_new_highscore(&level_end)){ui_fx_select(UI_FX_BURST);for(int k=0;k<6;k++){int i=sn;sn=(sn+1)%STARS;sp[i].x=220+last*100;sp[i].y=last==1?192:200;sp[i].vx=(rand()%200-100)*1.0f;sp[i].vy=(rand()%200-100)*1.0f;sp[i].a=(rand()%100-50)/10.0f;sp[i].spin=(rand()%100-50)/10.0f;sp[i].life=1.5f;sp[i].sc=(0.3f+(rand()%51)/100.0f)*2.0f;sp[i].s=UI_SSEQ;sp[i].sq=1;}}   /* starBurst.lua: SUPERSEED_SEQUENCE_1-7 over 1.5 s on a new high score */
                    /* levelCompleteStars1/2/3.lua (particleList): 40 particles per star, emitter_circle angles (degrees, 0 = right, y down) and
                       speeds, gravityY 300, lifeTime 5 s, scale 0.5..2 -> 0.2, start angle -180..180, angular speed 2..8, sprites P_STAR_1-5 + P_SMOKE_3.
                       Star N uses levelCompleteStarsN. Original 1024x768 units -> 640x448 screen: x0.625; stored P_STAR is 0.68 of the original, UI 0.4. */
                    static const float amin[3]={160,-150,20},amax[3]={260,-30,-70},vmin[3]={400,300,400},vmax[3]={1600,1000,1600};
                    for(int k=0;k<40;k++){
                    int i=sn;sn=(sn+1)%STARS;float f=(rand()%1001)/1000.0f,an=(amin[last%3]+(amax[last%3]-amin[last%3])*f)*3.14159265f/180,v=(vmin[last%3]+(vmax[last%3]-vmin[last%3])*((rand()%1001)/1000.0f))*0.625f;
                    sp[i].x=220+last*100+((rand()%1001)/1000.0f-0.5f)*33;sp[i].y=(last==1?192:200)+((rand()%1001)/1000.0f-0.5f)*33;sp[i].vx=cosf(an)*v;sp[i].vy=sinf(an)*v;
                    sp[i].a=((rand()%361)-180)*3.14159265f/180;sp[i].spin=2+(rand()%1001)/1000.0f*6;sp[i].life=5.0f;sp[i].sc=0.5f+(rand()%1001)/1000.0f*1.5f;sp[i].s=rand()%6==5?UI_SMOKE3:UI_PSTAR+rand()%5;sp[i].sq=0;
                }}
                for(int i=0;i<STARS;i++)if(sp[i].life>0){
                    float dt=1.0f/60;sp[i].life-=dt;
                    if(sp[i].sq){sp[i].vy+=400*dt;sp[i].x+=sp[i].vx*dt;sp[i].y+=sp[i].vy*dt;sp[i].a+=sp[i].spin*dt;float al=1;int fr=(int)((1.5f-sp[i].life)/1.5f*7);sp[i].s=UI_SSEQ+(fr>6?6:fr);sp[i].vy-=400*dt-100*dt;
                        if(sp[i].y>110 && sp[i].y<440)ui_draw_rotated(gs,sp[i].s,sp[i].x,sp[i].y,sp[i].sc*(sp[i].life/1.5f),sp[i].a,((unsigned)(0x80*al)<<24)|0x808080);continue;}
                    sp[i].vy+=300*0.625f*dt;sp[i].x+=sp[i].vx*dt;sp[i].y+=sp[i].vy*dt;sp[i].a+=sp[i].spin*dt;
                    float u=1-sp[i].life/5.0f,sc=(sp[i].sc+(0.2f-sp[i].sc)*u)*0.588f;   /* scale begin -> 0.2 over lifeTime */
                    if(sp[i].s==UI_SMOKE3)sc*=2.25f;   /* P_SMOKE_3 is stored at 0.3 of the original */
                    if(sp[i].y>-40 && sp[i].y<470)ui_draw_rotated(gs,sp[i].s,sp[i].x,sp[i].y,sc,sp[i].a,0x80808080);
                }
            }
            snprintf(line,sizeof(line),"%d",level_end_shown_score(&level_end));text(320-(int)strlen(line)*12,262,2,cream,line);
            if(level_end_new_highscore(&level_end))ui_draw(gs,UI_NEW_HIGHSCORE,470,270,1.0f,0x80808080);
            else if(!level_end_counting(&level_end)){snprintf(line,sizeof(line),"Recorde: %d",g->highscores[g->level]);text(320-(int)strlen(line)*6,292,1,cream,line);}
            {static const int id[3]={UI_MENU,UI_RESTART,UI_NEXT};static const char *const label[3]={"MENU","REINICIAR","PRÓXIMA"};
             static const float x[3]={230,320,410};end_buttons(id,label,3,x,330);}
            hint(320,378,1,1,cream,"{PADLR} ESCOLHER   {X} CONFIRMAR");
        } else if(!paused && g->state==LOST && ui_ready()){
            /* level_end.lua LevelFailed: LEVEL_FAILED_PIG, menu and restart buttons. */
            rect(150,150,340,250,dark);
            text(178,160,2,gold,"NÍVEL NÃO CONCLUÍDO!");
            ui_draw(gs,UI_FAILED_PIG,320,250,1.0f,0x80808080);
            {static int pop_f;static clock_t pop_last;clock_t now=clock();if(now-pop_last>CLOCKS_PER_SEC/8)pop_f=0;pop_last=now;pop_f++;   /* EggDefenderLevelEnd.lua popImage: POP_PIG bursts next to the pig */
             if(g->level>=715 && g->level<=744){ui_fx_select(UI_FX_KSLING);if(pop_f<45 && ui_width(UI_POP)>0)ui_draw_rotated(gs,UI_POP,385,215,1.3f*sinf(3.14159f*pop_f/45.0f),0.05f,0x80808080);}}
            if(game_checkpoint_available(g)){   /* RESTART_CHECKPOINT (EggDefenderLevelEnd.lua): back to the wave of the last checkpoint */
                static const int id[3]={UI_MENU,UI_RESTART,UI_RESUME};static const char *const label[3]={"MENU","REINICIAR","CHECKPOINT"};
                static const float x[3]={230,320,410};end_buttons(id,label,3,x,322);
            }else{static const int id[2]={UI_MENU,UI_RESTART};static const char *const label[2]={"MENU","REINICIAR"};
             static const float x[2]={270,370};end_buttons(id,label,2,x,322);}
            hint(320,378,1,1,cream,"{PADLR} ESCOLHER   {X} CONFIRMAR");
        } else if(!paused && g->state==WON){
            /* level_end.lua LevelComplete: stars, score counting up, new-highscore badge, buttons. */
            static const char *stars[4]={"","*","* *","* * *"};char line[48];
            rect(106,165,428,126,dark);
            text(130,178,2,gold,"NÍVEL CONCLUÍDO!");
            text(400,174,3,gold,stars[level_end_shown_stars(&level_end)]);
            snprintf(line,sizeof(line),"%d",level_end_shown_score(&level_end));text(130,212,2,cream,line);
            if(level_end_new_highscore(&level_end))text(300,214,1,gold,"Novo recorde!");
            else if(!level_end_counting(&level_end)){snprintf(line,sizeof(line),"RECORDE %d",g->highscores[g->level]);text(300,214,1,cream,line);}
            {static const char *const name[3]={"MENU","REINICIAR","PRÓXIMA"};
             for(int b=0;b<3;b++)text(130+b*110,250,1,b==end_choice?gold:cream,name[b]);
             hint(130,270,1,0,cream,"{PADLR} ESCOLHER   {X} CONFIRMAR");}
        } else if(paused && ui_ready() && font_ready()){
            /* PausePage.lua: a side panel with resume at the top, restart and menu below it and
               the sound toggle at the bottom (the cross of BUTTON_OFF over it when muted). */
            gsKit_prim_sprite(gs,0,0,150,448,1,GS_SETREG_RGBAQ(10,24,30,0x60,0));
            gsKit_prim_sprite(gs,150,0,640,448,1,GS_SETREG_RGBAQ(0,0,0,0x30,0));
            gsKit_prim_sprite(gs,186,236,640,368,1,GS_SETREG_RGBAQ(10,24,30,0x60,0));   /* behind the hints */
            /* The chosen button is bigger and brighter, with a light ring behind it. */
            static const float by[4]={66,152,238,324},bs[4]={1.7f,1.45f,1.45f,1.6f};
            static const char *label[4]={"CONTINUAR","REINICIAR","MENU","SOM"};
            static const int id[4]={UI_RESUME,UI_RESTART,UI_MENU,UI_SOUND};
            int sound_on=!strcmp(audio_status(),"SOM LIGADO");
            for(int b=0;b<4;b++){
                int sel=b==pause_choice;float k=bs[b]*(sel?1.1f:1.0f);
                if(sel)disk(62,by[b],ui_width(id[b])*k*0.37f+3,color(255,236,150));   /* a slim ring, just wider than the visible button */
                ui_draw(gs,id[b],62,by[b],k,sel?0x80909090:0x80606060);
                if(b==3 && !sound_on)ui_draw(gs,UI_SOUND_OFF,62,by[b],k*0.9f,0x80808080);
                text(16,by[b]+32,1,sel?gold:cream,label[b]);
            }
            hint(16,396,1,0,color(135,192,181),"{PADUD} NAVEGAR");
            hint(16,414,1,0,color(135,192,181),"{X} ESCOLHER   {O} VOLTAR");
            font_draw(gs,FONT_BASIC,395,150,2.2f,FONT_CENTER,0x80808080,"pausa");
            hint(200,250,1,0,cream,"{PAD} MIRA   {X} LANÇAR");
            hint(200,270,1,0,cream,"{Q} SEGURAR: AJUSTE FINO");
            hint(200,290,1,0,cream,"{X} NO AR: HABILIDADE   {SELECT} FASES");
            hint(200,310,1,0,cream,"ANALÓGICO DIREITO: ZOOM E CAMERA");
            text(200,330,1,color(135,192,181),"VERSAO " GAME_VERSION " / PLAYSTATION 2");
            mc_status(200,350,color(135,192,181));
        } else if(paused){
            /* MT_PAUSE; the controls, version and memory-card state live here (the original HUD has none). */
            rect(70,110,500,250,dark);
            text(250,122,2,gold,"PAUSA");
            hint(90,160,1,0,cream,"{PAD} MIRA   {X} LANÇAR");
            hint(90,180,1,0,cream,"{Q} SEGURAR: AJUSTE FINO");
            hint(90,200,1,0,cream,"{X} NO AR: HABILIDADE DO PÁSSARO");
            hint(90,220,1,0,cream,"{T} REINICIAR   {SELECT} FASES");
            hint(90,260,1,0,cream,"ANALÓGICO DIREITO: ZOOM E CAMERA");
            hint(90,240,1,0,cream,"{R3} SOM   {START} CONTINUAR");
            text(90,278,1,color(135,192,181),"VERSAO " GAME_VERSION " / PLAYSTATION 2");
            text(90,298,1,color(135,192,181),audio_status());
            mc_status(90,318,color(135,192,181));
        } else {
            rect(106,185,428,86,dark);
            text(130,204,2,gold,"NÍVEL NÃO CONCLUÍDO!");
            {static const char *const name[2]={"MENU","REINICIAR"};
             for(int b=0;b<2;b++)text(130+b*120,232,1,b==end_choice?gold:cream,name[b]);
             hint(130,252,1,0,cream,"{PADLR} ESCOLHER   {X} CONFIRMAR");}
        }
    }
    if (!connected) text(300,119,1,color(128,48,41),"CONECTE O CONTROLE 1");
    if(menu){
        /* episode_selection.lua / level_selection.lua: episodes, then 15 stages per page (5 x 3). */
        const Menu *m=&menu_state;u64 grey=color(125,142,138),panel=color(44,82,79);
        rect(40,140,560,250,dark);
        if(m->screen==MENU_EPISODES){
            text(60,152,2,gold,"EPISODIOS");
            int n=menu_episode_count(),first=(m->episode/MENU_EPISODES_PER_PAGE)*MENU_EPISODES_PER_PAGE;
            for(int e=first;e<n && e<first+MENU_EPISODES_PER_PAGE;e++){
                float y=186+(e-first)*28;int f=menu_episode_first(e),size=menu_episode_size(e),done=0,stars=0;
                for(int i=f;i<f+size;i++)if(g->highscores[i]>0){done++;stars+=game_level_stars(i,g->highscores[i]);}
                int open=f<g->unlocked;
                if(e==m->episode)rect(52,y-5,536,25,panel);
                text(64,y,1,open?cream:grey,menu_episode_name(e));
                if(open)snprintf(line,sizeof(line),"%3d/%-3d FASES  %3d/%-3d *",done,size,stars,size*3);
                else snprintf(line,sizeof(line),"BLOQUEADO");
                text(340,y,1,open?gold:grey,line);
            }
            snprintf(line,sizeof(line),"EPISODIO %d DE %d",m->episode+1,n);
            text(60,358,1,color(156,195,178),line);
            hint(60,372,1,0,cream,"{PADUD} EPISODIO  {X} ABRIR  {O}/{SELECT} VOLTAR AO JOGO");
        }else{
            int f=menu_episode_first(m->episode),size=menu_episode_size(m->episode);
            int page=m->level/MENU_PER_PAGE,pages=(size+MENU_PER_PAGE-1)/MENU_PER_PAGE;
            text(60,152,2,gold,menu_episode_name(m->episode));
            for(int c=0;c<MENU_PER_PAGE;c++){
                int l=page*MENU_PER_PAGE+c;if(l>=size)break;
                int i=f+l,open=i<g->unlocked;float x=70+(c%MENU_COLUMNS)*102,y=186+(c/MENU_COLUMNS)*52;
                rect(x,y,88,44,l==m->level?gold:open?panel:color(30,45,44));
                text(x+8,y+6,2,l==m->level?dark:open?cream:grey,open?menu_level_label(i):"--");
                static const char *star_text[4]={"","*","* *","* * *"};
                if(open)text(x+8,y+30,1,l==m->level?dark:gold,star_text[game_level_stars(i,g->highscores[i])]);
            }
            for(int d=0;d<pages && d<24;d++)rect(320-pages*7+d*14,344,8,8,d==page?cream:grey);
            int i=f+m->level;
            if(i<g->unlocked)snprintf(line,sizeof(line),"%s  RECORDE %05d",game_level_title(i),g->highscores[i]);
            else snprintf(line,sizeof(line),"%s  BLOQUEADA",game_level_title(i));
            text(60,358,1,color(156,195,178),line);
            hint(60,372,1,0,cream,"{PAD} FASE  {L2}{R2} PAGINA  {X} JOGAR  {O} EPISODIOS");
        }
        mc_status(430,152,color(156,195,178));
        if(shop_open){
            u64 on=color(120,220,140);
            rect(90,150,460,230,color(24,52,50));rect(94,154,452,222,dark);
            text(112,166,2,gold,"POWER-UPS");
            snprintf(line,sizeof(line),"%s",game_level_title(shop_open-1));text(112,192,1,color(156,195,178),line);
            for(int r=0;r<5;r++){
                float y=218+r*30;if(r==shop_row)rect(104,y-6,432,26,panel);
                u64 c=r==shop_row?gold:cream;
                if(r==0)snprintf(line,sizeof(line),"DOBRO DE PONTOS     %s",g->shop_mask&SHOP_DOUBLE?"LIGADO":"DESLIGADO");
                else if(r==1)snprintf(line,sizeof(line),"PASSARO EXTRA  %-9s %s",shop_bird_names[shop_bird_index(g->shop_bird)],g->shop_mask&SHOP_EXTRA_BIRD?"LIGADO":"DESLIGADO");
                else if(r==2)snprintf(line,sizeof(line),"CHAPEU TELEGUIADO  %s",g->shop_mask&SHOP_HOMING?"LIGADO":"DESLIGADO");
                else if(r==3)snprintf(line,sizeof(line),"MIRA TELESCOPICA   %s",g->shop_mask&SHOP_SCOPE?"LIGADO":"DESLIGADO");
                else snprintf(line,sizeof(line),"JOGAR");
                text(120,y,1,c,line);
                if(r<4 && (g->shop_mask&(r==0?SHOP_DOUBLE:r==1?SHOP_EXTRA_BIRD:r==2?SHOP_HOMING:SHOP_SCOPE)))rect(112,y,5,10,on);
            }
            hint(112,352,1,0,cream,"{PADUD} ESCOLHER  {PADLR}/{X} MUDAR  {O} VOLTAR");
            if(g->shop_mask&SHOP_HOMING)text(112,366,1,color(156,195,178),"R2 NO VOO: O PASSARO PERSEGUE O PORCO");
        }
    }
    egg_overlay(g);
    gsKit_queue_exec(gs);
    gsKit_sync_flip(gs);
}

static int init_pad(void)
{
    int sio = SifLoadModule("rom0:SIO2MAN",0,NULL);
    int pad = SifLoadModule("rom0:PADMAN",0,NULL);
    if (sio<0 || pad<0) { printf("PS2Birds: pad modules %d %d\n",sio,pad); return 0; }
    if (padInit(0)<0) return 0;
    return padPortOpen(0,0,pad_buffer) != 0;
}

/* The data files (SPRITES.BIN, SOUNDS.BIN, CAMPAIGN.BIN, made from the player's APK by
   tools/gerar_iso.py) sit next to the ELF: on the disc (cdrom0:\\NAME;1) or in the folder
   the ELF was started from (mass:, host:, hdd...). */
static char data_dir[256];static int data_on_disc;
static void set_data_dir(int argc,char **argv)
{
    const char *self=argc>0 && argv && argv[0]?argv[0]:"";
    if(!strncmp(self,"cdrom",5)){data_on_disc=1;return;}
    size_t cut=0;for(size_t i=0;self[i];i++)if(self[i]=='/'||self[i]=='\\'||self[i]==':')cut=i+1;
    if(cut==0 || cut>=sizeof(data_dir)-16)strcpy(data_dir,"host:");
    else{memcpy(data_dir,self,cut);data_dir[cut]=0;}
}
static const char *data_file(const char *name,char *out)
{
    if(data_on_disc)sprintf(out,"cdrom0:\\%s;1",name);else sprintf(out,"%s%s",data_dir,name);
    return out;
}
/* Started as a plain ELF (USB, HDD, emulator) the folder is taken from the path the loader gave as argv[0], but
   loaders differ (some give no folder, some a different device name). If CAMPAIGN.BIN is not there, the usual
   places next to the program are tried and the first that has it is used; the list tried is kept for the
   missing-data screen. */
static char tried_dirs[400];
static int can_open(const char *dir)
{
    char p[300];snprintf(p,sizeof(p),"%sCAMPAIGN.BIN",dir);int fd=open(p,O_RDONLY);if(fd<0)return 0;close(fd);return 1;
}
static void find_data_dir(void)
{
    if(data_on_disc)return;
    /* The default folder of the program is apps/PS2Birds (the generator writes it there): tried first. */
    static const char *const extra[]={"mass:/apps/PS2Birds/","mass0:/apps/PS2Birds/","mass:/APPS/PS2Birds/","mass0:/APPS/PS2Birds/","host:apps/PS2Birds/",
                                      "host:","mass:","mass0:","mass:/","mass0:/","./"};
    tried_dirs[0]=0;
    if(can_open(data_dir))return;
    snprintf(tried_dirs,sizeof(tried_dirs),"%s",data_dir);
    for(unsigned i=0;i<sizeof(extra)/sizeof(extra[0]);i++){
        if(!strcmp(extra[i],data_dir))continue;
        size_t n=strlen(tried_dirs);if(n+strlen(extra[i])+2<sizeof(tried_dirs))snprintf(tried_dirs+n,sizeof(tried_dirs)-n," %s",extra[i]);
        if(can_open(extra[i])){snprintf(data_dir,sizeof(data_dir),"%s",extra[i]);printf("PS2Birds: data found in '%s'\n",data_dir);return;}
    }
}
/* UI_FX.BIN: the effect pack a level needs (vials, or the amber/amethyst/pumpkin bats); one per level. */
/* levelParticles of the Birdday 2 / Golden Egg levels: confettisBlue/Green/Silver and their mixes (bit 0 blue, 1 green, 2 silver). */
static int confetti_mask(const char *script){
    static const struct {const char *name;int mask;} t[]={{"H552",1},{"H555",6},{"H556",3},{"H560",5},{"H561",4},{"H564",1},{"H565",2},{"H566",7},{"H567",6},{"H800",6},{"H801",5},{"H802",3},{"H804",4},{"H806",2},{"H900",1},{"GE_24",4}};
    if(!script)return 0;
    for(unsigned i=0;i<sizeof(t)/sizeof(t[0]);i++){const char *q=strstr(script,t[i].name);if(q && !q[strlen(t[i].name)])return t[i].mask;}
    return 0;
}
static void ui_fx_for_level(const Game *g){
    int pack=UI_FX_NONE;GameObject o;
    for(int i=0;i<game_object_count(g);i++)if(game_get_object(g,i,&o) && o.definition){
        if(!strncmp(o.definition,"BLACKBIRD_VIAL",14)){pack=UI_FX_POTIONS;break;}
        if((!strcmp(o.definition,"BUNSEN_BURNER") || !strcmp(o.definition,"BP_BUBBLE_GUN")) && pack==UI_FX_NONE)pack=UI_FX_POTIONS;   /* its flame frames live in the potions pack */
        if(pack==UI_FX_NONE && (!strncmp(o.definition,"FLOWER",6) || !strcmp(o.definition,"DINO_SCORE_FRUIT_RED") || !strcmp(o.definition,"DINO_SCORE_NECKLACE") || !strcmp(o.definition,"DINO_SCORE_FRUIT_BLUE") || !strcmp(o.definition,"XMAS_GIFT1") || !strcmp(o.definition,"XMAS_GIFT2") || !strcmp(o.definition,"XMAS_GIFT3") || !strcmp(o.definition,"MONEY_POT") || !strncmp(o.definition,"BirthdayCake_",13) || !strcmp(o.definition,"TREASURE_CHEST") || !strncmp(o.definition,"MONEY_COINS",11) || !strcmp(o.definition,"EASTER_EGG1")) && strcmp(o.definition,"FLOWER001") && strcmp(o.definition,"FLOWER002") && strcmp(o.definition,"FLOWER003"))pack=UI_FX_FSCORE;
        if(!strcmp(o.definition,"ExtraAmber") || !strcmp(o.definition,"ExtraAmethyst") || !strcmp(o.definition,"ExtraRuby") || !strncmp(o.definition,"RUSTY_TUBE",10) || !strncmp(o.definition,"ExtraStalaktite",15) || !strcmp(o.definition,"SCORE_PUMPKIN"))pack=UI_FX_GEMS;
    }
    if(pack==UI_FX_NONE)for(int i=0;i<game_object_count(g);i++)if(game_get_object(g,i,&o) && o.definition && strstr(o.definition,"bone") && !strstr(o.definition,"deco")){pack=UI_FX_GEMS;break;}   /* bone pieces: WHITE_STALAKTITE_PARTICLE (stalaktiteWhiteBreak) */
    if(pack==UI_FX_NONE && confetti_mask(game_level_script(g->level)))pack=UI_FX_FSCORE;   /* confettis* level particles */
    if(pack==UI_FX_NONE && !strncmp(game_level_script(g->level),"EggDefender",11))pack=UI_FX_POTIONS;   /* the vehicles (and their bubble guns) arrive in waves */
    ui_fx_select(pack);
}
int main(int argc,char **argv)
{
    SifInitRpc(0);
    /* 3 MiB one-shot queue (two halves): each frame carries the 560 KiB stage background. */
    gs = gsKit_init_global_custom(3*1024*1024,GS_RENDER_QUEUE_PER_POOLSIZE);
    if (!gs) { printf("PS2Birds: GS allocation failed\n"); SleepThread(); return 1; }
    gs->Mode = GS_MODE_NTSC;
    gs->Width = 640; gs->Height = 448;
    /* 16-bit frame buffers leave about 2.9 MiB of VRAM for the embedded texture pages. */
    gs->PSM = GS_PSM_CT16;
    gs->Dithering = GS_SETTING_ON;
    gs->ZBuffering = GS_SETTING_OFF;
    gs->DoubleBuffering = GS_SETTING_ON;
    dmaKit_init(D_CTRL_RELE_OFF,D_CTRL_MFD_OFF,D_CTRL_STS_UNSPEC,D_CTRL_STD_OFF,D_CTRL_RCYC_8,1<<DMA_CHANNEL_GIF);
    dmaKit_chan_init(DMA_CHANNEL_GIF);
    gsKit_init_screen(gs);
    gsKit_set_dither_matrix(gs);
    gsKit_set_dither(gs);
    gsKit_mode_switch(gs,GS_ONESHOT);
    gs->PrimAlphaEnable=GS_SETTING_ON;
    gsKit_set_primalpha(gs,ALPHA_BLEND_NORMAL,0);
    char file[300];set_data_dir(argc,argv);find_data_dir();
    sprites_set_data_path(data_file("SPRITES.BIN",file));
    audio_set_data_path(data_file("SOUNDS.BIN",file));
    music_set_data_path(data_file("MUSIC.BIN",file));
    ui_set_data_path(data_file("UI.BIN",file));
    font_set_data_path(data_file("FONT.BIN",file));
    menu_gfx_set_data_path(data_file("MENU.BIN",file));
    background_set_data_path(data_file("THEMES.BIN",file));
    cutscene_set_data_path(data_file("CUTSCENE.BIN",file));
    printf("PS2Birds: started as '%s'\n",argc>0 && argv && argv[0]?argv[0]:"");
    if(!sprites_init(gs)){printf("PS2Birds: texture VRAM allocation failed\n");SleepThread();return 1;}
    printf("PS2Birds: interface sprites %s (VRAM %u)\n",ui_init(gs)?"loaded":"unavailable",(unsigned)gs->CurrentPointer);
    printf("PS2Birds: fonts %s (VRAM %u)\n",font_init(gs)?"loaded":"unavailable",(unsigned)gs->CurrentPointer);
    printf("PS2Birds: backgrounds %s\n",background_init()?"found":"unavailable");
    pad_open = init_pad();
    printf(GAME_NAME " " GAME_VERSION ": GS ready, pad open=%d\n",pad_open);
    if(game_campaign_load_file(data_file("CAMPAIGN.BIN",file))<=0 || sprites_load_failed()){
        /* No data files: they are generated from the APK by tools/gerar_iso.py. */
        printf("PS2Birds: data files missing (%s); campaign error %d, sprites error %d\n",file,game_campaign_error(),sprites_error());
        char detail[3][96];
        snprintf(detail[0],sizeof(detail[0]),"CAMPAIGN.BIN: ERRO %d  SPRITES.BIN: ERRO %d",game_campaign_error(),sprites_error());
        snprintf(detail[1],sizeof(detail[1]),"VERSAO " GAME_VERSION);
        snprintf(detail[2],sizeof(detail[2]),"%.90s",data_on_disc?"LENDO DO DISCO (CDROM0)":tried_dirs[0]?tried_dirs:data_dir);
        for(char *q=detail[2];*q;q++)if(*q>='a'&&*q<='z')*q=(char)(*q-32);
        char more[2][96]={"",""};
        if(!data_on_disc && strlen(tried_dirs)>90)snprintf(more[0],sizeof(more[0]),"%.90s",tried_dirs+90);
        if(!data_on_disc && strlen(tried_dirs)>180)snprintf(more[1],sizeof(more[1]),"%.90s",tried_dirs+180);
        for(int k=0;k<2;k++)for(char *q=more[k];*q;q++)if(*q>='a'&&*q<='z')*q=(char)(*q-32);
        for(;;){
            gsKit_clear(gs,color(16,40,48));
            text(40,140,2,color(240,200,80),"ARQUIVOS DE DADOS AUSENTES");
            text(40,190,1,color(220,230,230),"GERE A ISO COM A FERRAMENTA GERAR_ISO");
            text(40,214,1,color(220,230,230),"E O APK ORIGINAL (VEJA O LEIA-ME).");
            text(40,250,1,color(160,190,190),"FALTA: CAMPAIGN.BIN, SPRITES.BIN OU SOUNDS.BIN");
            text(40,282,1,color(240,200,80),detail[0]);
            text(40,304,1,color(160,190,190),detail[1]);
            text(40,326,1,color(160,190,190),"PASTA:");
            text(104,326,1,color(160,190,190),detail[2]);
            text(40,342,1,color(160,190,190),more[0]);text(40,358,1,color(160,190,190),more[1]);
            text(40,382,1,color(160,190,190),"ERRO 1 ABRIR  2 LER  3 MEMORIA  4 FORMATO  5 TAMANHO  6 LIMITES");
            gsKit_queue_exec(gs);gsKit_sync_flip(gs);
        }
    }
    {extern unsigned char save_icon[];sprites_read_icon(save_icon,SAVE_ICON_BYTES);}
    Game g; game_init(&g);
    /* Autoplay (developer test, tools/emu_playtest.py): an AUTOPLAY.TXT next to the data files ("level N", "shots K", "wait S") makes the game open that stage by
       itself, fire K shots and print the outcome ("AUTOPLAY ..." lines in the console); without the file nothing changes. */
    int ap_on=0,ap_level=0,ap_shots=3,ap_shot=0,ap_stage=0,ap_frames=0;float ap_t=0,ap_wait=6.0f,ap_special=0,ap_fly=0;
    float ap_sa[16],ap_sp[16],ap_ss[16],ap_sw[16];int ap_listed=0,ap_used=0,ap_aim_ticks=0,ap_trace=0,ap_tick=0;
    float ap_clock=0,ap_press_t[32],ap_scene_at=8;unsigned ap_press_m[32];int ap_press_n=0,ap_press_done[32],ap_scene_started=0;char ap_scene[40]={0};   /* "press SECONDS cross|circle|left|right|up|down" and "scene NAME [SECONDS]" (trailer captures) */   /* "shot ANGLE POWER SPECIAL WAIT" lines: an explicit script (tests/solver4 output) */
    {char p[300];int fd=open(data_file("AUTOPLAY.TXT",p),O_RDONLY);
     if(fd>=0){char text[1024];int n=(int)read(fd,text,sizeof(text)-1);close(fd);if(n<0)n=0;text[n]=0;
      const char *q=strstr(text,"level");if(q)ap_level=atoi(q+5);
      q=strstr(text,"shots");if(q)ap_shots=atoi(q+5);
      q=strstr(text,"wait");if(q)ap_wait=(float)atof(q+4);
      for(q=text;(q=strstr(q,"shot "))!=NULL && ap_listed<16;q+=5){float a=0,pw=0,sp=-1,w=0;if(sscanf(q+5,"%f %f %f %f",&a,&pw,&sp,&w)>=2){ap_sa[ap_listed]=a;ap_sp[ap_listed]=pw;ap_ss[ap_listed]=sp;ap_sw[ap_listed]=w;ap_listed++;}}
      if(ap_listed>0)ap_shots=ap_listed;
      for(q=text;(q=strstr(q,"press "))!=NULL && ap_press_n<32;q+=6){float t=0;char nm[16]={0};if(sscanf(q+6,"%f %15s",&t,nm)==2){unsigned m=!strcmp(nm,"cross")?PAD_CROSS:!strcmp(nm,"circle")?PAD_CIRCLE:!strcmp(nm,"left")?PAD_LEFT:!strcmp(nm,"right")?PAD_RIGHT:!strcmp(nm,"up")?PAD_UP:!strcmp(nm,"down")?PAD_DOWN:0;if(m){ap_press_t[ap_press_n]=t;ap_press_m[ap_press_n]=m;ap_press_done[ap_press_n++]=0;}}}
      if(strstr(text,"unlock"))g.unlocked=game_level_count();   /* every stage open, as in the menu captures */
      q=strstr(text,"scene ");if(q){float t=8;if(sscanf(q+6,"%39s %f",ap_scene,&t)>=1)ap_scene_at=t>0?t:8;}
      if(strstr(text,"trace"))ap_trace=1;   /* print the bird's position every 10 ticks (compare with tests/solver4 on the PC) */
      q=strstr(text,"special");if(q)ap_special=(float)atof(q+7);   /* tap the bird's special this many seconds after each launch */
      if(ap_level>0){ap_on=1;printf("AUTOPLAY file: level %d shots %d wait %.1f\n",ap_level,ap_shots,ap_wait);}}}
    /* The IOP modules (memory card, audsrv), the sound effects and the music are only loaded after the first frame
       (the Rovio logo) is on screen, so the black screen at start is as short as it can be. */
    int late_init=0;
    u32 old_buttons=0;
    int paused=0, previously_connected=0, analog_requested=0,menu=1;menu_state.screen=MENU_MAIN;menu_state.episode=0;menu_state.level=0;    u64 previous_time=GetTimerSystemTime();
    for (;;) {
        u64 now=GetTimerSystemTime();u32 elapsed_seconds,elapsed_us;
        TimerBusClock2USec(now-previous_time,&elapsed_seconds,&elapsed_us);previous_time=now;
        float frame_seconds=(float)elapsed_seconds+(float)elapsed_us/1000000.0f;
        if(frame_seconds>0.1f)frame_seconds=0.1f;
        if(late_init==1){save_mc_init(&g);audio_init();printf("PS2Birds: music %s\n",music_init()?"loaded":"unavailable");previous_time=GetTimerSystemTime();now=previous_time;frame_seconds=0;}
        if(late_init<2)late_init++;
        save_mc_poll();audio_tick();
        if(ap_on){   /* autoplay: open the stage after the boot, settle, fire the shots, report */
            ap_frames++;
            if(ap_stage==0 && ap_frames>=240){
                cutscene_stop();cutscene_time=-1;boot_splash=3;g.unlocked=game_level_count();
                if(game_load_level(&g,ap_level-1)){ui_fx_for_level(&g);menu=0;paused=0;ap_stage=1;ap_t=0;printf("AUTOPLAY start level %d (%s) targets %d birds %d\n",ap_level,game_level_script(ap_level-1),g.pig_alive,g.birds);}
                else{printf("AUTOPLAY FAIL could not load level %d\n",ap_level);printf("AUTOPLAY DONE\n");ap_on=0;}
            }else if(ap_stage==1){
                ap_t+=frame_seconds;
                static const float angles[]={32,40,26,45,36},powers[]={75,78,72,80,76};
                if(ap_special>0 && g.state==FLYING){ap_fly+=frame_seconds;if(ap_fly>=ap_special && game_special_available(&g)){game_special(&g);printf("AUTOPLAY special tapped\n");}}
                if(!ap_listed && g.state==AIMING && ap_shot<ap_shots && ap_t>=ap_wait){g.angle=angles[ap_shot%5];g.power=powers[ap_shot%5];ap_used=0;game_launch(&g);printf("AUTOPLAY shot %d angle %.0f power %.0f\n",ap_shot+1,g.angle,g.power);ap_shot++;ap_t=0;ap_fly=0;}
                else if((g.state==WON || g.state==LOST || (g.state==AIMING && ap_shot>=ap_shots)) && ap_t>=ap_wait){ap_stage=2;ap_t=0;}
            }else if(ap_stage==2){
                ap_t+=frame_seconds;
                if(ap_t>=1.0f){   /* a second on the end screen, then the report; the harness takes its screenshot on the DONE line */
                    printf("AUTOPLAY RESULT level=%d state=%s score=%d targets=%d blocks=%d birds_left=%d shots=%d\n",ap_level,g.state==WON?"WON":g.state==LOST?"LOST":"OPEN",g.score,g.pig_alive,g.block_alive,g.birds,ap_shot);
                    printf("AUTOPLAY DONE\n");ap_on=0;
                }
            }
        }
        /* Music: title_theme in the menus (gamelogic.lua currentMainMenuSong); in a stage, the looped
           ambience of its theme (themes.lua music, gamelogic.lua currentMusic); level_complete once on a win. */
        if(menu){if(music_current()!=MUSIC_TITLE)music_play(MUSIC_TITLE);}
        else if(g.state!=WON){int ambience=game_music_override(&g);if(ambience<0)ambience=game_level_music(g.level);if(music_current()!=ambience){music_play(ambience);printf("PS2Birds: ambience %d %s\n",ambience,music_current()==ambience?"playing":"unavailable");}}
        music_tick();
        struct padButtonStatus status;
        u32 buttons=0;
        int state=pad_open?padGetState(0,0):PAD_STATE_DISCONN;
        int connected=(state==PAD_STATE_STABLE || state==PAD_STATE_FINDCTP1) && padRead(0,0,&status)>0;
        if (connected) {
            buttons=(u16)~status.btns;
            if (!analog_requested && state==PAD_STATE_STABLE) {
                padSetMainMode(0,0,PAD_MMODE_DUALSHOCK,PAD_MMODE_LOCK);
                analog_requested=1;
            }
        } else if (state==PAD_STATE_DISCONN) analog_requested=0;
        /* Ignore held buttons on reconnection; require a fresh press. */
        if (connected && !previously_connected) old_buttons=buttons;
        u32 pressed=buttons & ~old_buttons;
        if(ap_press_n || ap_scene[0]){
            ap_clock+=frame_seconds;
            for(int k=0;k<ap_press_n;k++)if(!ap_press_done[k] && ap_clock>=ap_press_t[k]){ap_press_done[k]=1;pressed|=ap_press_m[k];}
            if(ap_scene[0] && !ap_scene_started && ap_clock>=ap_scene_at){ap_scene_started=1;cutscene_stop();cutscene_time=-1;boot_splash=3;menu=0;if(play_scene(ap_scene))printf("AUTOPLAY scene %s started\n",ap_scene);else printf("AUTOPLAY scene %s MISSING\n",ap_scene);}
        }
        if(menu && menu_state.screen==MENU_MAIN && (pressed&PAD_TRIANGLE))menu_yell_request=1;
        /* Before the menu: the Rovio logo, then the game's loading splash (splashes.lua); X or Start skips one. */
        if(boot_splash==0){boot_splash=1;if(!play_scene("splash_rovio")){boot_splash=2;if(!play_scene("splash_loading"))boot_splash=3;}}
        /* "Next" from the last stage of a world or episode: its opening plays after the closing scene (if any), as when starting from the menu. */
        if(intro_pending && cutscene_time<0 && boot_splash==3){int l=intro_pending-1;intro_pending=0;if(!menu && l==g.level)episode_intro(l,g.highscores);}
        if(cutscene_time>=0){
            cutscene_time+=frame_seconds;
            int over=(pressed&(PAD_CROSS|PAD_START)) || !cutscene_draw(gs,cutscene_time);
            if(over && boot_splash==1){cutscene_stop();cutscene_time=-1;boot_splash=2;if(!play_scene("splash_loading"))boot_splash=3;over=0;if(cutscene_time>=0){old_buttons=buttons;previously_connected=connected;continue;}}
            if(over && boot_splash==2){cutscene_stop();cutscene_time=-1;boot_splash=3;old_buttons=buttons;previously_connected=connected;continue;}
            if(over){cutscene_stop();cutscene_time=-1;music_play(MUSIC_NONE);audio_play(SFX_START);}
            else{gsKit_queue_exec(gs);gsKit_sync_flip(gs);if(cutscene_music_pending){cutscene_music_pending=0;music_play(cutscene_music());}}
            old_buttons=buttons;previously_connected=connected;continue;
        }
        if ((state==PAD_STATE_DISCONN || state==PAD_STATE_ERROR) && previously_connected) paused=1;
        if(pressed & PAD_R3){audio_toggle();music_set_enabled(!strcmp(audio_status(),"SOM LIGADO"));}
        if(pressed & PAD_L1)save_mc_request();
        if(egg_popup>0)egg_popup-=1.0f/60;
        if(!menu && !paused && !(g.golden_egg[g.level>>3]&(1<<(g.level&7))) && egg_hidden_check(&g)){g.golden_egg[g.level>>3]|=(unsigned char)(1<<(g.level&7));egg_popup=3.0f;audio_play(SFX_GOLDEN_EGG);save_mc_request();}
        int egg_taken=0;   /* Triangle opens the chest while the egg is still in it (instead of restarting the stage) */
        if(!menu && !paused && (pressed & PAD_TRIANGLE) && egg_chest_level(&g) && egg_chest_present(&g) && !(g.golden_egg[g.level>>3]&(1<<(g.level&7)))){g.golden_egg[g.level>>3]|=(unsigned char)(1<<(g.level&7));egg_popup=3.0f;audio_play(SFX_GOLDEN_EGG);save_mc_request();egg_taken=1;}
        if(!menu && !paused && (pressed & PAD_L2) && game_use_powerup(&g)){act_seq++;audio_play(SFX_EXPLOSION);}
        if(!menu && !paused && (pressed & PAD_R2) && game_use_homing(&g)){act_seq++;audio_play(SFX_EXPLOSION);}
        if(pressed & PAD_SELECT){menu=!menu;menu_open(&menu_state,g.level);audio_play(menu?SFX_MENU_MOVE:SFX_MENU_BACK);}
        if(menu){
            unsigned keys=((pressed&PAD_UP)?MENU_KEY_UP:0)|((pressed&PAD_DOWN)?MENU_KEY_DOWN:0)|((pressed&PAD_LEFT)?MENU_KEY_LEFT:0)|((pressed&PAD_RIGHT)?MENU_KEY_RIGHT:0)
                |((pressed&PAD_CROSS)?MENU_KEY_OK:0)|((pressed&PAD_CIRCLE)?MENU_KEY_BACK:0)|((pressed&PAD_L2)?MENU_KEY_PREV:0)|((pressed&PAD_R2)?MENU_KEY_NEXT:0);
            if(menu_state.screen==MENU_CREDITS){
                if(pressed&(PAD_CIRCLE|PAD_CROSS)){menu_state.screen=MENU_MAIN;audio_play(SFX_MENU_BACK);}
                old_buttons=buttons;previously_connected=connected;render(&g,connected,paused,menu);continue;
            }
            if(menu_state.screen==MENU_MAIN && news_open){
                /* RovioNewsFeedPopup.lua: BACK/ESCAPE (and the close button) hide it; the tabs are selectPage. */
                if(pressed&(PAD_LEFT|PAD_RIGHT)){news_tab=!news_tab;audio_play(SFX_MENU_MOVE);}
                if(pressed&(PAD_CIRCLE|PAD_CROSS)){news_open=0;menu_gfx_news_show(gs,0);audio_play(SFX_MENU_BACK);}
                old_buttons=buttons;previously_connected=connected;render(&g,connected,paused,menu);continue;
            }
            if(menu_state.screen==MENU_MAIN){
                if(main_choice==1 && (pressed&PAD_RIGHT)){main_choice=4;audio_play(SFX_MENU_MOVE);old_buttons=buttons;previously_connected=connected;render(&g,connected,paused,menu);continue;}
                if(main_choice==4 && (pressed&PAD_LEFT)){main_choice=1;audio_play(SFX_MENU_MOVE);old_buttons=buttons;previously_connected=connected;render(&g,connected,paused,menu);continue;}
                if(main_choice==4 && (pressed&PAD_CROSS)){   /* GOTO_ROVIO_NEWS_FEED -> showRovioNewsFeedPopup */
                    if(menu_gfx_news_show(gs,1)){news_open=1;news_tab=0;news_t=0;audio_play(SFX_MENU_CONFIRM);}
                    old_buttons=buttons;previously_connected=connected;render(&g,connected,paused,menu);continue;
                }
                /* Screen order from the top: PLAY, about, sound, gear (the last three only when open). */
                static const int open_order[4]={0,3,2,1},closed_order[2]={0,1};
                const int *order=options_open?open_order:closed_order;int n=options_open?4:2,at=0;
                for(int i=0;i<n;i++)if(order[i]==(main_choice==4?1:main_choice))at=i;
                if(pressed&PAD_DOWN){main_choice=order[(at+1)%n];audio_play(SFX_MENU_MOVE);}
                if(pressed&PAD_UP){main_choice=order[(at+n-1)%n];audio_play(SFX_MENU_MOVE);}
                if(pressed&PAD_CROSS){
                    if(main_choice==1){options_open=!options_open;audio_play(SFX_MENU_CONFIRM);}
                    else if(main_choice==2){audio_toggle();music_set_enabled(!strcmp(audio_status(),"SOM LIGADO"));audio_play(SFX_MENU_CONFIRM);}
                    else if(main_choice==3){menu_state.screen=MENU_CREDITS;audio_play(SFX_MENU_CONFIRM);}
                    else keys=MENU_KEY_OK;   /* PLAY */
                    if(main_choice){old_buttons=buttons;previously_connected=connected;render(&g,connected,paused,menu);continue;}
                }else if(pressed&PAD_CIRCLE && options_open){options_open=0;if(main_choice>1)main_choice=1;audio_play(SFX_MENU_BACK);old_buttons=buttons;previously_connected=connected;render(&g,connected,paused,menu);continue;}
                else keys&=MENU_KEY_BACK;
            }
            if(shop_open){
                int bi=shop_bird_index(g.shop_bird);
                if(keys&MENU_KEY_UP){shop_row=(shop_row+4)%5;audio_play(SFX_MENU_MOVE);}
                else if(keys&MENU_KEY_DOWN){shop_row=(shop_row+1)%5;audio_play(SFX_MENU_MOVE);}
                else if(keys&MENU_KEY_BACK){shop_open=0;audio_play(SFX_MENU_BACK);}
                else if(keys&(MENU_KEY_LEFT|MENU_KEY_RIGHT|MENU_KEY_OK)){
                    if(shop_row==1 && (keys&(MENU_KEY_LEFT|MENU_KEY_RIGHT))){bi=(bi+((keys&MENU_KEY_RIGHT)?1:2))%3;g.shop_bird=shop_bird_types[bi];g.shop_mask|=SHOP_EXTRA_BIRD;audio_play(SFX_MENU_MOVE);}
                    else if(shop_row<4){g.shop_mask^=shop_row==0?SHOP_DOUBLE:shop_row==1?SHOP_EXTRA_BIRD:shop_row==2?SHOP_HOMING:SHOP_SCOPE;audio_play(SFX_MENU_MOVE);}
                    else if(keys&MENU_KEY_OK){
                        int lv=shop_open-1;shop_open=0;
                        if(game_load_level(&g,lv)){ui_fx_for_level(&g);menu=0;paused=0;audio_play(SFX_MENU_CONFIRM);if(episode_intro(g.level,g.highscores))audio_play(SFX_START);}
                    }
                }
                old_buttons=buttons;previously_connected=connected;render(&g,connected,paused,menu);continue;
            }
            int was=menu_state.screen,result=menu_input(&menu_state,keys,g.unlocked);
            if(result==MENU_MOVED)audio_play(SFX_MENU_MOVE);
            else if(result==MENU_ENTERED)audio_play(SFX_MENU_CONFIRM);
            else if(result==MENU_LOCKED)audio_play(SFX_MENU_BACK);
            else if(result==MENU_LEFT_SCREEN){audio_play(SFX_MENU_BACK);if(was==MENU_MAIN)menu=0;}
            else if(result==MENU_PLAY){shop_open=menu_episode_first(menu_state.episode)+menu_state.level+1;shop_row=4;if(!g.shop_bird)g.shop_bird=BIRD_RED_TYPE;audio_play(SFX_MENU_CONFIRM);}
            old_buttons=buttons;previously_connected=connected;render(&g,connected,paused,menu);continue;
        }
        if(g.state==WON && won_wait>0)won_wait-=frame_seconds;
        else if(g.state==WON){
            /* level_end.lua: star_N as each star appears, score_count while counting, new_highscore with the badge. */
            int stars=level_end_shown_stars(&level_end),badge=level_end_new_highscore(&level_end),counting=level_end_counting(&level_end);
            level_end_update(&level_end,frame_seconds);
            int now=level_end_shown_stars(&level_end);
            if(now>stars)audio_play(now==1?SFX_STAR_1:now==2?SFX_STAR_2:SFX_STAR_3);
            if(counting && level_end_counting(&level_end) && level_end.timer>=level_end.next_count){audio_play(SFX_SCORE_COUNT);level_end.next_count+=0.36f;  /* length of gamescorescreen_score_count_loop */}
            if(!badge && level_end_new_highscore(&level_end))audio_play(SFX_NEW_HIGHSCORE);
        }
        if(paused && connected && !menu){
            /* PausePage navigation: up/down choose, X confirms, O goes back to the game. */
            if(pressed & PAD_UP){pause_choice=(pause_choice+3)%4;audio_play(SFX_MENU_MOVE);}
            if(pressed & PAD_DOWN){pause_choice=(pause_choice+1)%4;audio_play(SFX_MENU_MOVE);}
            int choose=(pressed & PAD_CROSS)?pause_choice:(pressed & PAD_CIRCLE)?0:-1;
            if(choose==0){paused=0;audio_play(SFX_MENU_BACK);}
            else if(choose==1){game_reset(&g);paused=0;audio_play(SFX_START);}
            else if(choose==2){menu=1;paused=0;menu_open(&menu_state,g.level);audio_play(SFX_MENU_BACK);}
            else if(choose==3){audio_toggle();music_set_enabled(!strcmp(audio_status(),"SOM LIGADO"));audio_play(SFX_MENU_CONFIRM);}
            if(choose>=0){old_buttons=buttons;previously_connected=connected;render(&g,connected,paused,menu);continue;}
        }
        if((g.state==WON && won_wait<=0) || g.state==LOST){
            /* The win/lose pop-up works like the menus: the d-pad chooses, X confirms (O: menu). */
            int n=g.state==WON?3:game_checkpoint_available(&g)?3:2;
            if(pressed & (PAD_LEFT|PAD_UP)){end_choice=(end_choice+n-1)%n;audio_play(SFX_MENU_MOVE);}
            if(pressed & (PAD_RIGHT|PAD_DOWN)){end_choice=(end_choice+1)%n;audio_play(SFX_MENU_MOVE);}
            int choose=(pressed & PAD_CROSS)?end_choice:(pressed & PAD_CIRCLE)?0:-1;
            if(choose>=0){
                if(g.state==WON && world_pending){world_complete(world_pending-1,g.highscores);world_pending=0;}
                if(choose==0){menu=1;paused=0;menu_open(&menu_state,g.level);audio_play(SFX_MENU_BACK);}
                else if(choose==1){game_reset(&g);paused=0;audio_play(SFX_START);}
                else if(g.state==LOST){if(game_restart_checkpoint(&g)){paused=0;audio_play(SFX_START);ui_fx_for_level(&g);}}
                else{if(!game_next_level(&g)){menu=1;menu_open(&menu_state,g.level);audio_play(SFX_MENU_BACK);}else{audio_play(SFX_START);intro_pending=g.level+1;}paused=0;}
                old_buttons=buttons;previously_connected=connected;render(&g,connected,paused,menu);continue;
            }
        }
        if (!egg_taken && (pressed & PAD_TRIANGLE) && g.state!=WON && g.state!=LOST) { game_reset(&g); paused=0;audio_play(SFX_START); }
        if (connected && (pressed & PAD_START)){paused=!paused;pause_choice=0;audio_play(SFX_MENU_BACK);}
        if (connected && !paused) {
            float horizontal=0, vertical=0;
            if ((status.mode >> 4)==7) {
                int ax=(int)status.ljoy_h-128, ay=(int)status.ljoy_v-128;
                if (abs(ax)>24) horizontal=(ax>0?ax-24:ax+24)/104.0f;
                if (abs(ay)>24) vertical=-(ay>0?ay-24:ay+24)/104.0f;
            }
            if (buttons & (PAD_UP|PAD_DOWN)) vertical=((buttons&PAD_UP)?1:0)-((buttons&PAD_DOWN)?1:0);
            if (buttons & (PAD_RIGHT|PAD_LEFT)) horizontal=((buttons&PAD_RIGHT)?1:0)-((buttons&PAD_LEFT)?1:0);
            /* Right stick: up zooms in, down zooms out, left/right shift the view. */
            if((status.mode>>4)==7){
                int bx=(int)status.rjoy_h-128,by=(int)status.rjoy_v-128;
                if(abs(by)>24)game_camera_user(&g,powf(1.8f,-((by>0?by-24:by+24)/104.0f)*frame_seconds),0);
                if(abs(bx)>24)game_camera_user(&g,1.0f,-((bx>0?bx-24:bx+24)/104.0f)*320.0f*frame_seconds);
            }
            float precision=(buttons&PAD_SQUARE)?0.25f:1.0f;
            if(g.state==AIMING && (horizontal!=0 || vertical!=0))audio_play(SFX_STRETCH);
            game_aim(&g,vertical*29.97f*precision*frame_seconds,horizontal*89.91f*precision*frame_seconds);
            if (pressed & PAD_CROSS) {
                if(g.state==AIMING){int type=game_queue_type(&g,0);game_launch(&g);audio_play(
                    type==BIRD_GREEN_TYPE?SFX_LAUNCH_BOOMERANG:type==BIRD_BIG_TYPE?SFX_LAUNCH_BIG:type==BIRD_PINK_TYPE?SFX_LAUNCH_PINK:
                    type==BIRD_WHITE_TYPE?SFX_LAUNCH_WHITE:(type==BIRD_BLACK_TYPE||type==BIRD_SHOCK_TYPE)?SFX_LAUNCH_BLACK:type==BIRD_BLUE_TYPE?SFX_LAUNCH_BLUE:type==BIRD_YELLOW_TYPE?SFX_LAUNCH_YELLOW:SFX_LAUNCH_RED);}
                else if(game_special(&g)){GameBird active;if(game_get_projectile(&g,0,&active)){if(active.type==BIRD_BLUE_TYPE)audio_play(SFX_SPLIT);else if(active.type==BIRD_YELLOW_TYPE)audio_play(SFX_BOOST);else if(active.type==BIRD_WHITE_TYPE)audio_play(SFX_DROP_EGG);
                    else if(active.type==BIRD_PINK_TYPE)audio_play(SFX_SPECIAL_PINK);
                    else if(active.type==BIRD_GREEN_TYPE)audio_play(SFX_SPECIAL_BOOMERANG);
                    else if(active.type==BIRD_BIG_TYPE)audio_play(SFX_SPECIAL_BIG);
                    else if(active.type==BIRD_PUFFER_TYPE)audio_play(SFX_SPECIAL_GLOBE);
                }}
                printf("PS2Birds: launch state=%d angle=%.1f power=%.1f birds=%d\n",g.state,g.angle,g.power,g.birds);
            }
            GameState before=g.state;int old_record=g.highscores[g.level];
            if(ap_on && ap_listed && ap_stage==1){   /* scripted shots: whole 1/120 s ticks, the special tapped between them (as tests/solver4 does) */
                int ticks=(int)(frame_seconds*120.0f+0.5f);if(ticks<1)ticks=1;
                for(int k=0;k<ticks;k++){
                    if(g.state==AIMING && ap_shot<ap_shots && ap_aim_ticks>=(ap_shot?0:240)+(int)(ap_sw[ap_shot]*120.0f+0.5f)){
                        g.angle=ap_sa[ap_shot];g.power=ap_sp[ap_shot];ap_used=0;game_launch(&g);
                        printf("AUTOPLAY shot %d angle %.0f power %.0f\n",ap_shot+1,g.angle,g.power);ap_shot++;ap_t=0;ap_aim_ticks=0;
                    }
                    if(g.state==FLYING && ap_shot>0 && ap_ss[ap_shot-1]>=0 && !ap_used && g.flight_time>=ap_ss[ap_shot-1]){ap_used=game_special(&g)!=0;if(ap_used)printf("AUTOPLAY special tapped\n");}
                    game_update(&g,1.0f/120);if(g.state==AIMING)ap_aim_ticks++;
                    if(ap_trace && g.state==FLYING && (++ap_tick%10)==0){GameBird gb;if(game_get_projectile(&g,0,&gb))printf("TRACE %d %.4f %.4f %.4f %.4f\n",ap_tick,gb.x,gb.y,gb.vx,gb.vy);}
                }
                game_camera(&g,frame_seconds);
            }else{game_update(&g,frame_seconds);game_camera(&g,frame_seconds);}
            {   /* each bird's own collision sound (`sounds.collision` of the bird in birds.lua) on its first touch */
                static int was_collided;GameBird hit;
                if(game_get_projectile(&g,0,&hit)){
                    if(hit.collided && !was_collided){
                        int id=hit.type==BIRD_PINK_TYPE?SFX_HIT_PINK:hit.type==BIRD_PUFFER_TYPE?SFX_HIT_GLOBE:hit.type==BIRD_BLUE_TYPE?SFX_HIT_BLUE:hit.type==BIRD_YELLOW_TYPE?SFX_HIT_YELLOW:(hit.type==BIRD_BLACK_TYPE||hit.type==BIRD_SHOCK_TYPE)?SFX_HIT_BLACK:hit.type==BIRD_WHITE_TYPE?SFX_HIT_WHITE:SFX_HIT_RED;
                        audio_play(id);
                    }
                    was_collided=hit.collided;
                }else was_collided=0;
            }
            {   /* a pig oinks (a monkey chatters, in the Rio) now and then while the stage waits for the next shot (the original plays them on the goals' idle timer) */
                static float oink_timer=4.0f;static unsigned oink_seed=777;
#define SFX_IDLE SFX_OINK
                if(g.state==AIMING && g.pig_alive>0){
                    oink_timer-=frame_seconds;
                    if(oink_timer<=0){oink_seed=oink_seed*1664525u+1013904223u;audio_play(SFX_IDLE);oink_timer=6.0f+(float)((oink_seed>>16)%7);}
                }
            }
            if(before==FLYING && g.state==AIMING)audio_play(SFX_NEXT_BIRD);   /* the next bird of the queue takes its place on the slingshot */
            if(g.events&GAME_EVENT_CANNON)audio_play(SFX_CANNON);
            if(g.events&GAME_EVENT_ELECTRO)audio_play(SFX_ELECTRO);
            if(g.events&GAME_EVENT_EXPLOSION)audio_play(SFX_EXPLOSION);
            if(g.events&GAME_EVENT_PIG)audio_play(SFX_PIG);
            if(g.events&GAME_EVENT_CAKE)audio_play(SFX_CAKE);   /* cakes, palm leaves and metal pipes: the original's own breaking sounds */
            else if(g.events&GAME_EVENT_PALM)audio_play(SFX_PALM);
            else if(g.events&GAME_EVENT_PIPE)audio_play(SFX_PIPE);
            else if(g.events&GAME_EVENT_BONE)audio_play(SFX_BONE);   /* the Dino bones, vials and stalaktites have their own breaking sounds */
            else if(g.events&GAME_EVENT_VIAL)audio_play(SFX_VIAL);
            else if(g.events&GAME_EVENT_STALAKTITE)audio_play(SFX_STALAKTITE);
            else
            if(g.events&GAME_EVENT_GLASS)audio_play(SFX_GLASS);
            else if(g.events&GAME_EVENT_STONE)audio_play(SFX_STONE);
            else if(g.events&(GAME_EVENT_WOOD|GAME_EVENT_EXTRA))audio_play(SFX_WOOD);
            if(!(g.events&(GAME_EVENT_PIG|GAME_EVENT_WOOD|GAME_EVENT_GLASS|GAME_EVENT_STONE|GAME_EVENT_EXTRA|GAME_EVENT_EXPLOSION|GAME_EVENT_BONE|GAME_EVENT_VIAL|GAME_EVENT_STALAKTITE|GAME_EVENT_MONKEY|GAME_EVENT_METAL|GAME_EVENT_CAKE|GAME_EVENT_PALM|GAME_EVENT_PIPE))){   /* a hard impact that broke nothing: the material's collision sound */
                if(g.events&GAME_EVENT_DMG_PIG)audio_play(SFX_DMG_PIG);   /* the pigs' own sounds come before the materials' (Classic) */
                else if(g.events&GAME_EVENT_HIT_PIG)audio_play(SFX_HIT_PIG);
                else if(g.events&GAME_EVENT_DMG_BONE)audio_play(SFX_DMG_BONE);
                else if(g.events&GAME_EVENT_HIT_BONE)audio_play(SFX_HIT_BONE);
                else
                if(g.events&GAME_EVENT_DMG_STONE)audio_play(SFX_DMG_STONE);
                else if(g.events&GAME_EVENT_DMG_GLASS)audio_play(SFX_DMG_GLASS);
                else if(g.events&GAME_EVENT_DMG_WOOD)audio_play(SFX_DMG_WOOD);
                else if(g.events&GAME_EVENT_HIT_STONE)audio_play(SFX_HIT_STONE);
                else if(g.events&GAME_EVENT_HIT_GLASS)audio_play(SFX_HIT_GLASS);
                else if(g.events&GAME_EVENT_HIT_WOOD)audio_play(SFX_HIT_WOOD);
            }
            if(before!=g.state && g.state==WON){music_play(MUSIC_LEVEL_COMPLETE);for(int b=0;b<g.birds;b++){game_add_popup(&g,49+b*24,g.ground_y-15,10000,POPUP_BIRD,game_queue_type(&g,b));g.popups[(g.popup_next+GAME_POPUPS-1)%GAME_POPUPS].time=-0.5f*b;}
                if(old_record<=0){world_pending=g.level+1;}
                end_choice=2;   /* the cursor starts on next */
                won_wait=1.0f+0.5f*g.birds;level_end_start(&level_end,g.score,old_record,game_level_stars(g.level,g.score),game_level_silver(g.level));save_mc_request();audio_play(SFX_WIN);}
            if(before!=g.state && g.state==LOST){audio_play(SFX_LOSE);end_choice=1;}   /* the cursor starts on restart */
            if (before!=g.state) printf("PS2Birds: state=%d score=%d\n",g.state,g.score);
        }
        old_buttons=buttons;
        previously_connected=connected;
        render(&g,connected,paused,menu);
    }
}
