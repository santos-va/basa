#include "../Source/Basa/Round.h"
#include <cstdio>
#include <cassert>
#include <cmath>
#include <initializer_list>
using namespace basa;
void go(Round& r,int i,Point to,int key=0){
    Person& a=r.p[i];
    int n=0;
    while(dist(a.x,a.z,to.x,to.z)>.01){
        float x=to.x-a.x,z=to.z-a.z,s=std::sqrt(x*x+z*z);
        Pad v[2]{};v[i]={x/s,z/s,0,0,(r.target(i)>=0)?Stun:(a.alert>.74 && !a.smoke)?Smoke:0};r.step(v);
        ++n;
        assert(n<500 && !r.result && a.shield<2.95f);
    }
    Pad v[2]{};v[i].keys=key;r.step(v);
}
int main(){
for(bool station:{false,true}) for(bool c:{false,true}){
    Round r;r.coop=c;r.station=station;
    go(r,0,{-1.9f,7});go(r,0,{-10,7});go(r,0,Loot[0],Use);
    go(r,0,{-10,-8});go(r,0,{-7,-9});go(r,0,Loot[3],Use);
    go(r,0,{-6,-16});
    if(c){
        go(r,1,{1.9f,7});go(r,1,{10,7});go(r,1,Loot[1],Use);
        go(r,1,{10,-8});go(r,1,{7,-9});go(r,1,Loot[4],Use);go(r,1,{12,-16});
    }
    go(r,0,{-5,-10});go(r,0,{-5,-4});go(r,0,Loot[2],Use);
    go(r,0,{0,-11});go(r,0,{-4,-11});go(r,0,{-4,-16});go(r,0,Exit,Use);
    if(c)go(r,1,Exit,Use);
    assert(r.result==(c?3:1));
    printf("PASS station=%d coop=%d ticks=%d\n",station,c,r.tick);
}}
