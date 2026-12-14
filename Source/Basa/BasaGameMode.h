#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/PlayerController.h"
#include "Round.h"
#include "BasaGameMode.generated.h"

class ACameraActor;
class AStaticMeshActor;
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
    virtual void Tick(float DeltaSeconds) override;
    int32 Slot(const APlayerController* PC) const;
    const basa::Round& State() const { return Game; }
    bool IsLobby() const { return Lobby; }
    bool IsSuspended() const { return Suspended; }
private:
    basa::Round Game;
    bool Lobby=true, Suspended=false, ShowPlan=false;
    float Accumulator=0, PlanTimer=0;
    int32 Pending[2]={};
    TWeakObjectPtr<APlayerController> Pads[2];
    TWeakObjectPtr<ACameraActor> Views[2];
    TWeakObjectPtr<AStaticMeshActor> Bodies[2], Bots[4], Items[5], Clouds[2];
    TArray<TWeakObjectPtr<AActor>> Built;
    UPROPERTY() TObjectPtr<UStaticMesh> Cube;
    UPROPERTY() TObjectPtr<UStaticMesh> Sphere;
    UPROPERTY() TObjectPtr<UMaterialInterface> Base;
    UPROPERTY() TMap<FName,TObjectPtr<UMaterialInterface>> Materials;
    UPROPERTY() TMap<FName,TObjectPtr<UStaticMesh>> Shapes;

    void BuildRoom();
    void SyncScene();
    void ReadPlan();
    AStaticMeshActor* Object(FName Shape,FName Finish,FVector At,FVector Size);
    UMaterialInterface* FinishFor(FName Finish);
};
