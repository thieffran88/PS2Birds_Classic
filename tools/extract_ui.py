#!/usr/bin/env python3
"""Interface sprites for UI.BIN, one 128 x 960 page of 8-bit indices with a shared 256-colour
palette (PSMT8 + CT32 CLUT), kept in VRAM next to the stage texture banks:
  - level end (level_end.lua): BIG_STAR_*, NEW_HIGHSCORE_BADGE, BUTTON_MENU/RESTART/NEXTLEVEL,
    LEVEL_FAILED_PIG; pause (PausePage.lua): BUTTON_RESUME, BUTTON_SFX, BUTTON_OFF;
    scaled to 40 % of the 1024 x 768 originals;
  - particles (PARTICLES_1): wood, glass and rock fragments, the feathers of each bird, smoke
    puffs and the coloured score sprites (5K_GREEN for pigs, 10K_<bird> for birds left);
  - P_STAR_1-5 (levelCompleteStars1-3) and EXPLOSION_CLOUD_1-6 (explosionBuff).
The page takes the same 128 KiB as the former 256 x 256 RGBA5551 one; the palette is reduced by
The page is one PSMT8 GS page wide (128 texels), so each 64-row block is one 8 KiB page in a row.
median cut in plain Python (the Windows kit has no image library). Never executes game scripts."""
import argparse,json,struct,zipfile
from pathlib import Path
from game_profiles import decode_payload
from extract_sprites import decode_png_frame
SCALE=0.4;PAGE=128;PAGE_H=960;FX_SIZE=128;FX_DESIGN=0.75;POTION_SCALE=0.1;GEM_SCALE=0.5;BAT_SCALE=0.3;PARTICLE_SCALE=0.68;SCORE_SCALE=0.4   # the 5K/10K score sprites are stored at 0.45 (the page is full) and drawn 0.75/0.45 larger
# Order = identifiers in ps2/src/ui.h.
UI=[('STAR_1','MENU_GRADIENTS_1','BIG_STAR_1'),('STAR_2','MENU_GRADIENTS_1','BIG_STAR_2'),('STAR_3','MENU_GRADIENTS_1','BIG_STAR_3'),
    ('NEW_HIGHSCORE','MENU_ELEMENTS_1_1','NEW_HIGHSCORE_BADGE'),('MENU','BUTTONS_SHEET_1_1','BUTTON_MENU'),
    ('RESTART','BUTTONS_SHEET_1_1','BUTTON_RESTART'),('NEXT','BUTTONS_SHEET_1_1','BUTTON_NEXTLEVEL'),('FAILED_PIG','MENU_ELEMENTS_2_1','LEVEL_FAILED_PIG'),
    # PausePage.lua: resume and the sound toggle (restart and menu are shared with the level end)
    ('RESUME','BUTTONS_SHEET_1_1','BUTTON_RESUME'),('SOUND','BUTTONS_SHEET_1_1','BUTTON_SFX'),('SOUND_OFF','BUTTONS_SHEET_1_1','BUTTON_OFF')]
# Particles (base/PARTICLES_1.png); order = identifiers in ps2/src/ui.h after the interface ones.
FEATHERS=['RED','BLUE','YELLOW','BLACK','GREEN','BIGBROTHER','BOOMERANG']
PARTICLES=[f'WOOD_PARTICLE_{i}' for i in (1,2,3)]+[f'LIGHT_PARTICLE_{i}' for i in (1,2,3,4,5)]+[f'ROCK_PARTICLE_{i}' for i in (1,2,3)]+\
    [f'{c}_FEATHER_{i}' for c in FEATHERS for i in (1,2,3)]+[f'SMOKE_BUFF_{i}' for i in (1,2,3)]+\
    ['5K_GREEN','10K_RED','10K_BLUE','10K_YELLOW','10K_BLACK','10K_WHITE','10K_BOOMERANG']+\
    [f'P_STAR_{i}' for i in (1,2,3,4,5)]+[f'EXPLOSION_CLOUD_{i}' for i in (1,2,3,4,5,6)]+['10K_ORANGE','10K_PINK','1K_BLUE','1K_ORANGE','1K_PINK','3K_GREENPIN_SCORE','3K_ORANGE']
PARTICLES+=[f'BLACK_ELECTRO_TOP_{i}' for i in (1,2,3,4,5)]   # showFlame of the Short Fuse bird (BlackBirdAbility.lua / blocks.lua electricity), stored at 0.5
PARTICLES+=[f'BUBBLE_PARTICLE{i}' for i in (1,2,3,4,5)]   # powerPotionExplosion / superSeedActivationBurst bubbles
PARTICLES+=[f'BURP_BUBBLE_{i}' for i in (1,2,3,4)]   # powerPotionBubbles: the Power Potion bird's rising bubbles
PARTICLES+=['CAKE_SCORE_1']   # BirthdayCake_1's score sprite (blocks.lua), stored at SCORE_SCALE
PARTICLES+=['DOUBLE_SCORE_1','DROP_SMALL','EGG_SHELL_1','EGG_SHELL_2','EGG_SHELL_3']   # Powerup_DoubleScore popup, dropBuff (CRACK drip), quake_smoke (Bird Quake), eggShells (white bird egg)
PARTICLES+=['EXPLOSION','EXPLOSION_PARTICLE1']   # explosion.lua flash (stored 0.3) and powerupBurst spark (0.4)
PARTICLES+=['FEATHER_PARTICLE%d'%i for i in (1,2,3,4,5,6)]+['ORANGE_FEATHER_%d'%i for i in (1,2,3)]+['PINK_FEATHER_%d'%i for i in (1,2,3)]+['PARTICLE_SLINGDOT']   # orangeBuff (globe bird feathers); redBirdPissed / redBirdPissedTrail (Egg Defender red bird charge)
PARTICLES+=['P_SMOKE_3']+[f'SMOKE_CLOUD_{i}' for i in range(1,7)]   # levelCompleteStars1-3 / giftBoxClaimBuff: the smoke puff mixed into the star burst
FX_KSLING=['POWERUP_SEQUENCE_%d'%i for i in range(1,10)]+['POP_PIG']   # superSlingActivation animation (King Sling), POP_PIG (Egg Defender level failed)
FX_PPOT=['POWER_POTION_SEQUENCE_%d'%i for i in (1,2,3)]+['POWER_POTION_TRANSFORMATION_1','POWER_POTION_TRANSFORMATION_2']+['P_BIRDBUBBLE_%d'%i for i in (1,2,3)]+['P_BUBBLE_POP_%d'%i for i in (1,2,3)]   # powerPotionTrail, superSeedActivation (Power Potion bird)
FX_FSCORE=['FLOWER_%d_SCORE_1'%i for i in (1,2,3,4,5,6,7)]+['FLOWER_7_SCORE_bone','GIFT_SCORE_BLUE','GIFT_SCORE_RED','GIFT_SCORE_WHITE','GOLDPOT_SCORE_1']+['PARTICLE_CHOCO_%d'%i for i in (1,2,3,4)]+['PARTICLE_PINK_%d'%i for i in (1,2,3)]+['PARTICLE_MINT_%d'%i for i in (1,2,3)]+['P_COIN_%d'%i for i in (1,2,3,4,5)]+['P_CONFETTI_%s_%d'%(c,i) for c in ('BLUE','GREEN','SILVER') for i in (1,2,3)]+['P_EASTEREGG_%d'%i for i in range(1,7)]+['P_FLOWER_%d'%i for i in (1,2,3,6,7,8,9,12,13,14)]+['P_GEM_%d'%i for i in (1,2,3)]+['P_GIFT_RED_%d'%i for i in range(1,6)]+['P_GIFT_BLUE_%d'%i for i in range(1,6)]+['P_GIFT_WHITE_%d'%i for i in range(1,6)]+['P_PLANK_1','P_PLANK_2','P_PEARL_1']+['P_POT_%d'%i for i in (1,2,3)]   # block score sprites (blocks.lua flowers, Dino fruit/necklace); loaded in levels with those blocks
FX_BURST=['EXPLOSION_SEQUENCE2_%d'%i for i in (1,2,3,4,5)]+['LIGHTNING_EXPLOSION_0','LIGHTNING_EXPLOSION_1']   # powerupBuff smoke animation at a power-up activation
FX_BURST+=[f'SUPERSEED_SEQUENCE_{i}' for i in range(1,8)]   # starBurst (level end, new high score)
FX_QUAKE=['EARTHQUAKE_SMOKE']   # quake_smoke (Bird Quake); loaded while the quake runs
FX_GIFT=['GIFT_WRAP_PAPER_%d'%i for i in (1,2,3,4,5,6)]+['EPISODE_CARD_GIFT_WRAP_RIBBON_1','EPISODE_CARD_GIFT_WRAP_RIBBON2']+['EPISODE_CARD_GIFT_WRAP_RIBBON_%d'%i for i in range(3,12)]   # giftBoxUnwrapBuff (Birdday episode card); loaded while the card bursts
# Effect sprites (UI_FX.BIN): one 128 x 128 pack per kind, only the pack a level needs is in VRAM. Ids follow the core ones.
FX_POTIONS=['AB_POTION_BROKEN1','AB_POTION_BROKEN2']+[f'AB_POTION_SMOKE_{c}_{i}' for c in ('BLACK','BLUE','ORANGE') for i in (1,2,3,4)]+\
    ['AB_POTION_SMOKE_EXPA_1','AB_POTION_SMOKE_EXPA_3','AB_POTION_SMOKE_EXPA_5','AB_POTION_SMOKE_MULTI_1','AB_POTION_SMOKE_MULTI_4']
FX_POTIONS+=[f'BLACK_FLAME_TOP_{i}' for i in (1,2,3,4,5,6)]   # lab Bunsen burner flame (blocks.lua BUNSEN_BURNER.flame); most burner levels also have vials

FX_POTIONS+=[f'BP_BUBBLE_PARTICLE_{i}' for i in (1,2,3,4,5)]   # the bubble gun's bubble growing at the muzzle (EggDefenderGadget_BubbleGun.lua + blocks.lua BP_BUBBLE)

FX_POTIONS+=['CANNON_PARTICLE_1','CANNON_PARTICLE_2','CANNON_PARTICLE_3']   # cannonShotExplosion (Egg Defender cannons); those levels always load this pack
FX_POTIONS+=['FLOWER_PARTICLE_1','FLOWER_PARTICLE_2','FLOWER_BLUE_PARTICLE','FLOWER_RED_PARTICLE']   # flowerBuffBlue / flowerBuffRed petals (Egg Defender FlowerBlue / FlowerRed blocks)
FX_POTIONS+=['FLAME_PARTICLE_%d'%i for i in (1,2,3,4,5,6,7)]   # BP_CANNON_FUSE_FLAME (Egg Defender cannon fuse, EggDefenderGadget_Cannon.lua); same pack as the cannon puff
FX_POTIONS+=[f'SAND_BAG_PARTICULE_{i}' for i in (1,2,3)]   # sandBuff (Egg Defender BP_*_SAND_BAG blocks)
FX_POTIONS+=['SUPERSEED_SEQUENCE_1']   # goldenRain (BP_GOLDEN_BALLOON pop)
FX_POTIONS+=[f'UMBRELLA_YELLOW_PARTICLE_{i}' for i in (1,2,3,4)]   # umbrellaBuff (Egg Defender BP_UMBRELLA_*)
FX_ELECTRIC=[f'ELECTRIC_BUGALOO_{i}' for i in (1,2,3,4,5,6)]   # sprites2 of the Short Fuse bird's electricity; loaded while its fuse burns
FX_FLAG=['CHECKPOINT_FLAG','CHECKPOINT_FLAG_EFFECT']   # Egg Defender checkpoint notice; loaded while it is on screen
FX_GEMS=['AMBER_PARTICLE_1','AMBER_PARTICLE_2','AMBER_PARTICLE_3']+[f'AMETHYST_PARTICLE_{i}' for i in (1,2,3,4)]+[f'BAT_FRAME_{i}' for i in (1,2,3)]+[f'RUBY_PARTICLE_{i}' for i in (1,2,3)]+[f'RUST_PARTICLE_{i}' for i in (1,2,3,4,5)]+[f'STALAKTITE_PARTICLE_{i}' for i in (1,2,3,4)]+[f'WHITE_STALAKTITE_PARTICLE_{i}' for i in (1,2,3)]
# Explosion clouds are large; they are stored smaller and drawn scaled up.
CLOUD_SCALE=0.3
def scale(rgba,w,h,f):
    """Area-average resample (alpha-weighted colour) to round(w*f) x round(h*f).
    The weights of each output column and row are computed once (same values, same order of the sums, so the
    result is identical to the plain per-pixel version, only faster)."""
    W,H=max(1,round(w*f)),max(1,round(h*f));out=bytearray(W*H*4)
    cols=[]
    for X in range(W):
        x0,x1=X/f,min(w,(X+1)/f);lst=[]
        for x in range(int(x0),min(w,int(x1+0.999))):
            wx=min(x+1,x1)-max(x,x0)
            if wx>0:lst.append((x,wx))
        cols.append(lst)
    for Y in range(H):
        y0,y1=Y/f,min(h,(Y+1)/f);rows=[]
        for y in range(int(y0),min(h,int(y1+0.999))):
            wy=min(y+1,y1)-max(y,y0)
            if wy>0:rows.append((y*w,wy))
        for X in range(W):
            a0=a1=a2=a3=0.0;area=0.0;cl=cols[X]
            for base,wy in rows:
                for x,wx in cl:
                    a=wx*wy;p=(base+x)*4;al=rgba[p+3];area+=a
                    if al:
                        a0+=rgba[p]*al*a;a1+=rgba[p+1]*al*a;a2+=rgba[p+2]*al*a;a3+=al*a
            q=(Y*W+X)*4
            if a3>0:out[q]=min(255,round(a0/a3));out[q+1]=min(255,round(a1/a3));out[q+2]=min(255,round(a2/a3))
            out[q+3]=round(a3/area) if area else 0
    return out,W,H
def decode_pvr_frame(data,frame):
    """Crop a frame from a PVR v3 sheet stored as packed RGBA4444 (r in the high nibble),
    premultiplied alpha (flag 2): un-premultiplied, alpha scaled to the GS 0..128 range."""
    version,flags,fmt,_,_,height,width,depth,surfaces,faces,mips,meta=struct.unpack_from('<IIQIIIIIIIII',data)
    if version!=0x03525650 or fmt!=0x0404040461626772 or depth!=1 or surfaces!=1 or faces!=1:raise ValueError('Unsupported PVR sheet')
    base=52+meta;f=frame['frame'];x,y,w,h=(f[k] for k in ['x','y','w','h'])
    if frame.get('rotated') or x+w>width or y+h>height or len(data)<base+width*height*2:raise ValueError('PVR frame outside sheet')
    out=bytearray()
    for r in range(h):
        for c in range(w):
            v=struct.unpack_from('<H',data,base+((y+r)*width+x+c)*2)[0]
            R,G,B,A=(v>>12)*17,((v>>8)&15)*17,((v>>4)&15)*17,(v&15)*17
            if flags&2 and A:R,G,B=(min(255,round(ch*255/A)) for ch in (R,G,B))
            out+=bytes((R,G,B,(A*128+127)//255))
    return out
def to5551(rgba):
    """GS CT16: 5 bits per colour, alpha bit set when the (0..128) alpha is at least half."""
    o=bytearray()
    for i in range(0,len(rgba),4):
        r,g,b,a=rgba[i:i+4]
        # Transparent texels are black: with TEXA.AEM the GS then draws them fully transparent.
        o+=struct.pack('<H',(r>>3)|((g>>3)<<5)|((b>>3)<<10)|(1<<15) if a>=64 else 0)
    return o
def median_cut(colours,count):
    """colours: {rgba tuple: pixel count}. Boxes split on their widest channel at the weighted
    median until count boxes; each box gives its weighted mean."""
    boxes=[list(colours.items())]
    while len(boxes)<count:
        best=None
        for i,b in enumerate(boxes):
            if len(b)<2:continue
            spans=[max(c[k] for c,_ in b)-min(c[k] for c,_ in b) for k in range(4)]
            k=max(range(4),key=lambda j:spans[j]);score=spans[k]*sum(n for _,n in b)**0.5
            if best is None or score>best[0]:best=(score,i,k)
        if best is None:break
        _,i,k=best;b=sorted(boxes.pop(i),key=lambda e:e[0][k]);total=sum(n for _,n in b);acc=0;cut=1
        for j,(_,n) in enumerate(b):
            acc+=n
            if acc>=total/2:cut=max(1,min(len(b)-1,j+1));break
        boxes+= [b[:cut],b[cut:]]
    palette=[]
    for b in boxes:
        total=sum(n for _,n in b);palette.append(tuple(round(sum(c[k]*n for c,n in b)/total) for k in range(4)))
    return palette
def clut_slot(i):
    """PSMT8 CLUT in CSM1 storage: entries 8-15 and 16-23 of every 32 are swapped."""
    return (i&~0x18)|((i&0x08)<<1)|((i&0x10)>>1)
def extract(apk,out):
    from extract_sprites import sheet_sprite
    sprites=[]
    with zipfile.ZipFile(apk) as z:
        for ident,sheet,name in UI:
            base='assets/data/images/1024x768/'+sheet
            frames={f['filename']:f for f in json.loads(decode_payload(z.read(base+'.sheet.json'),'classic'))['frames']}
            f=frames[name]
            rgba=decode_png_frame(z.read(base+'.png'),f) if base+'.png' in z.namelist() else decode_pvr_frame(z.read(base+'.pvr'),f)
            rgba,w,h=scale(rgba,f['frame']['w'],f['frame']['h'],SCALE);sprites.append((ident,w,h,rgba))
        def load(name):
            rgba,w,h,_=sheet_sprite(z,'PARTICLES_1',name);return rgba,w,h
        for name in PARTICLES:
            rgba,w,h=load(name)
            rgba,w,h=scale(rgba,w,h,CLOUD_SCALE if name.startswith('EXPLOSION') else SCORE_SCALE if (name[0].isdigit() or name.startswith('CAKE_SCORE') or name=='DOUBLE_SCORE_1') else 0.3 if name=='EXPLOSION' else 0.4 if name=='EXPLOSION_PARTICLE1' else 0.6 if name.startswith(('BUBBLE_PARTICLE','BURP_BUBBLE')) else 0.5 if name.startswith('BLACK_ELECTRO') else 0.2 if name=='PARTICLE_SLINGDOT' else 0.3 if name=='P_SMOKE_3' else 0.2 if name.startswith('SMOKE_CLOUD') else 0.5 if name.startswith('PINK_FEATHER') else PARTICLE_SCALE);sprites.append((name,w,h,rgba))
        fx=[]
        for group in (FX_POTIONS,FX_GEMS,FX_ELECTRIC,FX_FLAG,FX_GIFT,FX_QUAKE,FX_BURST,FX_FSCORE,FX_KSLING,FX_PPOT):
            full=[(n,)+load(n) for n in group];f=FX_DESIGN
            while True:   # the largest scale at which the whole pack fits 128 x 128
                items=[(n,w2,h2,r2) for n,(r2,w2,h2) in [(n,scale(rgba,w,h,f*(0.35 if n.startswith(('SUPERSEED','P_GEM','P_GIFT','P_PLANK','P_PEARL','P_POT')) else 1))) for n,rgba,w,h in full]]
                if pack_page(items,FX_SIZE,FX_SIZE) is not None:break
                f-=0.05
            fx.append((group,items,f))
    write_fx(fx,out.with_name('UI_FX.BIN'))
    return write_ui(sprites,[i for i,_,_ in UI]+PARTICLES,out)
def pack_page(sprites,page_h,page_w=PAGE):
    """Shelf packing (tallest first, 1-pixel gutter) and a shared 256-colour palette. Returns None when it does not fit,
    else (place, indices, clut words, used rows, colours)."""
    page=bytearray(page_w*page_h*4);place={};shelves=[];y=0   # shelves: [top, height, next free x]; first fit over every open shelf (tallest sprites first)
    for ident,w,h,rgba in sorted(sprites,key=lambda s:-s[2]):
        if w>page_w:return None
        for sh in shelves:
            if h<=sh[1] and sh[2]+w<=page_w:break
        else:
            if y+h>page_h:return None
            sh=[y,h,0];shelves.append(sh);y+=h+1
        x=sh[2]
        for r in range(h):page[((sh[0]+r)*page_w+x)*4:((sh[0]+r)*page_w+x+w)*4]=rgba[r*w*4:(r+1)*w*4]
        place[ident]=(x,sh[0],w,h);sh[2]=x+w+1
    colours={}
    for i in range(0,len(page),4):
        if page[i+3]>=4:
            c=(page[i]>>2,page[i+1]>>2,page[i+2]>>2,page[i+3]>>2);colours[c]=colours.get(c,0)+1
    palette=[(0,0,0,0)]+median_cut(colours,255)
    nearest={}
    def index(c):
        if c not in nearest:nearest[c]=1+min(range(len(palette)-1),key=lambda j:sum((c[k]-palette[j+1][k])**2 for k in range(4)))
        return nearest[c]
    idx=bytes(0 if page[i+3]<4 else index((page[i]>>2,page[i+1]>>2,page[i+2]>>2,page[i+3]>>2)) for i in range(0,len(page),4))
    clut=[0]*256
    for i,(r,g,b,a) in enumerate(palette):
        clut[clut_slot(i)]=0 if a==0 else min(255,r*4+2)|(min(255,g*4+2)<<8)|(min(255,b*4+2)<<16)|(min(128,a*4)<<24)
    return place,idx,clut,y,len(colours)
def write_fx(fx,out):
    """UI_FX.BIN: "PBFX", version 1, packs, sprites, then per pack (first id, count, zoom*256 to draw at the design size, 0),
    (x,y,w,h) u16 per sprite, padding to 64, and per pack a CT32 palette plus 128 x 128 indices. Ids start after the core ones."""
    first=len(UI)+len(PARTICLES);head=struct.pack('<4s3I',b'PBFX',1,len(fx),sum(len(g) for g,_,_ in fx));body=b'';rects=b''
    for group,items,f in fx:
        place,idx,clut,rows,_=pack_page(items,FX_SIZE,FX_SIZE)
        head+=struct.pack('<4H',first,len(group),round(FX_DESIGN/f*256),0);first+=len(group)
        rects+=b''.join(struct.pack('<4H',*place[n]) for n in group);body+=struct.pack('<256I',*clut)+idx
    head+=rects;head+=bytes((-len(head))%64);Path(out).write_bytes(head+body)
def write_ui(sprites,names,out):
    """sprites: (name, w, h, RGBA with alpha 0..128); names: the order of ui.h. Shared with the Rio's extractor."""
    r=pack_page(sprites,PAGE_H)
    if r is None:raise ValueError('UI sprites do not fit the 128 x %d page'%PAGE_H)
    place,idx,clut,y,ncol=r;shelf=0
    head=struct.pack('<4s4I',b'PBUI',2,len(names),PAGE,PAGE_H)+b''.join(struct.pack('<4H',*place[i]) for i in names)
    head+=bytes((-len(head))%64)
    Path(out).write_bytes(head+struct.pack('<256I',*clut)+idx)
    return {'sprites':len(names),'colours':ncol,'used_rows':y}
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('apk',type=Path);p.add_argument('output',type=Path);a=p.parse_args()
    print(extract(a.apk,a.output))
