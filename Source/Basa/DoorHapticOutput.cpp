#include "DoorHapticOutput.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#if PLATFORM_LINUX
#include <SDL3/SDL_gamepad.h>

namespace
{
// SDL's PS5 effect payload excludes the USB/Bluetooth transport framing.
// Only the two trigger-valid bits are set; SDL owns LEDs, audio and rumble.
bool SetTriggerZones(SDL_Gamepad* Pad, int32 FirstZone, int32 LastZone)
{
    uint8 Effect[47]{};
    Effect[0] = 0x0c;
    uint8* Right = Effect + 10;
    if (FirstZone == INDEX_NONE)
    {
        Right[0] = 0x05; // Off
    }
    else
    {
        Right[0] = 0x21; // Ten individually programmable resistance zones
        uint16 Active = 0;
        uint32 Forces = 0;
        for (int32 Zone = FirstZone; Zone < 10; ++Zone)
        {
            Active |= uint16(1u << Zone);
            // Moderate resistance in the band; firmer after overshooting.
            const uint32 Strength = Zone <= LastZone ? 3u : 5u;
            Forces |= (Strength - 1u) << (3 * Zone);
        }
        Right[1] = uint8(Active);
        Right[2] = uint8(Active >> 8);
        for (int32 Byte = 0; Byte < 4; ++Byte)
            Right[3 + Byte] = uint8(Forces >> (8 * Byte));
    }
    FMemory::Memcpy(Effect + 21, Right, 11);
    return SDL_SendGamepadEffect(Pad, Effect, sizeof(Effect));
}
}
#endif

void FDoorHapticOutput::Update(int32 ControllerSlot, float GreenStart, float GreenEnd, APlayerController* Player)
{
    if (Controller.Get() != Player)
        Reset();
    Controller = Player;
#if PLATFORM_LINUX
    SDL_Gamepad* Pad = SDL_GetGamepadFromPlayerIndex(ControllerSlot);
    const uint32 Id = Pad ? SDL_GetGamepadID(Pad) : 0;
    if (Id != DeviceId)
    {
        Reset();
        Controller = Player;
        DeviceId = Id;
    }
    if (GreenStart < 0.f)
    {
        ReleaseResistance();
        return;
    }
    if (!Pad || bEffectUnavailable || SDL_GetRealGamepadType(Pad) != SDL_GAMEPAD_TYPE_PS5)
        return;

    const int32 First = FMath::Clamp(FMath::RoundToInt(GreenStart * 10.f), 0, 9);
    const int32 Last = FMath::Clamp(FMath::RoundToInt(GreenEnd * 10.f) - 1, First, 9);
    if (FirstZone == First && LastZone == Last)
        return;
    if (SetTriggerZones(Pad, First, Last))
    {
        if (!bResistance)
            UE_LOG(LogTemp, Display, TEXT("BASA touch: adaptive trigger output accepted on SDL pad %u"), Id);
        bResistance = true;
        FirstZone = First;
        LastZone = Last;
    }
    else
    {
        bEffectUnavailable = true;
        UE_LOG(LogTemp, Warning, TEXT("BASA touch: adaptive trigger output unavailable on SDL pad %u (%s); using rumble cues"),
            Id, UTF8_TO_TCHAR(SDL_GetError()));
    }
#endif
}

void FDoorHapticOutput::Pulse(float Low, float High, int32 Milliseconds)
{
    APlayerController* Player = Controller.Get();
    if (!Player || Milliseconds <= 0)
        return;
    // LinuxApplication submits UE's current mixer levels to SDL every frame.
    // Contribute our timed pulses there so that input polling preserves them.
    // UE advances the timer before applying the first sample. Account for
    // that tick so a 30 ms click is still delivered at a steady 30 fps.
    const float MixerTick = FMath::Min(Player->GetWorld()->GetDeltaSeconds(), .1f);
    const float Seconds = Milliseconds / 1000.f + MixerTick;
    LowHandle = Player->PlayDynamicForceFeedback(Low, Seconds, true, false, true, false,
        EDynamicForceFeedbackAction::Start, LowHandle);
    HighHandle = Player->PlayDynamicForceFeedback(High, Seconds, false, true, false, true,
        EDynamicForceFeedbackAction::Start, HighHandle);
}

void FDoorHapticOutput::ReleaseResistance()
{
    if (!bResistance) return;
#if PLATFORM_LINUX
    if (SDL_Gamepad* Pad = DeviceId ? SDL_GetGamepadFromID(DeviceId) : nullptr)
    {
        if (!SetTriggerZones(Pad, INDEX_NONE, INDEX_NONE))
            UE_LOG(LogTemp, Warning, TEXT("BASA touch: adaptive trigger reset failed (%s)"), UTF8_TO_TCHAR(SDL_GetError()));
    }
#endif
    FirstZone = LastZone = INDEX_NONE;
    bResistance = false;
}

void FDoorHapticOutput::Reset()
{
    ReleaseResistance();
    DeviceId = 0;
    if (auto* Player = Controller.Get())
    {
        if (LowHandle)
            Player->PlayDynamicForceFeedback(0, 0, true, false, true, false, EDynamicForceFeedbackAction::Stop, LowHandle);
        if (HighHandle)
            Player->PlayDynamicForceFeedback(0, 0, false, true, false, true, EDynamicForceFeedbackAction::Stop, HighHandle);
    }
    Controller.Reset();
    LowHandle = HighHandle = 0;
    bResistance = bEffectUnavailable = false;
}
