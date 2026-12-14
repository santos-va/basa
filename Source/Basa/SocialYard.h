#pragma once
#include "PipeState.h"

namespace basa {
enum class YardEvent { None, Found, Empty, NoGuest, Accepted, Refused, Shared, Offended, NoStock };
struct YardPlayer {
    YardEvent event=YardEvent::None;
    unsigned eventSerial=0;
    int messageTicks=0, inviteGuest=-1, inviteTicks=0, angryTicks=0, offendedGuest=-1;
    unsigned witnesses=0;
    int tolerance=0, urgeTicks=0, toleranceClock=0;
    bool craving() const { return tolerance>0 && urgeTicks==0; }
    void say(YardEvent e) { event=e;++eventSerial;messageTicks=3*Rate; }
};

struct SocialYard {
    static constexpr int Stashes=3;
    inline static constexpr int DropLegs[Stashes]={0,3,7};
    inline static constexpr Point Spots[Stashes]={YardWalk::Route[DropLegs[0]],YardWalk::Route[DropLegs[1]],YardWalk::Route[DropLegs[2]]};
    int stock[Stashes]={-1,-1,-1};
    YardPlayer players[Players]{};
    bool started=false;

    int nearbySpot(const Round& game,int slot) const {
        const auto& p=game.p[slot];
        for(int s=0;s<Stashes;++s) {
            const Point at=Spots[s];
            if(dist(p.x,p.z,at.x,at.z)<sq(1.45f) && game.clear(p.x,p.z,at.x,at.z))return s;
        }
        return -1;
    }
    static bool inSight(const Round& game,int slot,int npc,float range) {
        const auto& p=game.p[slot];const auto& guest=game.bots[npc];
        return dist(p.x,p.z,guest.x,guest.z)<sq(range) && game.clear(p.x,p.z,guest.x,guest.z);
    }
    int nearbyGuest(const Round& game,int slot) const {
        int nearest=-1;float best=sq(3.2f);
        const auto& p=game.p[slot];
        for(int npc=1;npc<Patrols;++npc) {
            const auto& guest=game.bots[npc];
            const float distance=dist(p.x,p.z,guest.x,guest.z);
            if(distance<best && inSight(game,slot,npc,3.2f)) { nearest=npc;best=distance; }
        }
        return nearest;
    }
    void advance(const Round& game,PipeState& pipe) {
        if(!started) {
            for(auto& p:pipe.players)p.herb=1;
            started=true;
        }
        for(int s=0;s<Stashes;++s) {
            if(stock[s]<0 && dist(game.bots[0].x,game.bots[0].z,Spots[s].x,Spots[s].z)<sq(.15f))
                stock[s]=1;
        }
        for(int i=0;i<Players;++i) {
            auto& p=players[i];
            if(p.messageTicks>0 && --p.messageTicks==0)p.event=YardEvent::None;
            if(p.angryTicks>0 && --p.angryTicks==0) {p.offendedGuest=-1;p.witnesses=0;}
            if(p.inviteTicks>0 && --p.inviteTicks==0)p.inviteGuest=-1;
            if(p.urgeTicks>0)--p.urgeTicks;
            if(p.tolerance>0 && !pipe.players[i].highTicks && ++p.toleranceClock>=48*Rate) {
                --p.tolerance;p.toleranceClock=0;
            }
            pipe.players[i].distracted=p.craving();
        }
    }
    void search(const Round& game,PipeState& pipe,int slot) {
        auto& p=players[slot];const int site=nearbySpot(game,slot);
        if(site<0 || stock[site]!=1) { p.say(YardEvent::Empty);return; }
        --stock[site];++pipe.players[slot].buds;p.say(YardEvent::Found);
    }
    void offer(const Round& game,int slot) {
        auto& p=players[slot];const int guest=nearbyGuest(game,slot);
        if(guest<0) { p.say(YardEvent::NoGuest);return; }
        const auto& other=players[1-slot];
        if((p.angryTicks>0 && (p.witnesses & (1u<<guest))) || (other.inviteTicks>0 && other.inviteGuest==guest)) {
            p.say(YardEvent::Refused);return;
        }
        p.inviteGuest=guest;p.inviteTicks=12*Rate;p.say(YardEvent::Accepted);
    }
    bool canSmoke(const Round& game,int slot) const {
        const auto& p=players[slot];
        for(int npc=1;npc<Patrols;++npc)
            if((p.witnesses & (1u<<npc)) && inSight(game,slot,npc,4.5f))return false;
        return true;
    }
    void smoked(const Round& game,int slot) {
        auto& p=players[slot];
        p.tolerance=p.tolerance<3?p.tolerance+1:3;
        p.toleranceClock=0;p.urgeTicks=(52-5*p.tolerance)*Rate;
        const bool shared=p.inviteTicks>0 && p.inviteGuest>=1 && inSight(game,slot,p.inviteGuest,4.5f);
        p.inviteTicks=0;p.inviteGuest=-1;
        if(shared) {p.say(YardEvent::Shared);return;}
        for(int npc=1;npc<Patrols;++npc)if(inSight(game,slot,npc,4.5f)) {
            p.offendedGuest=npc;p.witnesses|=1u<<npc;p.angryTicks=12*Rate;p.say(YardEvent::Offended);
        }
    }
};
}
