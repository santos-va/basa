#include "../Source/Basa/Round.h"
using namespace basa;
static Round game;
static Pad input[2];
static float snapshot[256];
#define API extern "C" __attribute__((visibility("default")))
API void reset(int coop,int station){
    game=Round{};game.coop=coop;game.station=station;game.patrol();
}
API void advance(float x,float z,float r,float t,int k,float u,float v,float s,float w,int l){
    input[0]={x,z,r,t,k};input[1]={u,v,s,w,l};
    game.step(input);
}
API const Box* layout(){return Map;}
API int countBoxes(){return Boxes;}
API float* readWorld(){
    float* f=snapshot;
    *f++=game.tick;*f++=game.result;*f++=game.low();
    for(int i=0;i<2;i++){
        auto& a=game.p[i];int id;
        *f++=a.x;*f++=a.z;*f++=a.y;*f++=a.yaw;*f++=a.pitch;
        *f++=a.alert;*f++=a.smoke;*f++=a.stunned;*f++=a.score;
        *f++=a.locker;*f++=a.third;*f++=a.done;*f++=game.action(i,id);
        *f++=game.target(i);*f++=game.remaining(i);
        *f++=game.obscured(a.x,a.z,a.x,a.z);
        float len=0;
        if(a.third)for(int j=1;j<=16;j++){
            float s=j*.2f;
            if(wallBetween(a.x,a.z,a.x-__builtin_sinf(a.yaw)*s,a.z+__builtin_cosf(a.yaw)*s,a.y,.14f))break;
            len=s;
        }
        *f++=len;
    }
    for(auto& d:game.bots){*f++=d.x;*f++=d.z;*f++=d.disabled;}
    for(auto& c:game.fog){*f++=c.x;*f++=c.z;*f++=c.left;}
    for(int i=0;i<Caches;i++){*f++=Loot[i].x;*f++=Loot[i].z;*f++=game.owner[i];}
    *f++=Exit.x;*f++=Exit.z;
    return snapshot;
}
