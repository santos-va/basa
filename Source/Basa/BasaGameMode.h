#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Round.h"
#include "BasaGameMode.generated.h"

class ACameraActor;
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
    bool IsLobby() const { return Lobby; }
    bool IsSuspended() const { return Suspended; }
    bool IsMapOpen() const { return MapOpen; }
private:
    basa::Round Game;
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
    void ReadPlan();
    AStaticMeshActor* Object(FName Shape,FName Finish,FVector At,FVector Size);
    UMaterialInterface* FinishFor(FName Finish);
};
