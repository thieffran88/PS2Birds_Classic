// With the stage asleep, a piece whose support is destroyed must wake and fall: after a shot and a long wait no live dynamic piece
// may sit asleep in mid-air, i.e. asleep with no contact at all (nothing under it). Includes game.cpp to reach the bodies.
#include "../src/game.cpp"
#include <cassert>
#include <cstdio>
#include <cstdlib>
int main(int argc,char **argv){
    int first=argc>1?atoi(argv[1]):0,last=argc>2?atoi(argv[2]):first,bad=0;
    for(int level=first;level<=last;level++){
        Game g;game_init(&g);g.unlocked=game_level_count();if(!game_load_level(&g,level))continue;
        g.angle=0;g.power=90;game_launch(&g);
        for(int t=0;t<2400;t++)game_update(&g,1.f/120);
        Physics *p=static_cast<Physics*>(g.physics);int floating=0;
        for(b2Body *b=p->world.GetBodyList();b;b=b->GetNext())
            if(b->GetType()==b2_dynamicBody && !b->IsAwake() && b!=p->bird && b->GetContactList()==NULL && b->GetJointList()==NULL){
                uintptr_t id=b->GetUserData().pointer;if(id>0 && id<=(uintptr_t)p->level->count && b->GetPosition().y<p->level->ground_y-3){floating++;if(getenv("V")){const CampaignObject &o=p->level->objects[id-1];printf("  #%d %s kind %d start %.1f,%.1f now %.1f,%.1f\n",(int)id-1,o.definition,o.kind,o.x/g.view_scale,o.y/g.view_scale,b->GetPosition().x,b->GetPosition().y);for(int k=0;k<p->level->count;k++){b2Body *q=p->bodies[k];if(q&&q!=b&&(q->GetPosition()-b->GetPosition()).Length()<4)printf("     near %s awake=%d type=%d at %.1f,%.1f\n",p->level->objects[k].definition,q->IsAwake(),(int)q->GetType(),q->GetPosition().x,q->GetPosition().y);}}}}
        if(floating){printf("level %d: %d pieces asleep in mid-air\n",level,floating);bad++;}
    }
    printf("support probe %d..%d: %d stages with floating pieces\n",first,last,bad);return bad!=0;}
