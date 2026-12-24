// Regression: physics -> collision -> damage chain for pigs. A pig that falls from a height, or is hit by a heavy block
// falling on it, must lose health or die (even though no bird touched it); a pig left alone must not lose any.
#include "../src/game.cpp"
#include <cassert>
#include <cstdio>
static Physics *prepare(Game &g,int level){
    game_init(&g);g.unlocked=game_level_count();assert(game_load_level(&g,level));
    for(int t=0;t<240;t++)game_update(&g,1.f/120);
    g.angle=60;g.power=30;game_launch(&g);for(int t=0;t<120;t++)game_update(&g,1.f/120);
    return static_cast<Physics*>(g.physics);
}
static int first_pig(Physics *p){for(int i=0;i<p->level->count;i++)if(p->level->objects[i].kind==4 && p->bodies[i])return i;return -1;}
static float run(Game &g,Physics *p,int pig){float lo=p->health[pig];for(int t=0;t<600;t++){game_update(&g,1.f/120);if(!p->bodies[pig])return -1;lo=fminf(lo,p->health[pig]);}return lo;}
int main(){
    const int levels[]={0,22,46};
    for(int level:levels){
        {Game g;Physics *p=prepare(g,level);int pig=first_pig(p);assert(pig>=0);float hp=p->health[pig];
         assert(run(g,p,pig)>=hp);}                                   // left alone: no damage
        {Game g;Physics *p=prepare(g,level);int pig=first_pig(p);float hp=p->health[pig];b2Vec2 at=p->bodies[pig]->GetPosition();
         p->bodies[pig]->SetTransform(b2Vec2(at.x,at.y-12),0);p->bodies[pig]->SetAwake(true);
         assert(run(g,p,pig)<hp);}                                    // 12 units fall hurts
        {Game g;Physics *p=prepare(g,level);int pig=first_pig(p),blk=-1;float best=0;
         for(int i=0;i<p->level->count;i++)if(p->bodies[i] && (p->level->objects[i].kind==1||p->level->objects[i].kind==5) && p->bodies[i]->GetType()==b2_dynamicBody && p->bodies[i]->GetMass()>best){best=p->bodies[i]->GetMass();blk=i;}
         assert(blk>=0);float hp=p->health[pig];b2Vec2 at=p->bodies[pig]->GetPosition();
         p->bodies[blk]->SetTransform(b2Vec2(at.x,at.y-6),0);p->bodies[blk]->SetAwake(true);p->bodies[blk]->SetLinearVelocity(b2Vec2(0,0));
         assert(run(g,p,pig)<hp);}                                    // heavy block on the head hurts
    }
    puts("Pig damage OK: left alone no damage, a 12-unit fall and a falling heavy block hurt the pig on 3 stages without any bird contact.");
}
