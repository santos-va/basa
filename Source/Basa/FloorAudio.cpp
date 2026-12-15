#include "BasaGameMode.h"
#include "Camera/CameraActor.h"
#include "Components/AudioComponent.h"
#include "GameFramework/PlayerController.h"
#include "Engine/World.h"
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
                                   float Reach,float Gain,int32 Offset,bool bLoop,bool bMusic)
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
    // Keep at most a short window of the active song in the audio thread's queue.
    const int32 Initial=bMusic ? FMath::Min(Count,BytesPerSecond) : Count;
    Wave->QueueAudio(Data.GetData()+Offset,Initial);
    if(bMusic) QueuedMusicBytes=Offset+Initial;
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

void ABasaGameMode::PlayYardHit(const basa::YardHit& Hit)
{
    const FName Group(UTF8_TO_TCHAR(Hit.group));
    int32& Previous=LastYardTake.FindOrAdd(Group);
    int32 Choice=Hit.first+FMath::RandHelper(Hit.count);
    if(Choice==Previous && Hit.count>1)
        Choice=Hit.first+(Choice-Hit.first+1)%Hit.count;
    Previous=Choice;
    const FName Name(*FString::Printf(TEXT("%s_%02d"),*Group.ToString(),Choice));
    YardImpacts.SetNum(basa::YardVoiceLimit);
    auto& Voice=YardImpacts[NextImpact];
    NextImpact=(NextImpact+1)%basa::YardVoiceLimit;
    StartYardClip(Voice,Name,WorldPosition(Hit.at.x,Hit.at.z,Hit.height),1850.f,
                  Hit.gain*basa::YardEffectsGain);
}

void ABasaGameMode::PlayMenuClick(bool bConfirm)
{
    StartYardClip(MenuAudio,bConfirm ? TEXT("menu-accept") : TEXT("menu-move"),
                 FVector::ZeroVector,0,.54f);
}

void ABasaGameMode::StopYardAudio()
{
    Release(FloorAudio);
    for(auto& Voice : CrowdAudio) Release(Voice);
    for(auto& Voice : YardImpacts) Release(Voice);
    CurrentBeat=INDEX_NONE;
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
    // Follow the moving player during solo exploration, then blend to shared listening.
    const float Weight=HasWalked[0]==HasWalked[1] ? .5f : (HasWalked[0] ? 0.f : 1.f);
    const float Delta=GetWorld()->GetDeltaSeconds();
    const float Blend=bYardListener ? FMath::Min(1.f,Delta*10.f) : 1.f;
    EarPosition.x+=Blend*(A.x+(B.x-A.x)*Weight-EarPosition.x);
    EarPosition.z+=Blend*(A.z+(B.z-A.z)*Weight-EarPosition.z);
    const FVector Ears=WorldPosition(EarPosition.x,EarPosition.z,1.55f);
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
    // Separate attenuated voices at the three guest gathering points.
    static const FName Guests[]={TEXT("guests-0"),TEXT("guests-1"),TEXT("guests-2")};
    static constexpr basa::Point Spots[]={{4.6f,11.9f},{-7.8f,.7f},{6.5f,-10.f}};
    CrowdAudio.SetNum(3);
    for(int32 I=0;I<3;++I)
    {
        auto& Voice=CrowdAudio[I];
        const auto& Clip=YardClip(Guests[I]);
        if(Clip.IsEmpty()) continue;
        const auto Path=basa::yardPath(Game,EarPosition,Spots[I]);
        const float Volume=basa::YardCrowdGain*Path.gain;
        if(!Voice)
        {
            const int32 Offset=int32((int64(Game.tick)*BytesPerTick)%Clip.Num());
            StartYardClip(Voice,Guests[I],WorldPosition(Spots[I].x,Spots[I].z,1.45f),
                          1450.f,Volume,Offset,true);
            if(Voice) Voice->SetLowPassFilterEnabled(true);
        }
        if(!Voice) continue;
        Voice->SetLowPassFilterFrequency(Path.cutoff);
        Voice->SetVolumeMultiplier(Volume);
        Refill(Voice,Clip);
    }

    const bool Mission=Slot!=INDEX_NONE;
    const int32 Beat=Mission ? 0 : Radio.current().id;
    if(!Mission && Beat!=CurrentBeat)
    {
        const FName Next(*FString::Printf(TEXT("beat-%d"),Beat));
        if(CachedBeat!=Next)
        {
            if(!CachedBeat.IsNone()) YardClips.Remove(CachedBeat);
            CachedBeat=Next;
        }
    }
    const FName Score=Mission ? FName(TEXT("floor")) : CachedBeat;
    const auto& Pcm=YardClip(Score);
    const int32 Tick=Mission ? Street.tasks[Slot].ticks : Radio.elapsed;
    const double Now=FPlatformTime::Seconds();
    const double Drift=(Now-FloorAudioStartTime)-(Tick-FloorAudioStartTick)/double(basa::Rate);
    const auto Path=basa::yardPath(Game,EarPosition,basa::YardSound::speaker);
    const float TargetGain=Radio.muted ? 0.f : Path.gain;
    MusicGain=FMath::FInterpTo(MusicGain,TargetGain,Delta,14.f);
    MusicCutoff=FMath::FInterpTo(MusicCutoff,Path.cutoff,Delta,12.f);
    const bool Changed=Beat!=CurrentBeat || Slot!=FloorAudioSlot || Tick<LastFloorAudioTick;
    if(Changed || (!Pcm.IsEmpty() && (!FloorAudio || FMath::Abs(Drift)>.12)))
    {
        const int32 Offset=Tick*BytesPerTick;
        const auto At=basa::YardSound::speaker;
        StartYardClip(FloorAudio,Score,WorldPosition(At.x,At.z,.65f),3100,MusicGain,Offset,false,true);
        if(FloorAudio) FloorAudio->SetLowPassFilterEnabled(true);
        CurrentBeat=Beat;
        FloorAudioSlot=Slot;
        FloorAudioStartTick=Tick;
        FloorAudioStartTime=Now;
        UE_LOG(LogTemp,Display,TEXT("BASA yard cue=%s tick=%d bytes=%d"),*Score.ToString(),Tick,Pcm.Num());
    }
    if(FloorAudio)
    {
        FloorAudio->SetLowPassFilterFrequency(MusicCutoff);
        FloorAudio->SetVolumeMultiplier(MusicGain);
        auto* Wave=Cast<USoundWaveProcedural>(FloorAudio->Sound);
        if(Wave && QueuedMusicBytes<Pcm.Num() && Wave->GetAvailableAudioByteCount()<BytesPerSecond/2)
        {
            const int32 Size=FMath::Min(Pcm.Num()-QueuedMusicBytes,BytesPerSecond/2);
            Wave->QueueAudio(Pcm.GetData()+QueuedMusicBytes,Size);
            QueuedMusicBytes+=Size;
        }
    }
    LastFloorAudioTick=Tick;
}
