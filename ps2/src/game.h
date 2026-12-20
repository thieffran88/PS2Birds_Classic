#ifndef PS2BIRDS_GAME_H
#define PS2BIRDS_GAME_H
#include "level_config.h"
#include "campaign_types.h"
#define VIEW_SCALE LEVEL_VIEW_SCALE
#define VIEW_X LEVEL_VIEW_X
#define VIEW_Y LEVEL_VIEW_Y
#define BIRD_X (VIEW_X+LEVEL_SLING_X*VIEW_SCALE)
#define BIRD_Y (VIEW_Y+LEVEL_SLING_Y*VIEW_SCALE)
#define GROUND_Y (VIEW_Y+LEVEL_GROUND_Y*VIEW_SCALE)
#define GRAVITY (LEVEL_GRAVITY*VIEW_SCALE)
#ifdef __cplusplus
extern "C" {
#endif
typedef enum { BIRD_RED_TYPE, BIRD_BLUE_TYPE, BIRD_YELLOW_TYPE, BIRD_BLACK_TYPE, BIRD_WHITE_TYPE, BIRD_EGG_TYPE, BIRD_GREEN_TYPE, BIRD_BIG_TYPE, BIRD_PUFFER_TYPE, BIRD_PINK_TYPE, BIRD_SHOCK_TYPE, BIRD_BLU_TYPE, BIRD_JEWEL_TYPE, BIRD_ROCKET_TYPE } BirdType;   /* BLU, JEWEL, ROCKET: Rio only */
/* Stella (PinkBird, specialty "BUBBLES"): body from blocks.lua, algorithm from mode_MuseumMode.lua,
   bubbles.lua and default_conf.lua. A tap starts a PINK_BOOM_TIME timer (1.5 s on a first contact
   without tap); during its last PINK_BOOM_TIME s the bird stops and hovers; then every movable
   piece within PINK_RADIUS (and the bird) floats in a bubble for BUBBLE_TIME s: force
   (dx*BUBBLE_FLOAT_FACTOR*mass, -gravity*mass*BUBBLE_ANTI_GRAVITY) while not rising faster than
   BUBBLE_MAX_VELOCITY; their breakable joints are destroyed; the bird leaves when its bubble pops. */
#define PINK_RADIUS 0.85f
#define PINK_DENSITY 6.0f
#define PINK_FRICTION 0.3f
#define PINK_RESTITUTION 0.43f
#define PINK_DAMAGE_FACTOR 0.5f
#define PINK_BOOM_TIME 0.5f
#define PINK_CONTACT_DELAY 1.5f
#define PINK_BUBBLE_RADIUS 7.0f
/* Short Fuse vials (VialEffects.lua): when a vial breaks, pigs within vialEffect.radius react after
   VIAL_DELAY s. Orange: the pig puffs like a GlobeBird (puffTime 1.5 + deathTime 1.5) and pops.
   Pink: the pig is wrapped in a bubble (ignoreAllDamage) and floats like Stella's bubbles. */
/* Power-ups (powerups/Powerup_*.lua). King Sling: Slingshot power 1 + 0.3. Bird Quake: for
   BIRD_QUAKE_TIME s every dynamic piece but the flying bird gets, per step dt, the impulse
   (dt*cos(t*pi)*mass*BIRD_QUAKE_X, -dt*mass*BIRD_QUAKE_Y), t the time left. */
#define KING_SLING_POWER 1.3f
#define BIRD_QUAKE_TIME 2.0f
#define BIRD_QUAKE_X 7.0f
#define BIRD_QUAKE_Y 7.5f
#define HOMING_PULL 40.0f   /* Powerup_HomingHat.lua: steering added to the velocity per update */
/* Power Potion (Powerup_SuperSeed.lua): the launched bird's radius and density are multiplied by
   these per-bird factors (indexed by BirdType; the pink bird has no entry and stays as it is). */
#define POWER_POTION_RADIUS {1.5f,1.5f,1.5f,1.5f,1.5f,1.0f,1.5f,1.4f,1.5f,1.0f,1.5f}
#define POWER_POTION_DENSITY {2.0f,3.0f,1.5f,2.0f,2.5f,1.0f,1.5f,1.01f,2.0f,1.0f,1.45f}
/* Pig vehicles' bubble gun (EggDefenderGadget_BubbleGun.lua): every BUBBLE_GUN_INTERVAL s a bubble
   grows at the muzzle for BUBBLE_GUN_GROW s, then gets an impulse of 35-50 along the gun; it pops
   after BUBBLE_GUN_LIFE s (lifeSpan). Muzzle: gun width * 0.47 + bubble width * 0.5 forward,
   gun height * -0.05 sideways. */
/* Egg Defender (EggDefenderVehicle.lua, EggDefenderPig.lua, EggDefenderEggMovement.lua and the
   native force adder of libAngryBirdsClassic, which the game updates 30 times a second). */
#define EGG_THRUST_RATE 30.0f
#define CANNON_FORCE -1500.0f       /* EggDefenderGadget_Cannon: shootingForce (impulse along the cannon) */
#define CANNON_RECOIL 0.3f           /* shootingForceEffectOnVehicle */
#define CANNON_SHOTS 10              /* shotsInside */
#define CANNON_PREDICTION_RADIUS 15.0f /* aimPredictionRadius */
#define CANNON_MIN_LEAD 0.4f         /* minimumAnimationDuration: the fuse needs at least this */
#define CANNON_FIRE_AT 0.1f          /* the ball leaves 0.1 s before the countdown ends */
#define RED_SPECIAL_DELAY 0.5f      /* redbird_special.lua: 0.5 s aiming pause ... */
#define RED_SPECIAL_SPEED 75.0f      /* ... then straight at the target at 75 m/s */
#define EGG_GRAB_DX 5.0f             /* grabEggs: |pig - egg| below 5 m across ... */
#define EGG_GRAB_DY 10.0f            /* ... and 10 m up/down */
#define EGG_JUMP_TIME 0.75f          /* the egg's jump into the pig's hands or back to the nest */
#define EGG_RETURN_FORCE 0.25f       /* a loose egg rolls home: force dx x 0.25 / max(1, 0.06 dy) */
#define EGG_PROGRESS_STEP 0.5f       /* checkProgress: a sample every 0.5 s ... */
#define EGG_PROGRESS_SAMPLES 10      /* ... over 10 samples ... */
#define EGG_PROGRESS_MIN 0.5f        /* ... moving less than 0.5 m means the pig gives up */
#define EGG_PIG_JUMP_X 5.0f          /* doJumping: an abandoning pig jumps off at (5, -5) m/s */
#define EGG_PIG_JUMP_Y -5.0f
#define EGG_SUCKER_START 1.0f       /* EggDefenderGadget_Sucker: STARTING lasts 1 s */
#define EGG_SUCKER_BIRD_FACTOR 25.0f /* ... pulls birds 25 times harder than the egg ... */
#define EGG_SUCKER_GRAB 4.0f         /* ... and takes the egg within 4 m */
#define EGG_ROCKET_START 3.0f        /* EggDefenderGadget_Rocket: 3 s to full thrust, then 2 s burning */
#define EGG_ROCKET_RUN 2.0f
#define EGG_INFLATE_TIME 0.5f        /* EggDefenderGadget_BalloonInflater: the balloon fills in 0.5 s ... */
#define EGG_CATEGORY 0x0002          /* collision category of the egg, left out of the vehicles' masks */
#define EGG_BALLOON_MASS 21.1f      /* mass of the balloon an inflater makes (BP_SINGLE_BALLOON, density 1.5) */
#define EGG_INFLATED_FORCE_X 0.0f    /* ... and pulls with inflatedForceX/Y (the port pulls the inflater) */
#define EGG_INFLATED_FORCE_Y -150.0f
#define EGG_AIM_UPDATES 5.0f        /* updateAiming: aimUpdateTreshold (frames between updates) */
#define EGG_SCREEN 91.3f            /* the Egg Defender screen: 1136 px / 0.622 zoom / 20 px per metre */
#define EGG_SCREEN_MARGIN 4.0f      /* ... starting 4 m left of the slingshot */
#define EGG_TELEPORT_GAP 2.5f        /* teleport: 50 px right of the screen */
#define EGG_AREA_MARGIN 8.0f         /* isBlockInsideGameArea: 5 sprite widths beyond the screen */
#define BUBBLE_GUN_INTERVAL 2.5f
#define BUBBLE_GUN_GROW 0.6f
#define BUBBLE_GUN_LIFE 3.5f
#define BUBBLE_GUN_FORCE_MIN 35.0f
#define BUBBLE_GUN_FORCE_MAX 50.0f
/* Pig vehicles' sucker (EggDefenderGadget_Sucker.lua, RMFClassic_Sucker.lua): from the level start
   it pulls every dynamic piece within SUCKER_RANGE and within half of SUCKER_CONE degrees of its
   back (angle + pi) with SUCKER_FORCE * (range - d) / range * mass * SUCKER_CLASSIC_FACTOR,
   applied when at least SUCKER_MIN_FORCE; a pulled piece that touches the sucker is destroyed. */
#define SUCKER_RANGE 35.0f
#define SUCKER_CONE 55.0f
#define SUCKER_FORCE 8.0f
#define SUCKER_CLASSIC_FACTOR 5.0f
#define SUCKER_MIN_FORCE 10.0f
#define VIAL_DELAY 1.3f
#define VIAL_ORANGE_POP 3.0f
#define BUBBLE_TIME 2.0f
#define BUBBLE_ANTI_GRAVITY 1.8f
#define BUBBLE_MAX_VELOCITY 10.0f
#define BUBBLE_FLOAT_FACTOR 1.3f
/* GlobeBird ("PUFFER"), all values from blocks.lua; algorithm from puffer_bird.lua.
   Tap (also allowed after contact; automatic GLOBE_AUTO_PUFF_DELAY s after the first contact):
   friction/restitution/density switch to the puffed values, the circle grows to
   GLOBE_PUFFED_RADIUS, and makeExplosion pushes nearby pieces (radius 8, force 45000, no damage).
   After GLOBE_PUFF_TIME s it shrinks to nothing over GLOBE_DEATH_TIME s, jittering its velocity
   by +-GLOBE_DIRECTION_MAGNITUDE every GLOBE_DIRECTION_TIME s, then disappears. */
#define GLOBE_RADIUS 0.85f
#define GLOBE_DENSITY 5.0f
#define GLOBE_FRICTION 0.3f
#define GLOBE_RESTITUTION 0.25f
#define GLOBE_PUFFED_RADIUS 7.5f
#define GLOBE_PUFFED_FRICTION 0.5f
#define GLOBE_PUFFED_RESTITUTION 0.0f
#define GLOBE_PUFFED_DENSITY 0.1f
#define GLOBE_AUTO_PUFF_DELAY 1.5f
#define GLOBE_PUFF_TIME 1.5f
#define GLOBE_DEATH_TIME 1.5f
#define GLOBE_DIRECTION_TIME 0.05f
#define GLOBE_DIRECTION_MAGNITUDE 50.0f
#define GLOBE_BLAST_RADIUS 8.0f
#define GLOBE_BLAST_FORCE 45000.0f
#define GLOBE_DAMAGE_RADIUS 5.0f
/* Terence (RedBigBird), from blocks.lua: radius 1.8, density 10, friction 0.3, restitution 0.45,
   no specialty. RedBigBirdDamageFactors: damage x0.3 on wood/rock/light (velocity x1.8 applied since 0.90.0). */
#define BIG_RADIUS 1.8f
#define BIG_DENSITY 10.0f
#define BIG_RESTITUTION 0.45f
#define BIG_DAMAGE_FACTOR 0.3f
/* Green boomerang bird (BoomerangBird): every value below is recovered. blocks.lua gives the
   body (radius 1.5, density 3, friction 0.3, restitution 0.23) and the specialty fields;
   gamelogic.lua gives the algorithm. Before the tap the bird gets an upward force of
   flyVerticalAcceleration*mass. The tap sets xForce=xVel*physicsScale*mass*horizontalForce and
   yForce=(2-min(|yVel/xVel|,2))*physicsScale*mass*verticalForce (slingshot power is 1); until the
   first contact xForce is applied while |xVel|<=maxHorizontalSpeed and yForce while yVel>5. */
#define GREEN_RADIUS 1.5f
#define GREEN_DENSITY 3.0f
#define GREEN_RESTITUTION 0.23f
#define GREEN_FLY_VERTICAL_ACCELERATION -2.8f
#define GREEN_HORIZONTAL_FORCE -50.0f
#define GREEN_VERTICAL_FORCE -350.0f
#define GREEN_MAX_HORIZONTAL_SPEED 50.0f
#define GREEN_PHYSICS_SCALE (1.0f/20.0f)
/* Rio: Blu (BIRD_RIO_BLUE_ALONE, specialty BLU; birds.lua and gamelogic.lua activateBluSpecialty / the specialtyActive update).
   Tapped, he spends specialtyDuration seconds in a star pattern: every specialtyInterval seconds an explosion without damage
   (explosionRadius, explosionForce) and his velocity is set to mass x specialtyImpulse along a direction turned by 4 pi / 5
   (the first is the direction he flew in); gravity is cancelled meanwhile. At the end he falls on with (lastXVelocity / 5, -10). */
#define BLU_RADIUS 1.4f
#define BLU_DENSITY 1.5f
#define BLU_RESTITUTION 0.3f
#define BLU_FRICTION 0.8f
#define BLU_DURATION 0.9f
/* Rio RocketBird (blocks.lua RocketBird and BOTTLE_ROCKET_BIRD; the thrust is applied by the Lua with applyForce, which the native code forwards
   to b2Body::ApplyForce without scaling): a bird of radius 0.8 and density 7 that flies with a vertical force of -40; on a tap its rocket burns for
   deathTimerFull 1.6 s (thrust 2880 on a body of about 1 unit of mass: the step's translation limit is reached at once, so it dashes at ROCKET_SPEED)
   and explodes when the time ends or it hits something: radius 8, force 10500, damage radius 3, damage 400. */
#define ROCKET_RADIUS 0.8f
#define ROCKET_DENSITY 7.0f
#define ROCKET_FRICTION 0.05f
#define ROCKET_RESTITUTION 0.13f
#define ROCKET_FLY_FORCE -40.0f
#define ROCKET_TIME 1.6f
#define ROCKET_SPEED 120.0f
#define ROCKET_BLAST_RADIUS 8.0f
#define ROCKET_BLAST_FORCE 10500.0f
#define ROCKET_DAMAGE_RADIUS 3.0f
#define ROCKET_DAMAGE 400.0f
#define BLU_INTERVAL 0.2f
#define BLU_IMPULSE 3.0f
#define BLU_BLAST_RADIUS 9.0f
#define BLU_BLAST_FORCE 4000.0f
/* Rio: Jewel (RioBirds, specialty BLU&JEWEL): the boomerang's algorithm with its own forces (the body is the boomerang's). */
#define JEWEL_FLY_VERTICAL_FORCE -180.0f
#define JEWEL_HORIZONTAL_FORCE 1000.0f
#define JEWEL_VERTICAL_FORCE -13050.0f
#define JEWEL_MAX_HORIZONTAL_SPEED 100.0f
/* Yellow boost: prototype approximation of the native BOOST specialty. */
#define YELLOW_BOOST_FACTOR 1.8f
/* Launch speed recovered from gamelogic.lua: updateValues() sets defaultForce=-925 and
   physicsScale=1/physicsToWorld=1/20; SlingshotSystem.launchBird applies an impulse of
   -defaultForce*physicsScale*mass*stretch, i.e. 46.25 physics units/s at full stretch,
   independent of the camera. Game.power is the stretch in percent. */
#define LAUNCH_SPEED_MAX 46.25f
#define POWER_MIN 20.0f
#define POWER_MAX 100.0f
#define ANGLE_MIN -30.0f
#define ANGLE_MAX 85.0f
/* White drop/recoil are port approximations; egg blast values are recovered. */
#define WHITE_EGG_RADIUS 1.125f
#define WHITE_DROP_SPEED 35.0f
#define WHITE_RECOIL_SPEED 25.0f
#define WHITE_RECOIL_X_FACTOR 1.2f
#define EGG_BLAST_RADIUS 10.0f
#define EGG_DAMAGE_RADIUS 8.0f
#define EGG_BLAST_FORCE 10000.0f
#define EGG_BLAST_DAMAGE 400.0f
/* ExtraBlockTNT blast values recovered from blocks.lua; propagation shares the port's radial model. */
/* Collision damage (AdventureModeCollisions.lua): velocities in world units (x physicsToWorld), divisor 10, ground multiplier 20. */
#ifndef EXACT_DAMAGE_DIVISOR
#define EXACT_DAMAGE_DIVISOR 10.0f
#endif
#ifndef EXACT_GROUND_MULTIPLIER
#define EXACT_GROUND_MULTIPLIER 20.0f
#endif
#define BLAST_IMPULSE_SCALE (1.0f/20.0f)   /* Explosions.lua: physicsScale * explosionForce, falling linearly to 0 over explosionRadius; applyImpulse is a raw b2Body impulse (native, read in the x86 library) */
#define TNT_BLAST_RADIUS 10.0f
#define TNT_DAMAGE_RADIUS 5.0f
#define TNT_BLAST_FORCE 30000.0f
#define TNT_BLAST_DAMAGE 150.0f
#define OBJECT_KIND_TNT 7
/* Static fragile pieces (staticFragile group, clouds material), e.g. StaticBalloon03-05;
   destroyedScoreInc 100 from blocks.lua. */
#define FLOOR_HALF_WIDTH 1000.0f
/* 1: scene pieces start asleep, as in the original (a stage must not sag or drift before the first shot; tests/settle_probe.cpp). */
#ifndef SCENE_STARTS_ASLEEP
#define SCENE_STARTS_ASLEEP 1
#endif
#define OBJECT_KIND_FRAGILE 8
#define FRAGILE_DESTROYED_SCORE 100
/* StaticFragileBlock06: ground piece of the staticFragile group (immovableFragile material,
   destroyedScoreInc 0). Shares the pop-on-impact rule of the balloons. */
#define OBJECT_KIND_FRAGILE_GROUND 9
#define IS_FRAGILE_KIND(k) ((k)==OBJECT_KIND_FRAGILE || (k)==OBJECT_KIND_FRAGILE_GROUND)
/* Delay before a crate destroyed by another blast goes off; port approximation. */
#define TNT_CHAIN_SECONDS 0.1f
#define BLACK_BLAST_RADIUS 15.0f
#define BLACK_DAMAGE_RADIUS 5.0f
#define BLACK_BLAST_FORCE 40000.0f
#define BLACK_BLAST_DAMAGE 300.0f
#define BLACK_FUSE_SECONDS 1.0f
#define BLACK_VISUAL_SECONDS 0.45f
/* Short Fuse black bird (BlackBird_Shockwave in blocks.lua; BlackBirdAbility.lua): an electric
   shockwave instead of an explosion. Triggered by a tap, or explosionTimer (1.5 s) after the
   first contact; after `delay` the wave grows to `radius` over `duration` (cosine ease). Every
   dynamic piece inside gets damage once and a push d*force each step (force drops from 470 to
   25 after 10% of the wave); pigs inside are electrocuted and die 2 s later. */
#define SHOCK_FUSE_SECONDS 1.5f
#define SHOCK_DELAY 0.4f
#define SHOCK_DURATION 1.9f
#define SHOCK_RADIUS 15.0f
#define SHOCK_FORCE 470.0f
#define SHOCK_MIN_FORCE 25.0f
#define SHOCK_DROP_OFF 0.1f
#define SHOCK_DAMAGE 0.35f
#define SHOCK_MIN_DAMAGE 0.25f
#define SHOCK_ELECTROCUTE_SECONDS 2.0f
typedef struct {float x,y,vx,vy,angle,fuse;int type,collided,special_used;float scale;} GameBird;
typedef struct {float x,y,radius,life;} GameBlast;
enum {GAME_EVENT_PIG=1, GAME_EVENT_WOOD=2, GAME_EVENT_GLASS=4, GAME_EVENT_STONE=8, GAME_EVENT_EXTRA=16, GAME_EVENT_EXPLOSION=32,
      GAME_EVENT_HIT_WOOD=64, GAME_EVENT_HIT_GLASS=128, GAME_EVENT_HIT_STONE=256,
      GAME_EVENT_DMG_WOOD=512, GAME_EVENT_DMG_GLASS=1024, GAME_EVENT_DMG_STONE=2048,
      GAME_EVENT_HIT_PIG=4096, GAME_EVENT_DMG_PIG=8192,
      GAME_EVENT_HIT_BONE=16384, GAME_EVENT_DMG_BONE=32768, GAME_EVENT_BONE=65536, GAME_EVENT_VIAL=131072, GAME_EVENT_STALAKTITE=262144,
      GAME_EVENT_MONKEY=524288, GAME_EVENT_METAL=1048576, GAME_EVENT_HIT_METAL=2097152,
      GAME_EVENT_WATER_BIRD_IN=4194304, GAME_EVENT_WATER_BIRD_OUT=8388608, GAME_EVENT_WATER_OBJ_IN=16777216, GAME_EVENT_WATER_OBJ_OUT=33554432,
      GAME_EVENT_CANNON=67108864, GAME_EVENT_ELECTRO=134217728,   /* Rio: the monkey that lets go reuses the ELECTRO bit (GAME_EVENT_MONKEY_SLIP) */ GAME_EVENT_CAKE=268435456, GAME_EVENT_PALM=536870912, GAME_EVENT_PIPE=1073741824};   /* Classic: a cannon fired / a pig was electrocuted / a cake, palm leaf or metal pipe was destroyed */   /* Rio: the bird / another body went into or out of the water */   /* Rio: a goal monkey was destroyed / a metal box broke / took a hard impact */   /* Classic sounds of the Dino bones, vials/glass pipes and stalaktites (by definition name) */   /* a pig took a hard impact / took damage and held (Classic sounds) */   /* DMG_*: a block of that material took damage and held */   /* HIT_*: a block of that material took a hard impact (sound only) */
#define GAME_EVENT_MONKEY_SLIP GAME_EVENT_ELECTRO   /* Rio only (it has no electrocution) */
typedef enum { AIMING, FLYING, WON, LOST } GameState;
/* gamelogic.lua addFloatingScore: a score shown where it was earned. kind 0: piece (text,
   0.6 s, scale 0.25 + score/3000); 1: pig and 2: bird left at the end (score sprite, 0.9 s,
   scale 1). Screen coordinates; time grows until life. */
enum {POPUP_PIECE=0,POPUP_PIG=1,POPUP_BIRD=2};
#define GAME_POPUPS 24
/* material: the piece's kind (1 wood, 2 glass, 5 stone...) or 4 for a pig (POPUP_PIECE: the score sprite of the block, see score_icon); the bird type for POPUP_BIRD. */
typedef struct {float x,y,time,life,scale;int score,kind,material;} GamePopup;
typedef struct {
    float x,y,vx,vy,angle,power,flight_time,cooldown,accumulator;
    int birds,score,pig_alive,block_alive,monkey_goals;   /* monkey_goals: how many of the goals are monkeys (Rio: they make idle sounds) */
    unsigned int events;
    int red_seq,red_on;float red_x,red_y;   /* Egg Defender red bird: launches and its position while it charges */
    int egg_seq,quake_on;float egg_x,egg_y;   /* the last white-bird egg burst and whether Bird Quake is running */
    int homing_seq,cannon_seq,cp_seq;float cannon_x,cannon_y;   /* the last cannon shot: counter and screen position of the muzzle */int vial_seq,vial_type;float vial_x,vial_y;   /* the last vial that broke: counter (changes on every break), VIAL_* kind and screen position */
    float explosion_x,explosion_y; /* screen position of the last GAME_EVENT_EXPLOSION */
    int level,unlocked,highscores[MAX_CAMPAIGN_LEVELS];unsigned char golden_egg[MAX_CAMPAIGN_LEVELS/8+1];   /* golden eggs found, one bit per stage (saved in bit 30 of the stage's score) */
    float view_x,view_y,view_scale,pixels,ground_y,gravity,sling_x,sling_y;
    float base_view_y,base_scale,base_sling_y,user_zoom,user_pan;   /* the player's camera (right stick): zoom about the ground line and a sideways shift */
    float cam_x,cam_max,base_view_x,base_sling_x;   /* scrolling camera: how far the view has moved right, and how far it may (0: the stage fits the screen) */
    GameState state;
    GamePopup popups[GAME_POPUPS];int popup_next;
    int shop_mask,shop_bird;   /* power-ups chosen before the stage (SHOP_*), and the extra bird's type; kept across restarts */
    void *physics;
} Game;
/* anim (Rio monkeys): 0 standing, 1 getting up (speed 3 to 5), 2 slipping (5 to 20), 3 slipping fatally (20 and more); other speeds per definition. */
typedef struct { float x,y,width,height,angle,health; int kind,alive; const char *definition; int mirror; int anim; int vial; float grow; } GameObject;   /* vial: a pig marked by a broken vial (VIAL_*), 0 none */
/* Initialize once before reset; destroy releases the Box2D world. */
void game_init(Game *game);
void game_destroy(Game *game);
void game_camera_user(Game *game,float zoom_factor,float pan_pixels);   /* right stick: zoom_factor multiplies the zoom, pan_pixels shifts the stage sideways */
void game_camera(Game *game,float seconds);   /* follows the flying bird on stages wider than the screen; call every frame */
void game_reset(Game *game);
void game_aim(Game *game,float angle_delta,float power_delta);
void game_launch(Game *game);
void game_update(Game *game,float seconds);
int game_special(Game *game);
int game_special_available(const Game *game);
void game_force_bird_type(Game *game,int type);   /* host tests: the bird on the slingshot becomes that type (Rio birds) */
int game_queue_type(const Game *game,int offset);
int game_checkpoint_available(const Game *game);   /* Egg Defender: a checkpoint of a later wave is stored for this stage */
int game_restart_checkpoint(Game *game);          /* reload the stage at that wave; 0 when there is none */
/* 1 while the flying bird is trapped inside a pig vehicle's sucker. */
int game_bird_trapped(const Game *game);
/* Power-up of the current stage (POWERUP_*), and whether it can still be used (Bird Quake: once). */
int game_powerup(const Game *game);
int game_powerup_available(const Game *game);
/* Shop power-ups picked on the selection screen before a stage (powerups/Powerup_*.lua). The port has no coins:
   every power-up is free and unlimited. DOUBLE: pieces score twice. EXTRA_BIRD: one more bird (shop_bird, a BirdType)
   at the end of the queue. HOMING: R2 in flight turns the bird toward the nearest pig. */
enum {SHOP_DOUBLE=1,SHOP_EXTRA_BIRD=2,SHOP_HOMING=4,SHOP_SCOPE=8};   /* SHOP_SCOPE: Powerup_SlingScope.lua */
int game_homing_available(const Game *game);
int game_use_homing(Game *game);
/* Starts the stage's Bird Quake, or arms the Power Potion for the next launch; 1 if used. */
int game_use_powerup(Game *game);
/* Host tests: removes the piece's health; it breaks on the next physics tick. */
void game_damage_object(Game *game,int index);
int game_get_blast(const Game *game,GameBlast *blast);
int game_projectile_count(const Game *game);
int game_get_projectile(const Game *game,int index,GameBird *bird);
void game_preview(const Game *game,float time,float *x,float *y);
int game_object_count(const Game *game);
/* Reads the stages (CAMPAIGN.BIN); returns the number of stages or -1. */
int game_campaign_load(const unsigned char *data,unsigned size);
int game_campaign_load_file(const char *path);
int game_campaign_error(void);   /* reason of the last failed load: see game.cpp */
int game_level_count(void);
int game_load_level(Game *game,int index);
int game_next_level(Game *game);
const char *game_level_title(int index);
const char *game_level_script(int index);
int game_red_notifications(const Game *g,int triggered);   /* Egg Defender red bird: pigTargeted (0) / redBirdTriggered (1) count */
/* Texture bank holding the sprites of a stage's episode. */
int game_level_bank(int index);
/* Stars (0-3) a score earns on a stage: 0 when unwon, then win/silver/gold thresholds. */
int game_level_stars(int index,int score);
int game_level_silver(int index);
int game_level_music(int index);
int game_music_override(const Game *g);   /* Egg Defender: the track for the current wave's intensity (EggDefender.lua setMusic), or -1 to keep the theme ambience */
int game_level_theme(int index);
void game_add_popup(Game *g,float x,float y,int score,int kind,int material);
/* updateFloatingScores: grows in the first 0.25 s, holds, shrinks in the last 0.25 s; 0 when gone. */
float game_popup_scale(const GamePopup *p);    /* THEMES.BIN picture of the stage's theme, -1: none */    /* MUSIC.BIN track of the stage's theme ambience, -1: none */   /* silver threshold (starTable silverScore) */
float game_level_gravity(int index);
int game_get_object(const Game *game,int index,GameObject *object);
#ifdef __cplusplus
}
#endif
#endif
