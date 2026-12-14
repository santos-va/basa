#include "BasaGameMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
    // Simulation metres (right, down the plan, height) to UE centimetres.
    FVector Pos(float X,float Z,float H) { return FVector(-Z*100,X*100,H*100); }
    FLinearColor Tint(FName Id)
    {
        if(Id=="Ice") return FLinearColor(.04f,.88f,1);
        if(Id=="Amber") return FLinearColor(1,.32f,.06f);
        if(Id=="Lime") return FLinearColor(.56f,1,.04f);
        if(Id=="Red") return FLinearColor(1,.035f,.04f);
        if(Id=="Sand") return FLinearColor(.44f,.24f,.13f);
        if(Id=="Steel") return FLinearColor(.16f,.24f,.34f);
        if(Id=="Fog") return FLinearColor(.23f,.27f,.32f);
        return FLinearColor(.036f,.056f,.092f);
    }
}

ABasaController::ABasaController() { bAutoManageActiveCameraTarget=false; }

ABasaGameMode::ABasaGameMode()
{
    PrimaryActorTick.bCanEverTick=true;
    PrimaryActorTick.bStartWithTickEnabled=true;
    PrimaryActorTick.TickGroup=TG_PrePhysics;
    DefaultPawnClass=nullptr;
    PlayerControllerClass=ABasaController::StaticClass();
    HUDClass=ABasaHUD::StaticClass();
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Box(TEXT("/Engine/BasicShapes/Cube.Cube"));
    static ConstructorHelpers::FObjectFinder<UStaticMesh> Ball(TEXT("/Engine/BasicShapes/Sphere.Sphere"));
    static ConstructorHelpers::FObjectFinder<UMaterialInterface> Mat(TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
    Cube=Box.Object;Sphere=Ball.Object;Base=Mat.Object;
}

UMaterialInterface* ABasaGameMode::FinishFor(FName Finish)
{
    if(auto* Found=Materials.Find(Finish)) return Found->Get();
    const FString Name=FString::Printf(TEXT("/Game/Basa/M_%s.M_%s"),*Finish.ToString(),*Finish.ToString());
    UMaterialInterface* M=LoadObject<UMaterialInterface>(nullptr,*Name,nullptr,LOAD_NoWarn);
    if(!M)
    {
        auto* Dyn=UMaterialInstanceDynamic::Create(Base.Get(),this);
        Dyn->SetVectorParameterValue(TEXT("Color"),Tint(Finish));
        M=Dyn;
    }
    Materials.Add(Finish,M);
    return M;
}

AStaticMeshActor* ABasaGameMode::Object(FName Shape,FName Finish,FVector At,FVector Size)
{
    UStaticMesh* Mesh=Shape=="Ball"?Sphere.Get():Cube.Get();
    if(const auto* Custom=Shapes.Find(Shape)) Mesh=Custom->Get();
    AStaticMeshActor* A=GetWorld()->SpawnActor<AStaticMeshActor>(At,FRotator::ZeroRotator);
    Built.Add(A);
    auto* C=A->GetStaticMeshComponent();
    C->SetMobility(EComponentMobility::Movable);
    C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    C->SetStaticMesh(Mesh);
    C->SetMaterial(0,FinishFor(Shapes.Contains(Shape) ? FName("Kit") : Finish));
    C->SetWorldScale3D(Size/Mesh->GetBoundingBox().GetSize());
    return A;
}

void ABasaGameMode::BuildRoom()
{
    for(auto& A:Built) if(A.IsValid()) A->Destroy();
    Built.Reset();
    Accumulator=0;
    Pending[0]=Pending[1]=0;
    Game.patrol();
    for(FName Key:{FName("Cargo"),FName("Locker"),FName("Migill"),FName("Sproot"),FName("Drone"),FName("Core")})
    {
        if(Shapes.Contains(Key)) continue;
        const FString Path=FString::Printf(TEXT("/Game/Basa/SM_%s.SM_%s"),*Key.ToString(),*Key.ToString());
        if(auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn)) Shapes.Add(Key,Mesh);
    }
    auto* Sun=GetWorld()->SpawnActor<ADirectionalLight>();
    Built.Add(Sun);
    Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sun->SetActorRotation(FRotator(-56,32,0));
    Sun->GetLightComponent()->SetIntensity(3.2f);
    Sun->GetLightComponent()->SetLightColor(FLinearColor(.56f,.71f,1));
    for(float Z:{-12.f,0.f,12.f})
    {
        auto* Lamp=GetWorld()->SpawnActor<APointLight>(Pos(0,Z,5),FRotator::ZeroRotator);
        Built.Add(Lamp);
        auto* L=CastChecked<UPointLightComponent>(Lamp->GetLightComponent());
        L->SetMobility(EComponentMobility::Movable);
        L->SetCastShadows(false);L->SetAttenuationRadius(1950);
        L->SetIntensity(4800);L->SetLightColor(Game.station?Tint("Ice"):Tint("Amber"));
    }

    auto* Floor=Object("Box","Deck",Pos(0,0,-.1f),{3600,3200,20});
    Floor->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Floor->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    TMap<FName,UInstancedStaticMeshComponent*> Batches;
    auto Trim=[&](FName Id,FVector Center,FVector Size)
    {
        auto*& Group=Batches.FindOrAdd(Id);
        if(!Group)
        {
            Group=NewObject<UInstancedStaticMeshComponent>(Floor);
            Floor->AddInstanceComponent(Group);
            Group->SetMobility(EComponentMobility::Movable);
            Group->SetStaticMesh(Cube.Get());
            Group->SetMaterial(0,FinishFor(Id));
            Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Group->SetCastShadow(false);
            Group->RegisterComponent();
        }
        Group->AddInstance(FTransform(FQuat::Identity,Center,Size/100.),true);
    };
    for(auto& B:basa::Map)
    {
        const bool Hide=B.type==basa::Locker;
        const FName Shape=Hide?"Locker":B.type==basa::Cargo?"Cargo":"Box";
        const FName Finish=Hide?"Ice":Game.station?"Steel":"Sand";
        auto* A=Object(Shape,Finish,Pos(B.x,B.z,B.h/2),{B.d*100,B.w*100,B.h*100});
        if(Shape=="Box") A->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        Trim(Hide?"Ice":Game.station?"Amber":"Lime",Pos(B.x,B.z,B.h-.18f),{B.d*100+5,B.w*100+5,7});
    }
    Trim("Steel",Pos(0,9,5.7f),{200,800,60});
    Trim("Lime",Pos(0,-17.5f,3.2f),{32,425,18});
    for(int S:{-1,1})
    {
        Trim("Lime",Pos(2*S,-17.5f,1.6f),{28,18,320});
        Trim("Ice",Pos(2.6f*S,11,.015f),{1330,8,2});
        for(int I=-14;I<16;I+=4)
        {
            Trim(Game.station?"Ice":"Amber",Pos(15.96f*S,I,3),{170,15,68});
            Trim("Steel",Pos(15.88f*S,I+1.6f,2.4f),{27,36,480});
        }
    }
    if(!Game.station)
    {
        for(int Z=-15;Z<=6;Z+=5)
            for(int X=-14;X<=14;X+=2)
                Trim("Amber",Pos(X,Z,4.7f+.006f*X*X),{16,16,24});
    }
    else
    {
        for(int X=-14;X<=14;X+=2) Trim("Steel",Pos(X,0,.005f),{3550,2,1});
        for(int Z=-16;Z<=16;Z+=2) Trim("Steel",Pos(0,Z,.005f),{2,3150,1});
    }
    // A small isolated Chaos test. Only these loose objects use rigid body integration.
    for(int I=0;I<4;I++)
    {
        auto* Prop=Object("Ball","Amber",Pos(14,-6.f+I*.55f,1.8f+I*.45f),{28,28,28});
        auto* C=Prop->GetStaticMeshComponent();
        C->SetCollisionProfileName(TEXT("PhysicsActor"));
        C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        C->SetSimulatePhysics(true);
    }
    for(int I=0;I<2;I++)
    {
        Bodies[I]=Object(I?"Sproot":"Migill",I?"Amber":"Ice",FVector::ZeroVector,I?FVector(65,76,166):FVector(52,70,182));
        Clouds[I]=Object("Ball","Fog",FVector::ZeroVector,{640,640,640});
    }
    for(auto& Bot:Bots) Bot=Object("Drone","Red",FVector::ZeroVector,{72,128,56});
    for(int I=0;I<basa::Caches;I++)
        Items[I]=Object("Core","Lime",Pos(basa::Loot[I].x,basa::Loot[I].z,1.24f),{56,56,94});
    SyncScene();
}

void ABasaGameMode::SyncScene()
{
    for(int I=0;I<2;I++)
    {
        const auto& P=Game.p[I];
        const float Yaw=FMath::RadiansToDegrees(P.yaw);
        Bodies[I]->SetActorLocationAndRotation(Pos(P.x,P.z,P.y+(I?.83f:.91f)),FRotator(0,Yaw,0));
        Bodies[I]->SetActorHiddenInGame(P.done||P.locker>=0);
        auto& F=Game.fog[I];
        Clouds[I]->SetActorHiddenInGame(F.left<=0);
        Clouds[I]->SetActorLocation(Pos(F.x,F.z,1.15f));
        if(!Pads[I].IsValid()||!Views[I].IsValid()) continue;
        auto* PC=Pads[I].Get();
        float Follow=0;
        if(P.third) for(int J=1;J<=16;J++)
        {
            const float D=J*.2f;
            if(basa::wallBetween(P.x,P.z,P.x-FMath::Sin(P.yaw)*D,P.z+FMath::Cos(P.yaw)*D,P.y,.14f)) break;
            Follow=D;
        }
        const bool Third=Follow>=.8f;
        const auto Eye=Pos(P.x,P.z,P.y+(Third?2.55f:1.6f));
        const auto Rot=FRotator(FMath::RadiansToDegrees(P.pitch)-(Third?16:5),Yaw,0);
        Views[I]->SetActorLocationAndRotation(Eye-FRotator(0,Yaw,0).Vector()*(Third?100*Follow:0),Rot);
        PC->HiddenActors.Reset();
        if(!Third) PC->HiddenActors.Add(Bodies[I].Get());
        for(int J=0;J<2;J++) if(Game.fog[J].left>0 &&
            basa::dist(P.x,P.z,Game.fog[J].x,Game.fog[J].z)<10.24f) PC->HiddenActors.Add(Clouds[J].Get());
        if(Game.obscured(P.x,P.z,Game.p[1-I].x,Game.p[1-I].z)) PC->HiddenActors.Add(Bodies[1-I].Get());
    }
    for(int I=0;I<basa::Patrols;I++)
    {
        auto& D=Game.bots[I];
        Bots[I]->SetActorLocation(Pos(D.x,D.z,D.disabled>0?.34f:1.55f));
    }
    for(int I=0;I<basa::Caches;I++) Items[I]->SetActorHiddenInGame(Game.owner[I]!=0);
}
