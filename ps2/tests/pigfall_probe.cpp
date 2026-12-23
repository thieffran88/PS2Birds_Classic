// Host probe: drop a pig from a height after a (missed) launch and report the damage it takes; and a heavy block dropped on a pig.
#include "../src/game.cpp"
#include <cstdio>
#include <cstdlib>
int main(int argc,char **argv){
    int level=argc>1?atoi(argv[1]):0;float h=argc>2?(float)atof(argv[2]):12;
    Game g;game_init(&g);g.unlocked=game_level_count();game_load_level(&g,level);
    for(int t=0;t<240;t++)game_update(&g,1.f/120);
    g.angle=60;g.power=30;game_launch(&g);for(int t=0;t<120;t++)game_update(&g,1.f/120);
    Physics *p=static_cast<Physics*>(g.physics);int pig=-1;
    for(int i=0;i<p->level->count;i++)if(p->level->objects[i].kind==4 && p->bodies[i]){pig=i;break;}
    if(pig<0){puts("no pig");return 1;}
    b2Body *b=p->bodies[pig];float hp0=p->health[pig];b2Vec2 at=b->GetPosition();
    b->SetTransform(b2Vec2(at.x,at.y-h),0);b->SetAwake(true);b->SetLinearVelocity(b2Vec2(0,0));
    float minhp=hp0;
    for(int t=0;t<600;t++){game_update(&g,1.f/120);if(p->bodies[pig])minhp=fminf(minhp,p->health[pig]);else{minhp=-1;break;}}
    printf("level %d pig %s dropped %.0f units: health %.1f -> %.1f%s (alive pigs %d)\n",level,p->level->objects[pig].definition,h,hp0,minhp,minhp<0?" DEAD":"",g.pig_alive);return 0;}
