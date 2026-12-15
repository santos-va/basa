#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "StreetHapticCues.h"
#include "DoorHapticOutput.h"
#include "SprootSecondaryMotion.h"
#include "YardSound.h"
#include "BasaGameMode.generated.h"

class ACameraActor;
class ASceneCapture2D;
class UTextureRenderTarget2D;
class UAudioComponent;
class AStaticMeshActor;
class UInstancedStaticMeshComponent;
class UMaterialInterface;
class UStaticMesh;

UCLASS()
class BASA_API ABasaController : public APlayerController
{
    GENERATED_BODY()
public:
    ABasaController();
};

UCLASS()
class BASA_API ABasaHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    bool DrawDoorHUD(const class ABasaGameMode& Mode, int32 Slot, float Scale);
    void DrawStreetHUD(const class ABasaGameMode& Mode, float Scale);
};

UCLASS()
class BASA_API ABasaGameMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ABasaGameMode();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
    virtual void Tick(float DeltaSeconds) override;
    // Simulation metres (right, down the plan, height) to Unreal centimetres.
    static FVector WorldPosition(float X, float Z, float Height) { return FVector(-Z * 100, X * 100, Height * 100); }
    const basa::Round& State() const { return Game; }
    const basa::StreetPlay& StreetState() const { return Street; }
    UTextureRenderTarget2D* GetDoorPeekTexture(int32 Slot) const;
    const basa::DoorInteraction& DoorState() const { return Door; }
    bool IsLobby() const { return Lobby; }
    bool IsSuspended() const { return Suspended; }
    bool IsMapOpen() const { return MapOpen; }
private:
    basa::Round Game;
    basa::StreetPlay Street;
    basa::DoorInteraction Door;
    basa::DoorHapticCues LockCues[basa::Players];
    basa::StreetHapticCues StreetCues[basa::Players];
    FDoorHapticOutput TouchOutput[basa::Players];
    bool UsingGamepad[basa::Players]{};
    void StopTouchFeedback();
    void UpdateTouchFeedback(int32 Slot, const basa::Grip& Physical,bool YardEventChanged);
    FSprootSecondaryMotion SprootAppearance;
    bool HasWalked[2]={};
    bool GripHeld[2]{}, GripPending[2]{}, PipeNextPending[2]{};
    bool SearchPending[2]{}, OfferPending[2]{};
    float LeftAngle[2]{}, RightAngle[2]{};
    float KeyPressure[2]{}, KeyOrientation[2]{};
    TWeakObjectPtr<AStaticMeshActor> SlipObject, HiderBag;
    TWeakObjectPtr<AStaticMeshActor> StationPieces[4];
    void UpdateStreetProp();
    bool Lobby=true, Suspended=false, ShowPlan=false;
    bool MapOpen=false, PhysicsBeforeMap=false;
    float Accumulator=0, PlanTimer=0;
    int32 Pending[2]={};
    int32 HeldOnMapClose[2]={};
    TWeakObjectPtr<APlayerController> Pads[2];
    TWeakObjectPtr<ACameraActor> PlayView, MapView;
    FIntPoint FramedViewport = FIntPoint::ZeroValue;
    TWeakObjectPtr<AStaticMeshActor> Bodies[2], Bots[4], Items[5], Clouds[2];
    TWeakObjectPtr<UInstancedStaticMeshComponent> PatrolRings[basa::Patrols];
    TArray<TWeakObjectPtr<AActor>> Built;
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMesh> Sphere;
    UPROPERTY() TObjectPtr<UMaterialInterface> Base;
    UPROPERTY() TMap<FName,TObjectPtr<UMaterialInterface>> Materials;
    UPROPERTY() TMap<FName,TObjectPtr<UStaticMesh>> Shapes;

    void BuildRoom();
    void SyncScene();
    void FrameArena();
    void FramePlayers();
    void ReadPlan();
    void BuildStreetDoor();
    void SyncStreetDoor();
    TArray<TWeakObjectPtr<AStaticMeshActor>> DoorCutaway, DoorInterior;
    TWeakObjectPtr<AStaticMeshActor> DoorLamp, DoorCarriage;
    TWeakObjectPtr<ASceneCapture2D> DoorCapture;
    UPROPERTY() TObjectPtr<UTextureRenderTarget2D> DoorTarget;
    int32 DoorCaptureSlot = INDEX_NONE, DoorCaptureTick = -1;
    TOptional<bool> DoorWasOpen;
    void SyncFloorAudio();
    void StopFloorAudio();
    void StopYardAudio();
    void PlayMenuClick(bool bConfirm=false);
    const TArray<uint8>& YardClip(FName Name);
    void StartYardClip(TObjectPtr<UAudioComponent>& Voice, FName Name, FVector Location,
                       float Reach, float Gain, int32 Offset=0, bool bLoop=false, bool bMusic=false);
    void BuildSoundDeck();
    TWeakObjectPtr<AStaticMeshActor> SoundTable;
    void DressStreetPiece(AStaticMeshActor* Piece, basa::StreetAction Action);
    UPROPERTY() TObjectPtr<UAudioComponent> FloorAudio;
    UPROPERTY() TArray<TObjectPtr<UAudioComponent>> CrowdAudio;
    UPROPERTY() TArray<TObjectPtr<UAudioComponent>> YardImpacts;
    basa::YardSound YardEvents;
    basa::YardRadio Radio;
    TMap<FName,int32> LastYardTake;
    void PlayYardHit(const basa::YardHit& Hit);
    int32 NextImpact=0;
    int32 CurrentBeat=INDEX_NONE;
    int32 QueuedMusicBytes=0;
    FName CachedBeat;
    basa::Point EarPosition{0,16};
    float MusicCutoff=16500.f;
    float MusicGain=1.f;
    UPROPERTY() TObjectPtr<UAudioComponent> MenuAudio;
    UPROPERTY() TObjectPtr<UAudioComponent> GrindAudio;
    TMap<FName,TArray<uint8>> YardClips;
    unsigned LastGrindPulse[2]{};
    bool bYardListener=false;
    int32 FloorAudioSlot = INDEX_NONE;
    int32 LastFloorAudioTick = -1;
    double FloorAudioStartTime = 0;
    int32 FloorAudioStartTick = 0;
    AStaticMeshActor* Object(FName Shape,FName Finish,FVector At,FVector Size);
    UMaterialInterface* FinishFor(FName Finish);
};
