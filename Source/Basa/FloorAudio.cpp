#include "BasaGameMode.h"
#include "Camera/CameraActor.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "Sound/SoundWaveProcedural.h"
#include "Sound/SoundAttenuation.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
constexpr int32 Rate=24000, BytesPerSecond=2*Rate, BytesPerTick=BytesPerSecond/basa::Rate;
void Release(TObjectPtr<UAudioComponent>& Voice)
{
    if (!Voice) return;
    Voice->Stop();
    Voice->DestroyComponent();
    Voice=nullptr;
}
void Refill(UAudioComponent* Voice, const TArray<uint8>& Clip)
{
    if (!Voice || Clip.IsEmpty()) return;
    auto* Wave=Cast<USoundWaveProcedural>(Voice->Sound);
    if (Wave && Wave->GetAvailableAudioByteCount()<BytesPerSecond/2)
        Wave->QueueAudio(Clip.GetData(),Clip.Num());
}
}

const TArray<uint8>& ABasaGameMode::YardClip(FName Name)
{
    if (const auto* Found=YardClips.Find(Name)) return *Found;
    auto& Data=YardClips.Add(Name);
    const FString File=FPaths::ProjectContentDir()/TEXT("StreetCue")/(Name.ToString().ToLower()+TEXT(".pcm"));
    if (!FFileHelper::LoadFileToArray(Data,*File) || Data.IsEmpty() || Data.Num()%2 ||
        (Name==TEXT("floor") && Data.Num()!=17*BytesPerSecond))
    {
        Data.Reset();
        UE_LOG(LogTemp,Warning,TEXT("BASA cue unavailable: %s"),*File);
    }
    return Data;
}

void ABasaGameMode::StartYardClip(TObjectPtr<UAudioComponent>& Voice,FName Name,FVector Location,
                                   float Reach,float Gain,int32 Offset,bool bLoop)
{
    const auto& Data=YardClip(Name);
    Release(Voice);
    if (!Data.IsValidIndex(Offset)) return;
    const int32 Count=Data.Num()-Offset;
    auto* Wave=NewObject<USoundWaveProcedural>(this);
    Wave->SetSampleRate(Rate);
    Wave->NumChannels=1;
    Wave->Duration=bLoop ? INDEFINITELY_LOOPING_DURATION : Count/float(BytesPerSecond);
    Wave->VirtualizationMode=EVirtualizationMode::PlayWhenSilent;
    Wave->QueueAudio(Data.GetData()+Offset,Count);
    Voice=NewObject<UAudioComponent>(this);
    Voice->bAutoActivate=false;
    Voice->bAutoDestroy=false;
    Voice->bAllowSpatialization=Reach>0;
    Voice->bIsUISound=Reach==0;
    if (Reach>0)
    {
        FSoundAttenuationSettings Attenuation;
        Attenuation.AttenuationShapeExtents=FVector(180,0,0);
        Attenuation.FalloffDistance=Reach;
        Voice->AdjustAttenuation(Attenuation);
    }
    Voice->SetSound(Wave);
    Voice->SetVolumeMultiplier(Gain);
    Voice->RegisterComponent();
    Voice->SetWorldLocation(Location);
    Voice->Play();
    if (!bLoop) Voice->StopDelayed(Wave->Duration);
}

void ABasaGameMode::PlayMenuClick(bool bConfirm)
{
    StartYardClip(MenuAudio,bConfirm ? TEXT("menu-accept") : TEXT("menu-move"),
                 FVector::ZeroVector,0,.54f);
}

void ABasaGameMode::StopYardAudio()
{
    Release(FloorAudio);
    Release(CrowdAudio);
    Release(GrindAudio);
    FloorAudioSlot=INDEX_NONE;
    LastFloorAudioTick=-1;
    LastGrindPulse[0]=LastGrindPulse[1]=0;
    if (bYardListener)
        for (auto& Pad : Pads) if (Pad.IsValid()) Pad->ClearAudioListenerOverride();
    bYardListener=false;
}

void ABasaGameMode::StopFloorAudio()
{
    StopYardAudio();
    Release(MenuAudio);
}

void ABasaGameMode::SyncFloorAudio()
{
    if (IsLobby() || IsSuspended() || IsMapOpen() || Game.station || Game.result)
    {
        StopYardAudio();
        return;
    }
    // Both players share the elevated camera; put their common ears at ground level.
    const auto& A=Game.p[0];
    const auto& B=Game.p[1];
    const FVector Ears=WorldPosition((A.x+B.x)*.5f,(A.z+B.z)*.5f,1.55f);
    const auto Yaw=PlayView.IsValid() ? PlayView->GetActorRotation().Yaw : 0.f;
    for (auto& Pad : Pads) if (Pad.IsValid()) Pad->SetAudioListenerOverride(nullptr,Ears,FRotator(0,Yaw,0));
    bYardListener=true;
    int32 Slot=INDEX_NONE;
    for (int32 I=0;I<basa::Players;++I)
    {
        const auto& Task=Street.tasks[I];
        if (Slot==INDEX_NONE && Task.action==basa::StreetAction::Floor) Slot=I;
        if (Task.action!=basa::StreetAction::Grinder) { LastGrindPulse[I]=0; continue; }
        if (Task.grindPulse && Task.grindPulse!=LastGrindPulse[I])
        {
            if (Task.grindKind==basa::GrindKind::Jammed)
                StartYardClip(GrindAudio,TEXT("mill-jam"),WorldPosition(-5,7.3f,1),1450,.79f);
            if (Task.grindKind==basa::GrindKind::Cutting)
                StartYardClip(GrindAudio,Task.grindPulse%2 ? TEXT("mill-grain-a") : TEXT("mill-grain-b"),
                              WorldPosition(-5,7.3f,1),1450,.34f+.37f*Task.grindSpeed);
        }
        LastGrindPulse[I]=Task.grindPulse;
    }
    const FName Crowd=TEXT("yard-crowd");
    if (!CrowdAudio && !YardClip(Crowd).IsEmpty())
        StartYardClip(CrowdAudio,Crowd,WorldPosition(4.25f,14.4f,1.3f),2600,.26f,0,true);
    Refill(CrowdAudio,YardClip(Crowd));
    const bool Mission=Slot!=INDEX_NONE;
    const FName Score=Mission ? TEXT("floor") : TEXT("cabinet");
    const auto& Pcm=YardClip(Score);
    const int32 Tick=Mission ? Street.tasks[Slot].ticks : Game.tick;
    const double Now=FPlatformTime::Seconds();
    const double Drift=(Now-FloorAudioStartTime)-(Tick-FloorAudioStartTick)/double(basa::Rate);
    if (!Pcm.IsEmpty() && (!FloorAudio || Slot!=FloorAudioSlot || Tick<LastFloorAudioTick ||
                           (Mission && FMath::Abs(Drift)>=.12)))
    {
        const int64 Elapsed=int64(Tick)*BytesPerTick;
        const int32 Offset=Mission ? FMath::Min<int64>(Elapsed,Pcm.Num()) : Elapsed%Pcm.Num();
        // This position is the large cabinet model beside the deck in BuildSoundDeck().
        StartYardClip(FloorAudio,Score,WorldPosition(.30f,10.30f,.65f),2700,Mission?.87f:.60f,Offset,!Mission);
        FloorAudioSlot=Slot;
        FloorAudioStartTick=Tick;
        FloorAudioStartTime=Now;
    }
    if (!Mission) Refill(FloorAudio,Pcm);
    LastFloorAudioTick=Tick;
}
