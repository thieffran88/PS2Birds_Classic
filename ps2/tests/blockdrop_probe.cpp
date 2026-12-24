// Host probe: drop the heaviest non-static block of a stage on a pig from a height after a missed launch; report the pig's health.
#include "../src/game.cpp"
#include <cstdio>
#include <cstdlib>
int main(int argc,char **argv){
    int level=atoi(argv[1]);float h=argc>2?(float)atof(argv[2]):8;
    Game g;game_init(&g);g.unlocked=game_level_count();game_load_level(&g,level);
    for(int t=0;t<240;t++)game_update(&g,1.f/120);
    g.angle=60;g.power=30;game_launch(&g);for(int t=0;t<120;t++)game_update(&g,1.f/120);
    Physics *p=static_cast<Physics*>(g.physics);int pig=-1,blk=-1;float best=0;
    for(int i=0;i<p->level->count;i++){if(!p->bodies[i])continue;int k=p->level->objects[i].kind;
        if(k==4&&pig<0)pig=i;if((k==1||k==5)&&p->bodies[i]->GetType()==b2_dynamicBody&&p->bodies[i]->GetMass()>best){best=p->bodies[i]->GetMass();blk=i;}}
    if(pig<0||blk<0){puts("no pig/block");return 1;}
    b2Vec2 pp=p->bodies[pig]->GetPosition();float hp0=p->health[pig];
    p->bodies[blk]->SetTransform(b2Vec2(pp.x,pp.y-h),0);p->bodies[blk]->SetAwake(true);p->bodies[blk]->SetLinearVelocity(b2Vec2(0,0));p->bodies[blk]->SetAngularVelocity(0);
    float minhp=hp0;for(int t=0;t<600;t++){game_update(&g,1.f/120);if(p->bodies[pig])minhp=fminf(minhp,p->health[pig]);else{minhp=-1;break;}}
    printf("level %d: %s (mass %.1f) dropped %.0f units on pig: health %.1f -> %.1f%s\n",level,p->level->objects[blk].definition,best,h,hp0,minhp,minhp<0?" DEAD":"");return 0;}
