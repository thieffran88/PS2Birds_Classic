#include "game.h"
#include <cassert>
#include <cmath>
#include <cstdio>
/* Rio RocketBird: before the tap a small vertical force carries it; the tap lights the rocket (a dash at ROCKET_SPEED for 1.6 s); it explodes on hitting the
   block (radius 8, force 10500) and the bird is gone. */
static void update(Game *g,int count){for(int i=0;i<count;i++)game_update(g,1.f/120);}
static GameObject object(Game *g,int i){GameObject o;assert(game_get_object(g,i,&o));return o;}
int main(){
 Game g;game_init(&g);assert(game_object_count(&g)==3);
 update(&g,600);float block0=object(&g,0).x;
 g.angle=8;g.power=75;game_launch(&g);
 assert(game_queue_type(&g,0)==BIRD_ROCKET_TYPE || g.state==FLYING);
 update(&g,30);
 assert(game_special_available(&g));
 assert(game_special(&g));
 assert(!game_special_available(&g));   // once only
 update(&g,6);
 GameBird b;assert(game_get_projectile(&g,0,&b));
 float speed=sqrtf(b.vx*b.vx+b.vy*b.vy)/g.view_scale;
 assert(fabsf(speed-ROCKET_SPEED)<5.0f);   // the dash
 bool exploded=false;
 for(int t=0;t<600 && !exploded;t++){update(&g,1);if(g.events&GAME_EVENT_EXPLOSION)exploded=true;}
 assert(exploded);                         // on the block or when the time ends
 assert(game_projectile_count(&g)==0);     // the rocket is spent
 update(&g,120);
 assert(fabsf(object(&g,0).x-block0)>0.3f);   // the blast shoved the block
 printf("Rocket OK: dash at %.0f, explosion, bird spent, block moved %.1f.\n",speed,object(&g,0).x-block0);
 return 0;
}
