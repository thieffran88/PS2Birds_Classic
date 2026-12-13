#include "ui.h"
#include <gsInline.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <malloc.h>
#include <math.h>
#include <kernel.h>
#include <dmaKit.h>

static char path[256]="UI.BIN";
static GSTEXTURE page,fxtex;static int ready,fx_ok,fx_loaded=-2,fx_packs;static unsigned short rects[UI_TOTAL][4];
static unsigned char *fx_data;static unsigned fx_first[10],fx_count[10],fx_zoom[10],fx_off;   /* UI_FX.BIN in memory: per pack first id, count, zoom*256 */
static unsigned fxclut[256] __attribute__((aligned(64)));
static char fx_path[256]="UI_FX.BIN";
static unsigned clut[256] __attribute__((aligned(64)));
static unsigned rd32(const unsigned char *p){return p[0]|(p[1]<<8)|(p[2]<<16)|((unsigned)p[3]<<24);}
void ui_set_data_path(const char *p){if(p){strncpy(path,p,sizeof(path)-1);path[sizeof(path)-1]=0;
    strncpy(fx_path,p,sizeof(fx_path)-1);fx_path[sizeof(fx_path)-1]=0;char *s=strrchr(fx_path,'/');if(!s)s=strrchr(fx_path,':');
    if(s)strcpy(s+1,"UI_FX.BIN");else strcpy(fx_path,"UI_FX.BIN");}}
int ui_ready(void){return ready;}
int ui_init(GSGLOBAL *gs){
    /* UI.BIN: "PBUI", version 2, count, width 128, height 1024, (x,y,w,h) u16 per sprite, padding to
       64, 256 CT32 palette entries (CSM1 order), then the 8-bit indices. Same 128 KiB as the former
       CT16 page; the palette takes the 8 KiB VRAM block that was left. */
    int fd=open(path,O_RDONLY);if(fd<0)return 0;
    long n=(long)lseek(fd,0,SEEK_END);lseek(fd,0,SEEK_SET);
    unsigned char *data=n>16 && n<=200000?(unsigned char*)memalign(64,(size_t)n):0;
    long done=0;while(data && done<n){int r=(int)read(fd,data+done,(size_t)(n-done));if(r<=0)break;done+=r;}
    close(fd);
    unsigned w=data && done==n?rd32(data+12):0,h=data && done==n?rd32(data+16):0,head=(20+8*UI_COUNT+63)/64*64;
    int ok=data && done==n && !memcmp(data,"PBUI",4) && rd32(data+4)==2 && rd32(data+8)==UI_COUNT && w==128 && h==1024 && (unsigned long)n==head+1024+w*h;
    for(int i=0;ok && i<UI_COUNT;i++)for(int k=0;k<4;k++)rects[i][k]=(unsigned short)(data[20+8*i+2*k]|(data[21+8*i+2*k]<<8));
    if(ok){
        memcpy(clut,data+head,1024);
        memset(&page,0,sizeof(page));page.Width=w;page.Height=h;page.PSM=GS_PSM_T8;page.ClutPSM=GS_PSM_CT32;page.TBW=w/64;page.Filter=GS_FILTER_LINEAR;
        page.Vram=gsKit_vram_alloc(gs,gsKit_texture_size(w,h,GS_PSM_T8),GSKIT_ALLOC_USERBUFFER);
        page.VramClut=page.Vram!=GSKIT_ALLOC_ERROR?gsKit_vram_alloc(gs,gsKit_texture_size(16,16,GS_PSM_CT32),GSKIT_ALLOC_USERBUFFER):GSKIT_ALLOC_ERROR;
        ok=page.Vram!=GSKIT_ALLOC_ERROR && page.VramClut!=GSKIT_ALLOC_ERROR;
    }
    if(ok){
        /* Sent by hand, 128 rows at a time (two 8 KiB PSMT8 pages of 128 x 64, one after the other),
           then the palette as a 16 x 16 CT32 image; each transfer finishes before the next. The page
           is one GS page wide so the rows of the transfer and of the texture use the same layout. */
        unsigned char *pixels=data+head+1024;FlushCache(0);
        for(int band=0;band<7;band++){
            gsKit_texture_send((u32*)(pixels+band*128*128),128,128,page.Vram+band*2*8192,GS_PSM_T8,2,GS_CLUT_TEXTURE);
            dmaKit_wait_fast();
        }
        gsKit_texture_send((u32*)(pixels+7*128*128),128,64,page.Vram+7*2*8192,GS_PSM_T8,2,GS_CLUT_TEXTURE);dmaKit_wait_fast();
        gsKit_texture_send(clut,16,16,page.VramClut,GS_PSM_CT32,1,GS_CLUT_PALLETE);dmaKit_wait_fast();
        page.Clut=clut;
    }
    free(data);page.Mem=0;ready=ok;
    if(ok){   /* the effect region (one 128 x 128 pack + palette) is reserved now, before the fonts, and filled per level by ui_fx_select */
        memset(&fxtex,0,sizeof(fxtex));fxtex.Width=128;fxtex.Height=128;fxtex.PSM=GS_PSM_T8;fxtex.ClutPSM=GS_PSM_CT32;fxtex.TBW=2;fxtex.Filter=GS_FILTER_LINEAR;
        fxtex.Vram=gsKit_vram_alloc(gs,gsKit_texture_size(128,128,GS_PSM_T8),GSKIT_ALLOC_USERBUFFER);
        fxtex.VramClut=fxtex.Vram!=GSKIT_ALLOC_ERROR?gsKit_vram_alloc(gs,gsKit_texture_size(16,16,GS_PSM_CT32),GSKIT_ALLOC_USERBUFFER):GSKIT_ALLOC_ERROR;
        int fd2=fxtex.VramClut!=GSKIT_ALLOC_ERROR?open(fx_path,O_RDONLY):-1;
        if(fd2>=0){
            long m=(long)lseek(fd2,0,SEEK_END);lseek(fd2,0,SEEK_SET);
            fx_data=m>32 && m<=200000?(unsigned char*)memalign(64,(size_t)m):0;
            long got=0;while(fx_data && got<m){int r=(int)read(fd2,fx_data+got,(size_t)(m-got));if(r<=0)break;got+=r;}
            close(fd2);
            unsigned np=fx_data && got==m?rd32(fx_data+8):0,ns=fx_data && got==m?rd32(fx_data+12):0;
            unsigned hd=(16+8*np+8*ns+63)/64*64;
            if(fx_data && got==m && !memcmp(fx_data,"PBFX",4) && rd32(fx_data+4)==1 && np>=1 && np<=10 && ns==UI_TOTAL-UI_COUNT && (unsigned long)m==hd+np*(1024+128*128)){
                for(unsigned p=0;p<np;p++){fx_first[p]=rd32(fx_data+16+8*p)|0;fx_count[p]=(fx_first[p]>>16)&0xFFFF;fx_zoom[p]=(unsigned)(fx_data[16+8*p+4]|(fx_data[16+8*p+5]<<8));fx_first[p]&=0xFFFF;}
                for(unsigned i=0;i<ns;i++)for(int k=0;k<4;k++)rects[UI_COUNT+i][k]=(unsigned short)(fx_data[16+8*np+8*i+2*k]|(fx_data[17+8*np+8*i+2*k]<<8));
                fx_packs=(int)np;fx_off=hd;fx_ok=1;
            }else{free(fx_data);fx_data=0;}
        }
    }
    return ok;
}
void ui_fx_select(int pack){
    if(!fx_ok || pack==fx_loaded)return;
    fx_loaded=-1;if(pack<0 || pack>=fx_packs)return;
    unsigned char *p=fx_data+fx_off+(size_t)pack*(1024+128*128);
    memcpy(fxclut,p,1024);FlushCache(0);
    gsKit_texture_send((u32*)(p+1024),128,128,fxtex.Vram,GS_PSM_T8,2,GS_CLUT_TEXTURE);dmaKit_wait_fast();
    gsKit_texture_send(fxclut,16,16,fxtex.VramClut,GS_PSM_CT32,1,GS_CLUT_PALLETE);dmaKit_wait_fast();
    fxtex.Clut=fxclut;fx_loaded=pack;
}
/* The texture and zoom (to the design size) of an id: core ids use the main page, effect ids the loaded pack, or none. */
static GSTEXTURE *tex_of(int id,float *zoom){
    *zoom=1.0f;if(id<UI_COUNT)return &page;
    if(fx_loaded<0 || id<(int)fx_first[fx_loaded] || id>=(int)(fx_first[fx_loaded]+fx_count[fx_loaded]))return 0;
    *zoom=fx_zoom[fx_loaded]/256.0f;return &fxtex;
}
static void alpha_test(GSGLOBAL *gs,int on){
    /* Drops transparent texels before blending (the 16-bit frame buffer is dithered). */
    u64 *p=(u64*)gsKit_heap_alloc(gs,1,16,GIF_AD);
    *p++=GIF_TAG_AD(1);*p++=GIF_AD;*p++=on?GS_SETREG_TEST(1,6,0x08,0,0,0,1,1):GS_SETREG_TEST(0,0,0,0,0,0,1,1);*p++=GS_TEST_1;
}
void ui_draw(GSGLOBAL *gs,int id,float x,float y,float scale,unsigned int rgba){
    float z;GSTEXTURE *t=ready && id>=0 && id<UI_TOTAL?tex_of(id,&z):0;if(!t)return;
    float w=rects[id][2]*scale*z,h=rects[id][3]*scale*z;
    alpha_test(gs,1);
    gsKit_prim_sprite_texture(gs,t,x-w/2,y-h/2,rects[id][0],rects[id][1],x+w/2,y+h/2,rects[id][0]+rects[id][2],rects[id][1]+rects[id][3],3,rgba);
    alpha_test(gs,0);
}
float ui_width(int id){float z;return ready && id>=0 && id<UI_TOTAL && tex_of(id,&z)?(float)rects[id][2]*z:0;}
void ui_draw_rotated(GSGLOBAL *gs,int id,float x,float y,float scale,float angle,unsigned int rgba){
    float z;GSTEXTURE *t=ready && id>=0 && id<UI_TOTAL?tex_of(id,&z):0;if(!t)return;
    float hw=rects[id][2]*scale*z/2,hh=rects[id][3]*scale*z/2,cs=cosf(angle),sn=sinf(angle);
    float u0=rects[id][0],v0=rects[id][1],u1=u0+rects[id][2],v1=v0+rects[id][3];
    float cx[4]={-hw,hw,hw,-hw},cy[4]={-hh,-hh,hh,hh},cu[4]={u0,u1,u1,u0},cv[4]={v0,v0,v1,v1};
    GSPRIMUVPOINT vtx[6] __attribute__((aligned(16)));static const int order[6]={0,1,2,0,2,3};
    for(int i=0;i<6;i++){int k=order[i];
        vtx[i].rgbaq=rgba_to_RGBAQ(rgba,0);vtx[i].uv=vertex_to_UV(t,cu[k],cv[k]);
        vtx[i].xyz2=vertex_to_XYZ2(gs,x+cx[k]*cs-cy[k]*sn,y+cx[k]*sn+cy[k]*cs,3);}
    alpha_test(gs,1);gsKit_prim_list_triangle_goraud_texture_uv_3d(gs,t,6,vtx);alpha_test(gs,0);
}
