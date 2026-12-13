#include "Game.h"
namespace tee {
void App::InitWorld(){
        obstacles.clear();
        const V3 spawns[]={{-9,0,-8},{9,0,-8},{-9,0,8},{9,0,8}};const int colors[]={0,1,0,1};
        for(int i=0;i<4;i++){Bot b{};b.pos=spawns[i];b.yaw=std::atan2(-b.pos.x,-b.pos.z);b.color=colors[i];b.health=10;b.shot=0;b.wander=0;bots.push_back(b);}
        pickups={{Shotgun,{-5,0,0},0,true},{Grenade,{5,0,0},0,true},{Rifle,{0,0,12},0,true},{Shotgun,{-18,0,-5},0,true},{Grenade,{18,0,5},0,true},{Gun,{-2,0,7},0,true,PickupType::HealthItem},{Gun,{2,0,7},0,true,PickupType::ArmorItem}};
    }

V3 App::Forward() const {return {std::sin(camYaw)*std::cos(camPitch),std::sin(camPitch),-std::cos(camYaw)*std::cos(camPitch)};}

V3 App::Right() const {return {std::cos(camYaw),0,std::sin(camYaw)};}

void App::UpdateCamera(){camYaw=yaw;float cp=firstPerson?pitch:camPitch;V3 f={std::sin(camYaw)*std::cos(cp),std::sin(cp),-std::cos(camYaw)*std::cos(cp)};camTarget=player+V3{0,firstPerson?1.52f:1.05f,0};camEye=firstPerson?camTarget+f*.06f:camTarget-f*cameraDistance+V3{0,1.35f,0};aimDir=Normalize(f);r.View(camEye,camEye+aimDir*100);}

float App::RayBox(V3 o,V3 d,const Box& b){float lo=0,hi=1000;float oc[3]={o.x-b.center.x,o.y-b.center.y,o.z-b.center.z},dv[3]={d.x,d.y,d.z},h[3]={b.half.x,b.half.y,b.half.z};for(int i=0;i<3;i++){if(std::abs(dv[i])<1e-5f){if(std::abs(oc[i])>h[i])return -1;}else{float a=(-h[i]-oc[i])/dv[i],c=(h[i]-oc[i])/dv[i];if(a>c)std::swap(a,c);lo=std::max(lo,a);hi=std::min(hi,c);if(lo>hi)return -1;}}return lo;}

V3 App::WorldAim() const {return aimDir;}

void App::SetMessage(std::string s){message=s;messageTime=3.4f;}

void App::SpawnPlayer(){player={0,0,0};velocity={};health=10;armor=0;respawn=0;weapon=Gun;hook=false;SetMessage("READY - ELIMINATE THE BOTS");}

void App::TakeDamage(float amount){if(armor>0){float absorbed=std::min(armor,amount*.65f);armor-=absorbed;amount-=absorbed;}health-=amount;hurtFlash=.18f;if(health<=0){health=0;respawn=2.2f;SetMessage("YOU GOT FRAGGED");}}

void App::RespawnBot(Bot& b){int n=int(&b-bots.data());const V3 sp[]={{-9,0,-8},{9,0,-8},{-9,0,8},{9,0,8}};b.pos=sp[n%4];b.yaw=std::atan2(-b.pos.x,-b.pos.z);b.vel={};b.health=10;b.alive=true;b.shot=0;b.wander=0;}

bool App::Blocked(V3 p){return std::abs(p.x)>190||std::abs(p.z)>190;}

void App::MovePlayer(float dt){
        if(respawn>0){respawn-=dt;if(respawn<=0)SpawnPlayer();return;}
        V3 move{};if(inputFrame.keysDown['W'])move+=V3{std::sin(camYaw),0,-std::cos(camYaw)};if(inputFrame.keysDown['S'])move+=V3{-std::sin(camYaw),0,std::cos(camYaw)};if(inputFrame.keysDown['D'])move+=Right();if(inputFrame.keysDown['A'])move+=Right()*-1;move=Normalize(move);
        float accel=grounded?42.0f:19.0f;velocity.x+=move.x*accel*dt;velocity.z+=move.z*accel*dt;
        if(LenSq(move)<.01f){float fr=std::max(0.0f,1-(grounded?9.5f:1.4f)*dt);velocity.x*=fr;velocity.z*=fr;}
        float hs=std::sqrt(velocity.x*velocity.x+velocity.z*velocity.z);if(hs>PLAYER_SPEED){velocity.x*=PLAYER_SPEED/hs;velocity.z*=PLAYER_SPEED/hs;}
        yaw=camYaw;
        if(inputFrame.keysPressed[VK_SPACE]){if(grounded){velocity.y=9;grounded=false;doubleJump=true;}else if(doubleJump){velocity.y=8.5f;doubleJump=false;SetMessage("DOUBLE JUMP");}}
        if(hook){V3 diff=hookPoint-(player+V3{0,1,0});float d=Len(diff);if(d>hookLength){velocity+=Normalize(diff)*(27.0f*dt);float radial=Dot(velocity,Normalize(diff));if(radial<0)velocity+=Normalize(diff)*(-radial*.12f);}if(d>32)hook=false;}
        velocity.y-=23.5f*dt;
        V3 next=player;next.x+=velocity.x*dt;if(!Blocked(next))player.x=next.x;else velocity.x=0;
        next=player;next.z+=velocity.z*dt;if(!Blocked(next))player.z=next.z;else velocity.z=0;
        float oldY=player.y;player.y+=velocity.y*dt;if(player.y<=0){player.y=0;velocity.y=0;grounded=true;doubleJump=true;}else grounded=false;
        for(const Box& b:obstacles){float top=b.center.y+b.half.y;if(player.x>b.center.x-b.half.x+.35f&&player.x<b.center.x+b.half.x-.35f&&player.z>b.center.z-b.half.z+.35f&&player.z<b.center.z+b.half.z-.35f&&oldY>=top-.15f&&player.y<=top&&velocity.y<0){player.y=top;velocity.y=0;grounded=true;doubleJump=true;}}
        if(inputFrame.mouseDown[1]&&!hook){float nearest=24;V3 hit{};for(const Box& b:obstacles){float d=RayBox(camEye,aimDir,b);if(d>=.1f&&d<nearest){nearest=d;hit=camEye+aimDir*d;}}if(aimDir.y<-.03f){float t=(0-camEye.y)/aimDir.y;if(t>.5f&&t<nearest&&std::abs(camEye.x+aimDir.x*t)<190&&std::abs(camEye.z+aimDir.z*t)<190){nearest=t;hit=camEye+aimDir*t;}}if(nearest<24){hook=true;hookPoint=hit;hookLength=std::max(2.6f,Len(hit-(player+V3{0,1,0})));}}
        if(!inputFrame.mouseDown[1])hook=false;
        for(Pickup& p:pickups){if(!p.visible){p.timer-=dt;if(p.timer<=0)p.visible=true;}else if(LenSq((player+V3{0,.7f,0})-p.pos)<2.5f*2.5f){if(p.type==PickupType::WeaponItem){owns[p.weapon]=true;ammo[p.weapon]+=p.weapon==Rifle?8:(p.weapon==Grenade?6:10);SetMessage(std::string("PICKED UP ")+WeaponName(p.weapon));p.visible=false;p.timer=10;}else if(p.type==PickupType::HealthItem&&health<10){health=std::min(10.0f,health+5);SetMessage("HEALTH +5");p.visible=false;p.timer=12;}else if(p.type==PickupType::ArmorItem&&armor<10){armor=std::min(10.0f,armor+5);SetMessage("ARMOR +5");p.visible=false;p.timer=12;}}}
        if(fireCooldown>0)fireCooldown-=dt;if(inputFrame.mouseDown[0]&&fireCooldown<=0&&respawn<=0)Fire();
        hurtFlash=std::max(0.0f,hurtFlash-dt);fpsTimer+=dt;fpsFrames++;if(fpsTimer>=.5f){fps=fpsFrames/fpsTimer;fpsFrames=0;fpsTimer=0;}
    }

const char* App::WeaponName(Weapon w){switch(w){case Hammer:return "HAMMER";case Gun:return "GUN";case Shotgun:return "SHOTGUN";case Grenade:return "GRENADE";case Rifle:return "RIFLE";default:return "GUN";}}

V3 App::Muzzle() const {V3 flat=Normalize(V3{aimDir.x,0,aimDir.z});return player+V3{0,1.08f,0}+flat*.9f;}

void App::Fire(){
        Weapon w=Weapon(weapon);if(!owns[w]){SetMessage("WEAPON NOT UNLOCKED - FIND THE PICKUP");fireCooldown=.2f;return;}if(ammo[w]==0&&w!=Hammer&&w!=Gun){SetMessage("OUT OF AMMO");fireCooldown=.28f;return;}if(w!=Hammer&&w!=Gun)ammo[w]--;
        V3 origin=Muzzle(),dir=WorldAim();
        if(w==Hammer){fireCooldown=.36f;for(Bot& b:bots)if(b.alive){V3 d=b.pos+V3{0,1,0}-origin;float dist=Len(d);if(dist<2.7f&&Dot(Normalize(d),Normalize(V3{dir.x,0,dir.z}))>.12f){b.health-=2.1f;b.vel+=Normalize(V3{d.x,0,d.z})*8;if(b.health<=0){b.alive=false;b.respawn=3;kills++;SetMessage("BOT FRAGGED");}}}return;}
        if(w==Gun){fireCooldown=.22f;shots.push_back({origin,dir*34,0,1.7f,0,Gun,false});}
        if(w==Shotgun){fireCooldown=.55f;for(int i=-2;i<=2;i++){V3 d=Normalize(dir+Right()*(float(i)*.075f)+V3{0,float(i%2)*.035f,0});shots.push_back({origin,d*28,0,1.0f,0,Shotgun,false});}}
        if(w==Grenade){fireCooldown=.72f;shots.push_back({origin,dir*17+V3{0,5.0f,0},0,1.35f,0,Grenade,true});}
        if(w==Rifle){fireCooldown=.68f;float best=35;for(const Box& b:obstacles){float d=RayBox(origin,dir,b);if(d>.05f)best=std::min(best,d);}Bot* hit=nullptr;for(Bot& b:bots)if(b.alive){V3 center=b.pos+V3{0,1,0},to=center-origin;float along=Dot(to,dir);if(along>0&&along<best&&LenSq(to-dir*along)<.72f){best=along;hit=&b;}}V3 end=origin+dir*best;beams.push_back({origin,end,.12f});if(hit){hit->health-=4;if(hit->health<=0){hit->alive=false;hit->respawn=3;kills++;SetMessage("BOT FRAGGED");}}}
    }

void App::Explode(V3 at,int owner){for(Bot& b:bots)if(owner==0&&b.alive){float d=Len(b.pos+V3{0,.8f,0}-at);if(d<5.3f){b.health-=5*(1-d/6);b.vel+=Normalize(b.pos-at)*8;if(b.health<=0){b.alive=false;b.respawn=3;kills++;}}}if(owner!=0&&Len(player+V3{0,.8f,0}-at)<5.3f)TakeDamage(3.0f);}

void App::UpdateProjectiles(float dt){
        for(Beam& beam:beams)beam.life-=dt;beams.erase(std::remove_if(beams.begin(),beams.end(),[](const Beam& b){return b.life<=0;}),beams.end());
        for(auto it=shots.begin();it!=shots.end();){Projectile& p=*it;V3 old=p.pos;if(p.explosive)p.vel.y-=12*dt;p.pos+=p.vel*dt;p.life+=dt;bool remove=false;
            if(p.explosive&&p.life>=p.fuse){Explode(p.pos,p.owner);remove=true;}
            if(!remove&&!p.explosive){V3 seg=p.pos-old;float travel=Len(seg);if(travel>.0001f)for(const Box& b:obstacles){float d=RayBox(old,seg/travel,b);if(d>=0&&d<=travel){remove=true;break;}}}
            if(!remove&&p.owner==0){for(Bot& b:bots)if(b.alive){V3 c=b.pos+V3{0,1,0},seg=p.pos-old;float den=std::max(.0001f,LenSq(seg)),t=std::clamp(Dot(c-old,seg)/den,0.0f,1.0f);if(LenSq(c-(old+seg*t))<.86f*.86f){b.health-=p.weapon==Shotgun?1.2f:1;b.vel+=Normalize(seg)*3;if(b.health<=0){b.alive=false;b.respawn=3;kills++;SetMessage("BOT FRAGGED");}remove=true;break;}}}
            else if(!remove&&p.owner>0&&Len(player+V3{0,.8f,0}-p.pos)<.85f){TakeDamage(1);remove=true;}
            if(!remove&&(!p.explosive&&p.life>p.fuse||p.pos.y<.05f||std::abs(p.pos.x)>32||std::abs(p.pos.z)>32)){if(p.explosive)Explode(p.pos,p.owner);remove=true;}
            if(remove)it=shots.erase(it);else ++it;
        }
    }

void App::UpdateBots(float dt){
        // Target bots deliberately stay planted in place: they don't chase,
        // strafe, rotate toward the player, or shoot. Only the delayed respawn
        // timer advances, preserving their exact spawn point and team facing.
        for(Bot& bot:bots)if(!bot.alive){bot.respawn-=dt;if(bot.respawn<=0)RespawnBot(bot);}
        UpdateProjectiles(dt);
    }

void App::Select(int w){if(w>=0&&w<WeaponCount&&owns[w]){weapon=w;fireCooldown=.12f;}}

void App::UpdateInput(float dt){
        const auto &pressed=inputFrame.keysPressed;
        const auto &down=inputFrame.keysDown;
        if(pressed[VK_F5]){firstPerson=!firstPerson;SetMessage(firstPerson?"FIRST PERSON":"THIRD PERSON");}
        if(pressed['1'])Select(Hammer);if(pressed['2'])Select(Gun);if(pressed['3'])Select(Shotgun);if(pressed['4'])Select(Grenade);if(pressed['5'])Select(Rifle);
        if(pressed[VK_TAB])scoreboard=true;if(!down[VK_TAB])scoreboard=false;
        if(pressed[VK_ESCAPE])PostMessage(hwnd,WM_CLOSE,0,0);
        // Raw Input is relative and active whenever the game owns focus. The
        // crosshair is always the aim point, independent of mouse-button state.
        camYaw+=inputFrame.mouseDx*.004f;
        pitch=std::clamp(pitch-inputFrame.mouseDy*.003f,-.85f,.62f);
        camPitch=std::clamp(camPitch-inputFrame.mouseDy*.0025f,-.9f,.18f);
        yaw=camYaw;
        if(pressed[VK_OEM_PLUS]||pressed[VK_ADD])cameraDistance=std::max(4.5f,cameraDistance-.7f);if(pressed[VK_OEM_MINUS]||pressed[VK_SUBTRACT])cameraDistance=std::min(15.0f,cameraDistance+.7f);
        if(inputFrame.mousePressed[2]){weapon=(weapon+1)%WeaponCount;for(int i=0;i<WeaponCount;i++)if(owns[weapon])break;else weapon=(weapon+1)%WeaponCount;}
        int wheelSteps=inputFrame.wheel/WHEEL_DELTA;
        if(wheelSteps){int step=wheelSteps>0?1:-1;for(int n=0;n<std::abs(wheelSteps);n++)for(int i=0;i<WeaponCount;i++){weapon=(weapon+step+WeaponCount)%WeaponCount;if(owns[weapon])break;}}
        UpdateCamera();MovePlayer(dt);UpdateBots(dt);if(messageTime>0)messageTime-=dt;time+=dt;
    }

void App::Frame(float dt){inputFrame=input.ConsumeFrame();dt=std::clamp(dt,0.0f,.04f);UpdateInput(dt);DrawScene();}
}
