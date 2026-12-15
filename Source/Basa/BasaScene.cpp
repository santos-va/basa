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
    FLinearColor Tint(FName Id)
    {
        if(Id=="YardGrass") return FLinearColor(.085f,.245f,.065f);
        if(Id=="GrassTip") return FLinearColor(.19f,.38f,.085f);
        if(Id=="GrassShade") return FLinearColor(.038f,.15f,.055f);
        if(Id=="Footpath") return FLinearColor(.37f,.26f,.155f);
        if(Id=="PathStone") return FLinearColor(.48f,.415f,.31f);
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
    // The NightStudio mesh slots preserve separately shaded fabric, painted metal and displays.
    if (!Mesh->GetPathName().StartsWith(TEXT("/Game/Basa/Studio/")))
        C->SetMaterial(0,FinishFor(Shapes.Contains(Shape) ? FName("Kit") : Finish));
    C->SetWorldScale3D(Size/Mesh->GetBoundingBox().GetSize());
    return A;
}

void ABasaGameMode::BuildRoom()
{
    for(auto& A:Built) if(A.IsValid()) A->Destroy();
    Built.Reset();
    DoorCutaway.Reset();
    DoorInterior.Reset();
    DoorCapture.Reset();
    DoorTarget = nullptr;
    DoorWasOpen.Reset();
    DoorCaptureTick = DoorCaptureSlot = INDEX_NONE;
    for (bool& Moved : HasWalked) Moved=false;
    YardEvents=basa::YardSound{};
    Accumulator=0;
    Pending[0]=Pending[1]=0;
    Game.socialYard=!Game.station;
    HiderBag.Reset();
    Game.patrol();
    for(FName Key:{FName("Cargo"),FName("Locker"),FName("Migill"),FName("Sproot"),FName("Drone"),FName("Core")})
    {
        if(Shapes.Contains(Key)) continue;
        const FString Path=FString::Printf(TEXT("/Game/Basa/SM_%s.SM_%s"),*Key.ToString(),*Key.ToString());
        if(auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn)) Shapes.Add(Key,Mesh);
    }
    for (const TCHAR* Name : {TEXT("LookMigill"), TEXT("LookSproot"), TEXT("StudioRoom"), TEXT("StreetFacade"),
                              TEXT("StreetGuestA"), TEXT("StreetGuestB"), TEXT("StreetGuestC")})
    {
        if (Shapes.Contains(Name)) continue;
        const FString Path = FString::Printf(TEXT("/Game/Basa/Studio/SM_%s.SM_%s"), Name, Name);
        if (auto* Mesh=LoadObject<UStaticMesh>(nullptr,*Path,nullptr,LOAD_NoWarn)) Shapes.Add(Name,Mesh);
    }
    auto* Sun=GetWorld()->SpawnActor<ADirectionalLight>();
    Built.Add(Sun);
    Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sun->SetActorRotation(FRotator(-43,28,0));
    Sun->GetLightComponent()->SetIntensity(Game.station ? 3.2f : 1.65f);
    Sun->GetLightComponent()->SetLightColor(Game.station ? FLinearColor(.56f,.71f,1) : FLinearColor(1.f,.72f,.55f));
    for(float Z:{-12.f,0.f,12.f})
    {
        auto* Lamp=GetWorld()->SpawnActor<APointLight>(WorldPosition(0,Z,5),FRotator::ZeroRotator);
        Built.Add(Lamp);
        auto* L=CastChecked<UPointLightComponent>(Lamp->GetLightComponent());
        L->SetMobility(EComponentMobility::Movable);
        L->SetCastShadows(false);L->SetAttenuationRadius(1950);
        L->SetIntensity(4800);L->SetLightColor(Game.station?Tint("Ice"):Tint("Amber"));
    }

    if (!Game.station)
    {
        for (const int I : {-1,1})
        {
            auto* Light=GetWorld()->SpawnActor<APointLight>(WorldPosition(I*3.4f,15.2f,3.8f),FRotator::ZeroRotator);
            Built.Add(Light);
            auto* L=CastChecked<UPointLightComponent>(Light->GetLightComponent());
            L->SetMobility(EComponentMobility::Movable);L->SetCastShadows(false);
            L->SetAttenuationRadius(790);L->SetIntensity(4200);
            L->SetLightColor(I<0?FLinearColor(.94f,.31f,.077f):FLinearColor(.46f,.11f,.86f));
        }
    }

    auto* Floor=Object("Box",Game.station?"Deck":"YardGrass",WorldPosition(0,0,-.1f),{3600,3200,20});
    Floor->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAllDynamic"));
    Floor->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    auto MakeBatch = [&](FName Finish)
    {
        auto* Group = NewObject<UInstancedStaticMeshComponent>(Floor);
        Floor->AddInstanceComponent(Group);
        Group->SetMobility(EComponentMobility::Movable);
        Group->SetStaticMesh(Cube.Get());
        Group->SetMaterial(0, FinishFor(Finish));
        Group->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Group->SetCastShadow(false);
        Group->RegisterComponent();
        return Group;
    };
    TMap<FName,UInstancedStaticMeshComponent*> Batches;
    auto Trim=[&](FName Id,FVector Center,FVector Size)
    {
        auto*& Group=Batches.FindOrAdd(Id);
        if(!Group) Group=MakeBatch(Id);
        Group->AddInstance(FTransform(FQuat::Identity,Center,Size/100.),true);
    };
    if (!Game.station)
    {
        // A winding gravel lane passes the central crate on the east side.
        // Narrow side paths branch toward the worktables and the lawns.
        auto PathX=[](float Z) {
            return 3.65f*FMath::Exp(-Z*Z/30.f) - 1.05f*FMath::Sin(Z*.34f);
        };
        FRandomStream Scatter(383);
        for (int Row = -72; Row <= 72; ++Row)
        {
            const float Z = Row * .25f;
            const float X = PathX(Z);
            const float Width = 260.f + Scatter.FRandRange(-12.f,12.f);
            Trim("Footpath",WorldPosition(X,Z,.012f),{26,Width,2});
            if (Row%4==0)
            {
                Trim("PathStone",WorldPosition(X+Scatter.FRandRange(-.55f,.55f),Z,.03f),
                    {Scatter.FRandRange(28.f,50.f),Scatter.FRandRange(45.f,86.f),2.5});
            }
        }
        for (float Z : {12.f,7.3f,2.f,-5.7f,-10.f})
        {
            const float Reach = Z>5.f ? 5.f : 11.f;
            Trim("Footpath",WorldPosition(0,Z,.015f),{107,200*Reach,2.4});
        }
        for (int N=0; N<2200; ++N)
        {
            const float X=Scatter.FRandRange(-15.6f,15.6f), Z=Scatter.FRandRange(-17.7f,17.7f);
            if (FMath::Abs(X-PathX(Z)) < 1.48f) continue;
            bool OnTrack=false;
            for (float Crossing : {12.f,7.3f,2.f,-5.7f,-10.f})
                OnTrack |= FMath::Abs(Z-Crossing)<.61f && FMath::Abs(X)<(Crossing>5?5.2f:11.2f);
            if (OnTrack) continue;
            const float Height=Scatter.FRandRange(6.f,18.f);
            const auto At=WorldPosition(X,Z,0);
            for (int Blade=0;Blade<3;++Blade)
            {
                const FName Id = Blade==1 ? FName("GrassTip") : FName("GrassShade");
                auto*& Group=Batches.FindOrAdd(Id);
                if (!Group) Group=MakeBatch(Id);
                const FVector Offset(Blade*3.,Blade*2.,Height*.46f);
                Group->AddInstance(FTransform(FRotator(Blade*12-13,Scatter.FRandRange(0,180),17),
                    At+Offset,FVector(.027,.047,Height/100.f)),true);
            }
        }
    }
    auto* Fixture=Game.station ? nullptr : LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Basa/Studio/M_StudioFixture.M_StudioFixture"),nullptr,LOAD_NoWarn);
    for(auto& B:basa::Map)
    {
        const bool Hide=B.type==basa::Locker;
        const FName Shape=Hide?"Locker":B.type==basa::Cargo?"Cargo":"Box";
        const FName Finish=Hide?"Ice":Game.station?"Steel":"Sand";
        // The near parapet and arch are shown in section so the paths behind them stay visible.
        const float Height = B.type == basa::Arch ? 1.2f :
            (B.type == basa::Wall && B.z > 0) ? .55f : B.h;
        auto* A=Object(Shape,Finish,WorldPosition(B.x,B.z,Height/2),{B.d*100,B.w*100,Height*100});
        if (Fixture && (Hide || B.type==basa::Cargo)) A->GetStaticMeshComponent()->SetMaterial(0,Fixture);
        if(Shape=="Box") A->GetStaticMeshComponent()->SetCollisionProfileName(TEXT("BlockAllDynamic"));
        Trim(Hide?"Ice":Game.station?"Amber":"Lime",WorldPosition(B.x,B.z,Height-.18f),{B.d*100+5,B.w*100+5,7});
    }
    if (Game.station) Trim("Steel",WorldPosition(0,9,.012f),{26,800,2});
    Trim("Lime",WorldPosition(0,-17.5f,3.2f),{32,425,18});
    for(int S:{-1,1})
    {
        Trim("Lime",WorldPosition(2*S,-17.5f,1.6f),{28,18,320});
        if (Game.station) Trim("Ice",WorldPosition(2.6f*S,11,.015f),{1330,8,2});
        for(int I=-14;I<16;I+=4)
        {
            Trim(Game.station?"Ice":"Amber",WorldPosition(15.96f*S,I,3),{170,15,68});
            Trim("Steel",WorldPosition(15.88f*S,I+1.6f,2.4f),{27,36,480});
        }
    }
    if(!Game.station)
    {
        // The sound desk and equipment stand on the start street. It remains possible
        // to walk past either side and visit the two rows of hands-on stations.
        auto Prop = [&](FName Finish,float X,float Z,float H,FVector Size) {
            return Object("Box",Finish,WorldPosition(X,Z,H),Size);
        };
        BuildSoundDeck();
        BuildStreetDoor();
        auto DrawBench = [&](float X,float Z) {
            Prop("Sand",X,Z,.45,{48,70,90});
            Prop("Steel",X,Z,.95,{63,92,10});
            Prop("Steel",X,Z+.247f,.46,{4,37,5});
        };
        DrawBench(-5,12); DrawBench(5,12);
        DrawBench(-5,7.3); DrawBench(5,7.3);
        auto PlaceOriginal = [&](FName Name,float X,float Z,float FloorHeight,float Yaw,float Scale) {
            const auto* Found=Shapes.Find(Name);
            if (!Found) return;
            const FVector Size=(*Found)->GetBoundingBox().GetSize()*Scale;
            const FVector Location=WorldPosition(X,Z,FloorHeight)+FVector(0,0,Size.Z*.5);
            auto* A=Object(Name,NAME_None,Location,Size);
            A->SetActorRotation(FRotator(0,Yaw,0));
        };
        PlaceOriginal("StudioRoom",-9.8,13.1,-.38,180,1.f);
        // Keep tall façades on the far/east/west sides so the foreground never masks players.
        for(int I=-1;I<=1;I++)
            PlaceOriginal("StreetFacade",I*8.15,-21.5,0,180,1.f);
        for (int S : {-1,1})
            for (float Z : {-13.f,-4.8f,3.4f,11.6f})
                PlaceOriginal("StreetFacade",18.4f*S,Z,0,-90*S,1.f);
        for(int I=0;I<13;I++)
            Trim("Steel",WorldPosition(-15.f+I*2.5f,-20.4f,.02),{9,118,3});
        HiderBag=Object("Box","Amber",FVector::ZeroVector,{21,27,25});
        for(int Z=-15;Z<=6;Z+=5)
            for(int X=-14;X<=14;X+=2)
                Trim("Amber",WorldPosition(X,Z,4.7f+.006f*X*X),{16,16,24});
    }
    else
    {
        for(int X=-14;X<=14;X+=2) Trim("Steel",WorldPosition(X,0,.005f),{3550,2,1});
        for(int Z=-16;Z<=16;Z+=2) Trim("Steel",WorldPosition(0,Z,.005f),{2,3150,1});
    }
    // A small isolated Chaos test. Only these loose objects use rigid body integration.
    for(int I=0;I<4;I++)
    {
        auto* Prop=Object("Ball","Amber",WorldPosition(14,-6.f+I*.55f,1.8f+I*.45f),{28,28,28});
        auto* C=Prop->GetStaticMeshComponent();
        C->SetCollisionProfileName(TEXT("PhysicsActor"));
        C->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
        C->SetSimulatePhysics(true);
    }
    for(int I=0;I<2;I++)
    {
        const FName Look=I?TEXT("LookSproot"):TEXT("LookMigill");
        const auto* Found=Shapes.Find(Look);
        if (Found)
        {
            const FVector Bounds=(*Found)->GetBoundingBox().GetSize();
            const double Scale=I?166./269.72:182./Bounds.Z;
            Bodies[I]=Object(Look,NAME_None,FVector::ZeroVector,Bounds*Scale);
        }
        else Bodies[I]=Object(I?"Sproot":"Migill",I?"Amber":"Ice",FVector::ZeroVector,I?FVector(65,76,166):FVector(52,70,182));
        Clouds[I]=Object("Ball","Fog",FVector::ZeroVector,{640,640,640});
    }
    if (Shapes.Contains(TEXT("LookSproot")))
    {
        auto* Cylinder=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
        constexpr double Centimetres=166./2.6972;
        auto* Silver=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Basa/Studio/M_StudioSilverLead.M_StudioSilverLead"),nullptr,LOAD_NoWarn);
        SprootAppearance.Initialize(*Bodies[1].Get(),Cylinder,Silver?Silver:FinishFor("Steel"),FinishFor("Ice"),
            FVector(-.13,0,1.12-1.3686)*Centimetres,.88*Centimetres,-1.);
    }
    for (int32 I = 0; I < basa::Patrols; ++I)
    {
        const FName Guest=I%3==0?TEXT("StreetGuestA"):I%3==1?TEXT("StreetGuestB"):TEXT("StreetGuestC");
        if (!Game.station && Shapes.Contains(Guest))
        {
            const FVector Size=Shapes[Guest]->GetBoundingBox().GetSize();
            Bots[I]=Object(Guest,NAME_None,FVector::ZeroVector,Size);
        }
        else Bots[I] = Object("Drone", "Red", FVector::ZeroVector, {72, 128, 56});
        auto* Ring = MakeBatch("Red");
        PatrolRings[I] = Ring;
        constexpr int32 Segments = 36;
        const float Radius = basa::PatrolRadius * 100;
        const float DashLength = 1.65f * Radius * FMath::Sin(PI / Segments);
        for (int32 J = 0; J < Segments; ++J)
        {
            const FRotator Radial(0, 360.f * J / Segments, 0);
            const FRotator Tangent(0, Radial.Yaw + 90, 0);
            Ring->AddInstance(FTransform(Tangent, Radial.Vector() * Radius, FVector(DashLength / 100, .09, .018)));
        }
    }
    for(int I=0;I<basa::Caches;I++)
        Items[I]=Object("Core","Lime",WorldPosition(basa::Loot[I].x,basa::Loot[I].z,1.24f),{56,56,94});
    SyncScene();
}

void ABasaGameMode::SyncScene()
{
    for(int I=0;I<2;I++)
    {
        const auto& P=Game.p[I];
        HasWalked[I] |= FMath::Abs(P.x - (I?1.25f:-1.25f))>.001f || FMath::Abs(P.z-16.f)>.001f;
        const float Yaw=!HasWalked[I] ? 165.f : FMath::RadiansToDegrees(FMath::Atan2(P.facingX, -P.facingZ));
        Bodies[I]->SetActorLocationAndRotation(WorldPosition(P.x,P.z,P.y+(I?.83f:.91f)),FRotator(0,Yaw,0));
        Bodies[I]->SetActorHiddenInGame(P.done||P.locker>=0);
        auto& F=Game.fog[I];
        Clouds[I]->SetActorHiddenInGame(F.left<=0);
        Clouds[I]->SetActorLocation(WorldPosition(F.x,F.z,1.15f));
    }
    for(int I=0;I<basa::Patrols;I++)
    {
        auto& D=Game.bots[I];
        const bool Guest=!Game.station && Bots[I]->GetStaticMeshComponent()->GetStaticMesh()->GetPathName().Contains(TEXT("StreetGuest"));
        const double Height=Guest ? Bots[I]->GetStaticMeshComponent()->Bounds.BoxExtent.Z / 100. : (D.disabled>0?.34:1.55);
        const FVector NewLocation=WorldPosition(D.x,D.z,Height);
        const FVector Travel=NewLocation-Bots[I]->GetActorLocation();
        if (Guest && Travel.SizeSquared2D()>0.01) Bots[I]->SetActorRotation(FRotator(0,Travel.Rotation().Yaw,0));
        Bots[I]->SetActorLocation(NewLocation);
        if(I==0 && HiderBag.IsValid()) HiderBag->SetActorLocation(WorldPosition(D.x,D.z,.8f)+Bots[I]->GetActorRightVector()*25.);
        PatrolRings[I]->SetWorldLocation(WorldPosition(D.x, D.z, .045f));
        PatrolRings[I]->SetVisibility(Game.station && D.disabled <= 0);
    }
    for(int I=0;I<basa::Caches;I++) Items[I]->SetActorHiddenInGame(Game.owner[I]!=0);
    const auto& PartnerTask=Street.tasks[1];
    const bool Alarm=Game.p[1].alert>.1f || Game.p[1].stunned>0;
    const bool Pleased=PartnerTask.messageTime>0 && PartnerTask.outcome==basa::Outcome::Success;
    SprootAppearance.Update(Lobby||Suspended||MapOpen?0.f:GetWorld()->GetDeltaSeconds(),Alarm?1:Pleased?2:0);
    SyncStreetDoor();
    FramePlayers();
}

void ABasaGameMode::FramePlayers()
{
    if (Bodies[0].IsValid() && Bodies[1].IsValid() && PlayView.IsValid() && FramedViewport.X>0 && FramedViewport.Y>0)
    {
        // Keep both protagonists in the playable camera while allowing a close shot when together.
        const FVector A=Bodies[0]->GetActorLocation(), B=Bodies[1]->GetActorLocation();
        const FRotator Shot(-33,-9,0);
        const FVector AxisUp=Shot.RotateVector(FVector::UpVector);
        const FVector Span=A-B;
        const double Aspect=double(FramedViewport.X)/FramedViewport.Y;
        const double Width=FMath::Max3(890.,FMath::Abs(FVector::DotProduct(Span,Shot.RotateVector(FVector::RightVector)))+460.,
            (FMath::Abs(FVector::DotProduct(Span,AxisUp))+420.)*Aspect);
        FVector Focus=(A+B)*.5+FVector(80,0,6);
        for (const auto& Task : Street.tasks)
        {
            if (!MapOpen && !Suspended && !Lobby && !Game.result &&
                Task.action==basa::StreetAction::Grinder && Task.grindKind==basa::GrindKind::Jammed)
            {
                // In centimetres; read game time so pauses freeze the view and no drift accumulates.
                const float T=Game.tick*basa::Dt;
                Focus+=Shot.RotateVector(FVector(0,4.5f*FMath::Sin(81*T),2.5f*FMath::Sin(67*T)));
                break;
            }
        }
        PlayView->SetActorLocationAndRotation(Focus-Shot.Vector()*5200,Shot);
        PlayView->GetCameraComponent()->SetOrthoWidth(Width);
    }
}
