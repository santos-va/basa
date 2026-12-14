#include "BasaGameMode.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWaveProcedural.h"
#include "Sound/SoundAttenuation.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

void ABasaGameMode::StopFloorAudio()
{
    if (FloorAudio)
    {
        FloorAudio->Stop();
        FloorAudio->DestroyComponent();
        FloorAudio = nullptr;
    }
    FloorAudioSlot = INDEX_NONE;
    LastFloorAudioTick = -1;
}

void ABasaGameMode::SyncFloorAudio()
{
    const auto& Play = StreetState();
    int32 Slot = INDEX_NONE;
    if (!IsLobby() && !IsSuspended() && !IsMapOpen() && !State().station && !State().result)
        for (int32 I=0; I<basa::Players; ++I)
            if (Play.tasks[I].action == basa::StreetAction::Floor) { Slot=I; break; }
    if (Slot == INDEX_NONE)
    {
        if (FloorAudio) StopFloorAudio();
        return;
    }
    constexpr int32 Rate = 24000;
    constexpr int32 BytesPerTick = Rate * sizeof(int16) / basa::Rate;
    if (!FloorPcmChecked)
    {
        FloorPcmChecked = true;
        const FString File = FPaths::ProjectContentDir() / TEXT("StreetCue/floor.pcm");
        if (!FFileHelper::LoadFileToArray(FloorPcm,*File) || FloorPcm.Num()!=Rate*2*17)
        {
            FloorPcm.Reset();
            UE_LOG(LogTemp,Warning,TEXT("BASA floor score unavailable: %s"),*File);
        }
    }
    if (FloorPcm.IsEmpty()) return;
    const int32 Tick = Play.tasks[Slot].ticks;
    const double Now = FPlatformTime::Seconds();
    // Recover the common timeline after a pause, large frame hitch or retry.
    const double Drift = (Now-FloorAudioStartTime)-(Tick-FloorAudioStartTick)/double(basa::Rate);
    if (FloorAudio && FloorAudioSlot==Slot && Tick>=LastFloorAudioTick && FMath::Abs(Drift)<.12)
    {
        LastFloorAudioTick=Tick;
        return;
    }
    StopFloorAudio();
    const int32 Offset = FMath::Clamp(Tick*BytesPerTick,0,FloorPcm.Num());
    if (Offset >= FloorPcm.Num()) return;
    auto* Wave = NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(Rate);
    Wave->NumChannels=1;
    Wave->Duration=(FloorPcm.Num()-Offset)/double(Rate*2);
    Wave->QueueAudio(FloorPcm.GetData()+Offset, FloorPcm.Num()-Offset);
    FloorAudio=NewObject<UAudioComponent>(this);
    FloorAudio->bAutoActivate=false;
    FloorAudio->bAutoDestroy=false;
    FSoundAttenuationSettings Attenuation;
    Attenuation.bSpatialize=true;
    // The local players share an elevated listener. Keep the deck audible from the play camera.
    Attenuation.AttenuationShapeExtents=FVector(4000,0,0);
    Attenuation.FalloffDistance=6500;
    FloorAudio->AdjustAttenuation(Attenuation);
    FloorAudio->SetSound(Wave);
    FloorAudio->RegisterComponent();
    FloorAudio->SetWorldLocation(WorldPosition(-1.25f,11.0f,.65f));
    FloorAudio->Play();
    FloorAudioSlot=Slot;
    LastFloorAudioTick=FloorAudioStartTick=Tick;
    FloorAudioStartTime=Now;
    UE_LOG(LogTemp,Verbose,TEXT("BASA floor score playing from sample %d"),Offset/2);
}
