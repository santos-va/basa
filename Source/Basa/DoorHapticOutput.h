#pragma once

#include "CoreMinimal.h"

class APlayerController;

// Game-thread output for the local controller interacting with the world.
class FDoorHapticOutput
{
public:
    void Update(int32 ControllerSlot, float GreenStart, float GreenEnd, APlayerController* Player);
    void ReleaseResistance();
    void Pulse(float Low, float High, int32 Milliseconds);
    void Reset();

private:
    uint32 DeviceId = 0;
    int32 FirstZone = INDEX_NONE;
    int32 LastZone = INDEX_NONE;
    bool bResistance = false;
    TWeakObjectPtr<APlayerController> Controller;
    uint64 LowHandle = 0, HighHandle = 0;
    bool bEffectUnavailable = false;
};
