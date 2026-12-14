#include "../Source/Basa/Round.h"
#include <cassert>
#include <cstdio>
#include <chrono>
#include <algorithm>
#include <vector>
using namespace basa;
void step(Round& r,int a=0,int b=0){
    Pad input[2]{};input[0].keys=a;input[1].keys=b;r.step(input);
}
void place(Person& p,Point pos){p.x=pos.x;p.z=pos.z;}
void collect(Round& r,int who,int item){
    place(r.p[who],Loot[item]);step(r);step(r,who?0:Use,who?Use:0);
    assert(r.owner[item]==who+1);
}
int main(){
    Round r;
    Pad walk[2]={{0,-1,0},{1,0,0}};
    for(int t=0;t<70;t++)r.step(walk);
    assert(r.p[0].z<11 && r.p[0].x==-1.25f && r.p[0].facingZ==-1);
    assert(r.p[1].x>6 && r.p[1].z==16 && r.p[1].facingX==1);
    step(r);
    assert(r.p[1].facingX==1 && r.p[1].facingZ==0);
    r=Round{};r.station=true;
    for(int t=0;t<350;t++)step(r,Jump);
    assert(r.p[0].y==0);
    r.tick=500;step(r);step(r,Jump);
    for(int t=0;t<40;t++)step(r);
    assert(r.low() && r.p[0].y>2.4f);
    r.station=false;assert(!r.low());
    r=Round{};place(r.p[0],{-1.8f,14});place(r.p[1],{-1.8f,14});
    step(r,Use,Use);assert((r.p[0].locker>=0)!=(r.p[1].locker>=0));
    int hiding=r.p[0].locker>=0?0:1;float x=r.p[hiding].x;
    r.step(walk);assert(r.p[hiding].x==x);step(r,Use,Use);assert(r.p[hiding].locker<0);
    r=Round{};place(r.p[0],{0,15});place(r.p[1],{1,15});step(r,Stun);
    assert(r.p[1].stunned==0);r.coop=false;step(r);step(r,Stun);
    assert(r.p[1].stunned>1.9f);for(int t=0;t<130;t++)step(r);
    assert(r.p[1].stunned==0 && r.target(0)==-1);
    r.p[1].shield=0;r.bots[0]={1,11.8f};assert(r.target(0)==-1);
    r.bots[0].disabled=2;assert(r.target(0)==Patrols);
    step(r,Stun,Smoke);assert(r.p[1].stunned==0 && r.p[1].smoke>0);
    assert(!r.clear(0,15,1,15));assert(wallBetween(0,2,0,-2));
    for(int t=0;t<246;t++)step(r);
    assert(r.clear(0,15,1,15) && r.p[1].smoke>0);
    r=Round{};r.patrol();place(r.p[0],{r.bots[0].x,2});
    step(r,Stun);assert(r.bots[0].disabled>4);
    float pos=r.bots[0].x;for(int t=0;t<302;t++)step(r);
    assert(r.bots[0].disabled==0 && sq(r.bots[0].x-pos)<.1f);
    r=Round{};place(r.p[0],{-4,2});
    for(int t=0;t<110;t++)step(r);
    assert(r.p[0].z==16 && r.p[0].shield>0);
    r=Round{};place(r.p[0],Loot[1]);place(r.p[1],Loot[1]);step(r,Use,Use);
    assert(r.p[0].score+r.p[1].score==1);
    for(bool station:{false,true}){
        r=Round{};r.station=station;
        for(int i=0;i<5;i++)collect(r,i%2,i);
        place(r.p[0],Exit);place(r.p[1],Exit);step(r);step(r,Use);
        assert(!r.result && r.p[0].done);step(r,0,Use);assert(r.result==3);
        r=Round{};r.coop=false;r.station=station;
        for(int i=0;i<3;i++)collect(r,1,i);
        place(r.p[1],Exit);step(r);step(r,0,Use);assert(r.result==2);
    }
    r=Round{};r.tick=179*Rate;for(int t=0;t<60;t++)step(r);assert(r.result==5);
    r=Round{};r.coop=false;r.tick=180*Rate-1;step(r);assert(r.result==4);
    r=Round{};r.coop=false;r.p[0].score=1;r.tick=180*Rate-1;step(r);assert(r.result==1);
    puts("PASS: pads, gravity, collision, lockers, stun, smoke, patrol, pickups, exit, timeout");
    unsigned seed=90210;
    auto next=[&](){seed=1664525u*seed+1013904223u;return seed;};
    using Clock=std::chrono::steady_clock;
    for(int run=0;run<3;run++){
        std::vector<double> timings;timings.reserve(3600);
        r=Round{};r.coop=false;seed=90210;
        for(int t=0;t<3600;t++){
            Pad inputs[2]{};
            for(auto& k:inputs){
                k.x=(next()&1)?1:-1;k.z=float((next()>>16)%101)/50-1;
                k.keys=(next()%37==0)?Jump:(next()%101==0)?Smoke:0;
            }
            const auto start=Clock::now();r.step(inputs);
            timings.push_back(std::chrono::duration<double,std::micro>(Clock::now()-start).count());
            for(auto& a:r.p){
                assert(sq(a.x)<=256 && sq(a.z)<=324);
                for(auto& b:Map)assert(a.y+.001f>=b.h || !inside(b,a.x,a.z,.319f));
            }
        }
        std::sort(timings.begin(),timings.end());
        printf("run %d: p50/p95/p99 %.3f %.3f %.3f us/tick\n",run+1,timings[1800],timings[3420],timings[3564]);
    }
}
