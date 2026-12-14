#include "../Source/Basa/Round.h"
using namespace basa;
static Round game;
static float snapshot[256];
#define API extern "C" __attribute__((visibility("default")))
API void reset(int coop,int station){
    game=Round{};game.coop=coop;game.station=station;game.patrol();
}
API int advance(float x0,float z0,int keys0,float x1,float z1,int keys1){
    const Pad input[2]={{x0,z0,keys0},{x1,z1,keys1}};
    game.step(input);
    return int(game.contacts[0]) | (int(game.contacts[1]) << 8);
}
API const float* contactPulse(int contact){
    static float values[3];
    const auto pulse=worldContactPulse(WorldContact(contact));
    values[0]=pulse.low;values[1]=pulse.high;values[2]=float(pulse.milliseconds);
    return values;
}
API const Box* layout(){return Map;}
API int countBoxes(){return Boxes;}
API float* readWorld(){
    float* f=snapshot;
    *f++=game.tick;*f++=game.result;*f++=game.low();
    for(int i=0;i<2;i++){
        auto& a=game.p[i];int id;
        *f++=a.x;*f++=a.z;*f++=a.y;*f++=a.facingX;*f++=a.facingZ;
        *f++=a.alert;*f++=a.smoke;*f++=a.stunned;*f++=a.score;
        *f++=a.locker;*f++=a.done;*f++=game.action(i,id);
        *f++=game.target(i);*f++=game.remaining(i);
        *f++=game.obscured(a.x,a.z,a.x,a.z);
    }
    for(auto& d:game.bots){*f++=d.x;*f++=d.z;*f++=d.disabled;}
    for(auto& c:game.fog){*f++=c.x;*f++=c.z;*f++=c.left;}
    for(int i=0;i<Caches;i++){*f++=Loot[i].x;*f++=Loot[i].z;*f++=game.owner[i];}
    *f++=Exit.x;*f++=Exit.z;
    return snapshot;
}
