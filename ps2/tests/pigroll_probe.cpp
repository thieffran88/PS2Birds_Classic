// Host probe: after a shot, how far do surviving pigs roll/slide from where they started (world units), and does any leave the screen?
#include "../src/game.cpp"
#include <cstdio>
#include <cstdlib>
#include <cfenv>
int main(int argc,char **argv){if(getenv("ZERO"))fesetround(FE_TOWARDZERO);
    int first=atoi(argv[1]),last=atoi(argv[2]);float worst_all=0;int off=0;
    for(int level=first;level<=last;level++){
        Game g;game_init(&g);g.unlocked=game_level_count();if(!game_load_level(&g,level))continue;
        for(int t=0;t<240;t++)game_update(&g,1.f/120);
        Physics *p=static_cast<Physics*>(g.physics);float x0[MAX_LEVEL_OBJECTS];
        for(int i=0;i<p->level->count;i++)if(p->bodies[i])x0[i]=p->bodies[i]->GetPosition().x;
        g.angle=25;g.power=80;game_launch(&g);
        for(int t=0;t<3600;t++)game_update(&g,1.f/120);
        float worst=0;
        for(int i=0;i<p->level->count;i++)if(p->level->objects[i].kind==4 && p->bodies[i]){float d=fabsf(p->bodies[i]->GetPosition().x-x0[i]);if(d>worst)worst=d;}
        if(worst>25){printf("level %d: a pig moved %.1f units\n",level,worst);off++;}
        if(worst>worst_all)worst_all=worst;
    }
    printf("levels %d..%d: %d with a pig moving >25 units, worst %.1f\n",first,last,off,worst_all);return 0;}
