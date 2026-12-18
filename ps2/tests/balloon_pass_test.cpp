#include "game.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
/* Danger Above 6-15 (LevelP3_231): the balloons (staticFragile) must pop and let the bird go on through, as on the Android game; with a solid contact the bird
   bounced off them like off wood. A shot that pops a balloon must keep most of its speed and its direction. */
static void update(Game *g,int frames){for(int i=0;i<frames;i++)game_update(g,1.f/120);}
static int alive_balloons(Game *g){int n=0;for(int k=0;k<game_object_count(g);k++){GameObject o;game_get_object(g,k,&o);if(o.kind==OBJECT_KIND_FRAGILE && o.alive)n++;}return n;}
int main(){
 int level=-1;for(int i=0;i<game_level_count();i++)if(!strcmp(game_level_script(i),"LevelP3_231"))level=i;
 assert(level>=0);Game g;game_init(&g);g.unlocked=game_level_count();
 int passes=0,bounces=0;
 for(int angle=0;angle<=70;angle+=5)for(int power=40;power<=100;power+=10){
  assert(game_load_level(&g,level));update(&g,240);int before=alive_balloons(&g);g.angle=(float)angle;g.power=(float)power;game_launch(&g);
  GameBird prev;bool have=false;
  for(int i=0;i<1320 && g.state==FLYING;i++){
   update(&g,1);GameBird b;if(!game_get_projectile(&g,0,&b))break;
   if(have && alive_balloons(&g)<before){   /* a balloon popped in this step: the bird must not have been turned back */
    float s0=std::hypot(prev.vx,prev.vy),s1=std::hypot(b.vx,b.vy);
    if(s0>1 && s1>=0.6f*s0 && (b.vx*prev.vx>0))passes++;else bounces++;
    break;}
   prev=b;have=true;if(b.collided && alive_balloons(&g)==before)break;   /* hit something else first */
  }
 }
 printf("balloon_pass_test: %d shots went through a balloon, %d bounced\n",passes,bounces);
 assert(passes>0 && bounces==0);
 puts("balloon_pass_test OK");return 0;}
