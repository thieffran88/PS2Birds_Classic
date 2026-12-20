// Host probe (not in make test): lets a stage settle with no shot, under round-to-nearest (PC) or round-toward-zero (the EE FPU), and prints
// how far the pieces drifted and how many pigs died. usage: settle_one LEVEL [zero|near] [seconds]
#include "game.h"
#include <cfenv>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
int main(int argc,char **argv){
    int level=atoi(argv[1]);bool zero=argc>2 && !strcmp(argv[2],"zero");float secs=argc>3?(float)atof(argv[3]):10;
    fesetround(zero?FE_TOWARDZERO:FE_TONEAREST);
    static Game g;game_init(&g);g.unlocked=game_level_count();if(!game_load_level(&g,level)){puts("load failed");return 1;}
    int n=game_object_count(&g);static float x0[MAX_LEVEL_OBJECTS],y0[MAX_LEVEL_OBJECTS];
    for(int k=0;k<n;k++){GameObject o;game_get_object(&g,k,&o);x0[k]=o.x;y0[k]=o.y;}
    int pigs0=g.pig_alive,blocks0=g.block_alive;
    for(int i=0;i<(int)(secs*120);i++)game_update(&g,1.f/120);
    float worst=0;int moved=0,wi=-1;
    for(int k=0;k<n;k++){GameObject o;game_get_object(&g,k,&o);if(o.kind==3)continue;float d=o.alive?std::hypot(o.x-x0[k],o.y-y0[k]):999;if(d>2)moved++;if(d>worst){worst=d;wi=k;}}
    printf("level %d %s: pigs %d->%d blocks %d->%d score %d, pieces moved>2px %d, worst drift %.1f (object %d)\n",level,zero?"ZERO":"NEAR",pigs0,g.pig_alive,blocks0,g.block_alive,g.score,moved,worst,wi);
    return 0;}
