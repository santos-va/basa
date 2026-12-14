#pragma once

#include "Round.h"

namespace basa {
enum class PipeMode { Herb, Raw, Craft, Hash };

struct PipePlayer {
    PipeMode mode = PipeMode::Herb;
    int herb = 3, hash = 0, buds = 0;
    bool distracted = false;
    int highTicks = 0, headacheTicks = 0;
    bool rawPending = false;
    int signalHoldTicks = 0, signalTicks = 0;
    bool signalSent = false;
};

struct PipeState {
    // All quantities are game economy tokens; the counter on this pipe is labelled mg.
    static constexpr int OilPerUse = 2, CostOilMg = 4;
    static constexpr int HighDuration = 30 * Rate, HeadacheDuration = 15 * Rate;
    PipePlayer players[Players]{};
    int oilMg = 0;

    static PipeMode next(PipeMode mode) {
        switch (mode) {
            case PipeMode::Herb: return PipeMode::Raw;
            case PipeMode::Raw: return PipeMode::Craft;
            case PipeMode::Craft: return PipeMode::Hash;
            case PipeMode::Hash: return PipeMode::Herb;
        }
        return PipeMode::Herb;
    }
    bool canUse(int slot) const {
        const auto& p = players[slot];
        if (p.mode == PipeMode::Craft) return oilMg >= CostOilMg && p.herb > 0;
        if (p.rawPending || p.headacheTicks > 0) return false;
        switch (p.mode) {
            case PipeMode::Herb: return p.herb > 0;
            case PipeMode::Raw: return oilMg >= CostOilMg;
            case PipeMode::Hash: return p.hash > 0;
            default: return false;
        }
    }
    bool complete(int slot) {
        if (!canUse(slot)) return false;
        auto& p = players[slot];
        switch (p.mode) {
            case PipeMode::Herb:
                --p.herb;
                oilMg += OilPerUse;
                break;
            case PipeMode::Raw:
                oilMg -= CostOilMg;
                p.rawPending = true;
                break;
            case PipeMode::Craft:
                oilMg -= CostOilMg;
                --p.herb;
                ++p.hash;
                return true;
            case PipeMode::Hash:
                --p.hash;
                oilMg += OilPerUse;
                break;
        }
        p.highTicks = HighDuration;
        return true;
    }
    float toolRate(int slot) const { return players[slot].headacheTicks > 0 ? .75f : players[slot].distracted ? .90f : 1.f; }
    int signalThreshold(int slot) const { return players[slot].headacheTicks > 0 ? Rate : 24; }

    void step(int slot, bool signalHeld) {
        auto& p = players[slot];
        if (p.headacheTicks > 0) --p.headacheTicks;
        if (p.highTicks > 0 && --p.highTicks == 0 && p.rawPending) {
            p.rawPending = false;
            p.headacheTicks = HeadacheDuration;
        }

        if (p.signalTicks > 0) --p.signalTicks;
        if (!signalHeld) {
            p.signalHoldTicks = 0;
            p.signalSent = false;
        } else if (!p.signalSent && ++p.signalHoldTicks >= signalThreshold(slot)) {
            p.signalTicks = 3 * Rate;
            p.signalSent = true;
        }
    }
};
}
