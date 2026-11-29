#ifndef PS2BIRDS_ROCKET_FIXTURE_H
#define PS2BIRDS_ROCKET_FIXTURE_H
#include "campaign_types.h"
/* The Rio rocket bird (type 13) with a wooden block 40 units ahead on a static shelf and a far goal that keeps the stage open. */
static const CampaignObject rocket_objects[]={
 {60,0,0,3.5f,3.45f,1,10000,1,1,0,"WoodBlock1",4.0f,0.2f,0,0,-1},                       /* 0: the target block */
 {23,2.5f,0,200,1.5f,0,200,100000,3,0,"StaticBlock_02",0.8f,0.0f,0,0,-1},               /* 1: shelf, static */
 {150,3,0,2.15f,2.15f,2,10000,100,4,1,"SmallPiglette",0.7f,0.05f,0,0,-1},              /* 2: a far goal keeps the stage open */
};
static const CampaignLevel campaign_levels[]={
 {rocket_objects,3,1,{13},20,0,0,5,20,100,200,5,"ROCKET FIXTURE","fixture-rocket",0,0,0,0,0,0,-1,-1},};
#define CAMPAIGN_COUNT (sizeof(campaign_levels)/sizeof(campaign_levels[0]))
static const CampaignPolygon campaign_polygons[]={{0,0,{0}}};
static const CampaignForce campaign_forces[]={{0,0,0,0,0,0,0,0,0,0,0,0,0,0,0}};
#endif
