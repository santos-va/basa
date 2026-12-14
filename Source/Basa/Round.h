#pragma once
#include "DoorGeometry.h"
#include "WorldContact.h"

// Portable simulation. Metres, seconds, Y up. The host samples both pads before each tick.
namespace basa {
constexpr int Players=2, Patrols=4, Caches=5, Rate=60;
constexpr float Dt=1.f/Rate;
constexpr float PatrolRadius=4.5f;
inline float sq(float x){return x*x;}
inline float dist(float x,float z,float a,float b){return sq(x-a)+sq(z-b);}
inline float clamp(float x,float a,float b){return x<a?a:x>b?b:x;}
struct Box {float x,z,w,d,h; int type;};
enum { Wall, Cargo, Locker, Arch };
constexpr Box Map[]={
    {-16.3f,0,.6f,37,5,Wall},{16.3f,0,.6f,37,5,Wall},
    {0,-18.3f,32,.6f,5,Wall},{0,18.3f,32,.6f,5,Wall},
    {-10,9,12,2,6,Arch},{10,9,12,2,6,Arch},
    {-3.4f,14,2,2,2.4f,Locker},{3.4f,14,2,2,2.4f,Locker},
    {-6,5,4,2,2.1f,Cargo},{6,5,4,2,2.1f,Cargo},
    {-13,2,2,2,2.4f,Locker},{13,2,2,2,2.4f,Locker},
    {0,0,4,2,2.1f,Cargo},{-8,-4,2,4,2.1f,Cargo},{8,-4,2,4,2.1f,Cargo},
    {-3,-8,2,2,2.4f,Locker},{3,-8,2,2,2.4f,Locker},
    {-11,-12,4,2,2.1f,Cargo},{11,-12,4,2,2.1f,Cargo},
    {0,-13,4,1,2.1f,Cargo}
};
constexpr int Boxes=sizeof(Map)/sizeof(Box);
struct Point {float x,z;};
// The hider retraces this path, crossing the arch through the center opening.
struct YardWalk {
    inline static constexpr Point Route[]={{.6f,12.4f},{1.4f,7.3f},{2.8f,3.0f},{-4.8f,2.4f},{-5.7f,-1.6f},{-5.7f,-6.f},{-1.6f,-6.f},{1.6f,-10.7f}};
    static constexpr int LegTicks=5*Rate;
    static constexpr int Legs=int(sizeof(Route)/sizeof(Route[0]))-1;
    static Point routePosition(int tick) {
        const int cycle=tick%(2*Legs*LegTicks);
        const int forward=cycle<=Legs*LegTicks?cycle:2*Legs*LegTicks-cycle;
        if(forward==Legs*LegTicks)return Route[Legs];
        const int leg=forward/LegTicks;
        const float u=float(forward%LegTicks)/LegTicks;
        return {Route[leg].x+(Route[leg+1].x-Route[leg].x)*u,
                Route[leg].z+(Route[leg+1].z-Route[leg].z)*u};
    }
    static Point guestPosition(int guest,int tick) {
        const int phase=(tick+guest*71)%(12*Rate);
        const float u=float(phase<=6*Rate?phase:12*Rate-phase)/(6*Rate);
        if(guest==1)return {4.65f+.65f*u,10.8f+1.55f*u};
        if(guest==2)return {-10.8f+6.f*u,.7f};
        return {4.f+5.f*u,-10.f};
    }
};

constexpr Point Loot[]={{-10,5},{10,5},{0,-4},{-7,-14},{7,-14}};
constexpr Point Exit={0,-17};
enum Key {Use=1,Smoke=2,Stun=4,Jump=8};
enum Action {None,Take,Hide,Leave,Finish,Wait};
struct Pad {float x,z; int keys;};
struct Person {
    float x,z,y=0,vy=0,facingX=0,facingZ=-1;
    float alert=0,smoke=0,stunned=0,shield=0;
    int score=0,locker=-1,previous=0;
    bool done=false;
};
struct Cloud {float x=0,z=0,left=0;};
struct Drone {float x=0,z=0,disabled=0;int paused=0;};
inline bool inside(const Box& b,float x,float z,float r=0){
    return x>b.x-b.w*.5f-r && x<b.x+b.w*.5f+r && z>b.z-b.d*.5f-r && z<b.z+b.d*.5f+r;
}
inline bool slab(float p,float v,float lo,float hi,float& enter,float& leave){
    if(sq(v)<1e-10f) return p>=lo && p<=hi;
    float a=(lo-p)/v,b=(hi-p)/v;
    if(a>b){float tmp=a;a=b;b=tmp;}
    if(a>enter)enter=a;
    if(b<leave)leave=b;
    return enter<=leave;
}
inline bool wallBetween(float x,float z,float u,float v,float height=0,float r=0){
    for(auto& b:Map){
        if(b.h<height)continue;
        float a=0,c=1;
        if(slab(x,u-x,b.x-b.w*.5f-r,b.x+b.w*.5f+r,a,c) &&
           slab(z,v-z,b.z-b.d*.5f-r,b.z+b.d*.5f+r,a,c))return true;
    }
    return false;
}
struct Round {
    bool coop=true,station=false, hasStreetDoor=false, streetDoorOpen=false, socialYard=false;
    int tick=0,result=0; // 1/2 player, 3 team, 4 draw
    Person p[Players]={{-1.25f,16},{1.25f,16}};
    Drone bots[Patrols]{};
    Cloud fog[Players]{};
    int owner[Caches]{};
    WorldContact contacts[Players]{};
    bool pushingSolid[Players]{};
    bool low() const {return station && tick%(14*Rate)>=8*Rate;}
    int remaining(int i) const {
        return coop?Caches-p[0].score-p[1].score:3-p[i].score;
    }
    bool obscured(float x,float z,float u,float v) const {
        for(auto& f:fog)if(f.left>0){
            float a=clamp(((f.x-x)*(u-x)+(f.z-z)*(v-z))/(dist(x,z,u,v)+.0001f),0,1);
            if(dist(f.x,f.z,x+a*(u-x),z+a*(v-z))<sq(3.2f))return true;
        }
        return false;
    }
    bool roomBetween(float x,float z,float u,float v) const {
        return hasStreetDoor && !station && DoorGeometry::hits(streetDoorOpen,[&](float l,float r,float back,float front){
            float enter=0, leave=1;
            return slab(x,u-x,l,r,enter,leave) && slab(z,v-z,back,front,enter,leave);
        });
    }
    bool roomBlocks(float x,float z) const {
        constexpr float radius=.32f;
        return hasStreetDoor && !station && DoorGeometry::hits(streetDoorOpen,[&](float l,float r,float back,float front){
            return x>l-radius && x<r+radius && z>back-radius && z<front+radius;
        });
    }
    bool clear(float x,float z,float u,float v) const {
        return !roomBetween(x,z,u,v) && !obscured(x,z,u,v) && !wallBetween(x,z,u,v);
    }
    void patrol(){
        for(int i=0;i<Patrols;i++){
            auto& d=bots[i];
            if(socialYard && !station) {
                const Point position=i==0?YardWalk::routePosition(tick):YardWalk::guestPosition(i,tick);
                d.x=position.x;d.z=position.z;continue;
            }
            d.disabled=clamp(d.disabled-Dt,0,10);
            if(d.disabled>0){d.paused++;continue;}
            // Triangular paths confined to open corridors. Pause a disabled patrol in place.
            float t=(tick-d.paused+i*157)%(12*Rate)*Dt;
            if(t>6)t=12-t;
            float a=t/3-1;
            if(i<2){d.x=(i?1:-1)*(6.5f+a*5); d.z=2;}
            else if(i==2){d.x=13*a; d.z=-10;}
            else {d.x=5*a; d.z=-15.5f;}
        }
    }
    bool available(int i) const {return !p[i].done && p[i].locker<0 && p[i].stunned<=0;}
    bool alone(float x,float z,int except,int actor) const {
        for(int j=0;j<Patrols;j++){
            auto& d=bots[j];
            if(j!=except && d.disabled<=0 && dist(x,z,d.x,d.z)<25 && clear(x,z,d.x,d.z))return false;
        }
        auto& other=p[1-actor];
        return except==Patrols || coop || !available(1-actor) || dist(x,z,other.x,other.z)>=25
            || !clear(x,z,other.x,other.z);
    }
    int target(int i) const {
        if(!available(i))return -1;
        auto& a=p[i];auto& b=p[1-i];
        if(!coop && available(1-i) && b.shield<=0 && dist(a.x,a.z,b.x,b.z)+sq(a.y-b.y)<4 &&
           clear(a.x,a.z,b.x,b.z) && alone(b.x,b.z,Patrols,i))return Patrols;
        if(socialYard && !station)return -1;
        for(int j=0;j<Patrols;j++){
            auto& d=bots[j];
            if(d.disabled<=0 && dist(a.x,a.z,d.x,d.z)+sq(a.y)<4 && clear(a.x,a.z,d.x,d.z)
               && alone(d.x,d.z,j,i))return j;
        }
        return -1;
    }
    int action(int i,int& id) const {
        auto& a=p[i];id=-1;
        if(a.done || a.stunned>0 || a.y>.35f)return None;
        if(a.locker>=0)return Leave;
        if(remaining(i)<=0 && dist(a.x,a.z,Exit.x,Exit.z)<5)return Finish;
        for(int j=0;j<Caches;j++)if(!owner[j] && dist(a.x,a.z,Loot[j].x,Loot[j].z)<4 &&
            !wallBetween(a.x,a.z,Loot[j].x,Loot[j].z)){id=j;return Take;}
        for(int j=0;j<Boxes;j++)if(Map[j].type==Locker && inside(Map[j],a.x,a.z,1.1f)){
            id=j;return p[1-i].locker==j?Wait:Hide;
        }
        return None;
    }
    void move(Person& a,float dx,float dz){
        float floor=0;
        for(auto& b:Map)if(a.y<b.h-.001f && inside(b,a.x+dx,a.z,.32f)){dx=0;break;}
        if(roomBlocks(a.x+dx,a.z)) dx=0;
        a.x+=dx;
        for(auto& b:Map)if(a.y<b.h-.001f && inside(b,a.x,a.z+dz,.32f)){dz=0;break;}
        if(roomBlocks(a.x,a.z+dz)) dz=0;
        a.z+=dz;
        for(auto& b:Map)if(inside(b,a.x,a.z,.32f) && b.h>floor)floor=b.h;
        a.vy-=(low()?5.f:16.f)*Dt;
        a.y+=a.vy*Dt;
        if(a.y<floor){a.y=floor;a.vy=0;}
        if(a.y>3.1f){a.y=3.1f;a.vy=0;}
    }
    void step(const Pad (&pads)[2]){
        for(auto& contact:contacts) contact=WorldContact::None;
        if(result)return;
        tick++;patrol();
        int pressed[2],act[2],id[2],hit[2];
        for(auto& f:fog)f.left=clamp(f.left-Dt,0,5);
        for(int i=0;i<2;i++){
            auto& a=p[i];auto& k=pads[i];
            pressed[i]=k.keys&~a.previous;a.previous=k.keys;
            a.stunned=clamp(a.stunned-Dt,0,5);
            a.shield=clamp(a.shield-Dt,0,8);
            a.smoke=clamp(a.smoke-Dt,0,12);
            if(a.done || a.stunned>0 || a.locker>=0){pushingSolid[i]=false;continue;}
            if((pressed[i]&Jump) && a.vy==0)a.vy=6;
            // Both inputs use the axes of the shared view: +x right, -z up.
            if(k.x!=0 || k.z!=0){a.facingX=k.x;a.facingZ=k.z;}
            const float speed=4.8f*Dt/clamp(__builtin_sqrtf(sq(k.x)+sq(k.z)),1,2);
            const float x=a.x, z=a.z, fallSpeed=-a.vy;
            move(a,k.x*speed,k.z*speed);
            const bool blocked=(sq(k.x)>.04f && a.x==x) || (sq(k.z)>.04f && a.z==z);
            if(blocked && !pushingSolid[i]) recordContact(contacts[i],WorldContact::Bump);
            pushingSolid[i]=blocked;
            if(fallSpeed>1.8f && a.vy==0) recordContact(contacts[i],WorldContact::Land);
            if((pressed[i]&Smoke) && a.smoke<=0){fog[i]={a.x,a.z,4};a.smoke=12;recordContact(contacts[i],WorldContact::SmokeReleased);}
        }
        // Resolve commands from the same world snapshot. Alternate priority on exact ties.
        for(int i=0;i<2;i++){
            act[i]=action(i,id[i]);hit[i]=(pressed[i]&Stun)?target(i):-1;
        }
        for(int j=0;j<2;j++){
            int i=(j+tick)%2;auto& a=p[i];
            if(a.done || a.stunned>0)continue;
            if(hit[i]==Patrols){
                p[1-i].stunned=2;p[1-i].shield=6;
                recordContact(contacts[i],WorldContact::StunDealt);
                recordContact(contacts[1-i],WorldContact::StunReceived);
                continue;
            }
            if(hit[i]>=0){
                if(bots[hit[i]].disabled<=0) recordContact(contacts[i],WorldContact::StunDealt);
                bots[hit[i]].disabled=5;continue;
            }
            if(pressed[i]&Use)switch(act[i]){
                case Take:
                    if(!owner[id[i]]){
                        owner[id[i]]=i+1;a.score++;
                        recordContact(contacts[i],WorldContact::ModuleTaken);
                    } else recordContact(contacts[i],WorldContact::Blocked);
                    break;
                case Hide:
                    if(p[1-i].locker!=id[i]){
                        a.locker=id[i];recordContact(contacts[i],WorldContact::Hidden);
                    } else recordContact(contacts[i],WorldContact::Blocked);
                    break;
                case Leave:
                    a.locker=-1;recordContact(contacts[i],WorldContact::LeftLocker);break;
                case Finish:
                    a.done=true;recordContact(contacts[i],WorldContact::ExitReached);break;
                case Wait: recordContact(contacts[i],WorldContact::Blocked);break;
                default:break;
            }
        }
        for(auto& a:p){
            bool seen=false;
            if((!socialYard || station) && !a.done && a.locker<0 && a.shield<=0)for(auto& d:bots){
                if(d.disabled<=0 && dist(d.x,d.z,a.x,a.z)<sq(PatrolRadius) &&
                   !roomBetween(a.x,a.z,d.x,d.z) && !obscured(a.x,a.z,d.x,d.z) && !wallBetween(a.x,a.z,d.x,d.z,a.y)){
                    seen=true;break;
                }
            }
            a.alert=clamp(a.alert+Dt*(seen?.56f:-.85f),0,1);
            if(a.alert>=1){
                recordContact(contacts[&a-p],WorldContact::Caught);
                a.x=(&a==p?-1.25f:1.25f);a.z=16;a.y=a.vy=a.alert=0;a.shield=3;
            }
        }
        if(coop){if(p[0].done && p[1].done)result=3;}
        else if(p[0].done || p[1].done)result=p[0].done?1:2;
        if(!result && tick>=180*Rate)result=coop?5:p[0].score==p[1].score?4:p[0].score>p[1].score?1:2;
    }
};
}
