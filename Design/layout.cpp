#include "../Source/Basa/Round.h"
#include <cstdio>
int main(){
    using namespace basa;
    Round r;r.patrol();
    printf("{\"blocks\":[");
    for(int i=0;i<Boxes;i++){
        auto b=Map[i];printf("%s[%g,%g,%g,%g,%g,%d]",i?",":"",b.x,b.z,b.w,b.d,b.h,b.type);
    }
    printf("],\"loot\":[");
    for(int i=0;i<Caches;i++)printf("%s[%g,%g]",i?",":"",Loot[i].x,Loot[i].z);
    printf("],\"spawn\":[[%g,%g],[%g,%g]],\"exit\":[%g,%g],\"bots\":[",
           r.p[0].x,r.p[0].z,r.p[1].x,r.p[1].z,Exit.x,Exit.z);
    for(int i=0;i<Patrols;i++)printf("%s[%g,%g]",i?",":"",r.bots[i].x,r.bots[i].z);
    puts("]}");
}
