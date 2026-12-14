#include "BasaGameMode.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"

// Positions are fractions of the moving piece's bounds; part dimensions are world centimetres.
void ABasaGameMode::DressStreetPiece(AStaticMeshActor* Piece, basa::StreetAction Action)
{
    auto* Parent = Piece->GetStaticMeshComponent();
    auto* Cylinder = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    if (!Cylinder) return;
    auto Part = [&](UStaticMesh* Mesh, FName Finish, FVector At, FVector Size, FRotator Rotation=FRotator::ZeroRotator)
    {
        auto* C = NewObject<UStaticMeshComponent>(Piece);
        Piece->AddInstanceComponent(C);
        C->SetMobility(EComponentMobility::Movable);
        C->SetStaticMesh(Mesh);
        C->SetMaterial(0,FinishFor(Finish));
        C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->SetupAttachment(Parent);
        C->SetAbsolute(false,false,true);
        C->SetRelativeLocation(At*100.);
        C->SetRelativeRotation(Rotation);
        C->SetWorldScale3D(Size/Mesh->GetBoundingBox().GetSize());
        C->RegisterComponent();
    };
    using A = basa::StreetAction;
    if (Action == A::Drawer)
    {
        Part(Cube.Get(),"Steel",{-.53,0,0},{3,65,21});
        for (double Side:{-.15,.15}) Part(Cube.Get(),"Amber",{-.62,Side,0},{7,2.5,2.5});
        Part(Cube.Get(),"Steel",{-.73,0,0},{2.5,21,3.5});
        Part(Cube.Get(),"Amber",{-.58,.34,.2},{1.4,8,2});
    }
    else if (Action == A::Grinder)
    {
        Parent->SetStaticMesh(Cylinder);
        Part(Cylinder,"Amber",{0,0,.35},{30,30,3});
        Part(Cylinder,"Steel",{0,0,.53},{27,27,3});
        for (int32 I=0;I<12;++I)
        {
            const double Phi=I*UE_TWO_PI/12;
            Part(Cube.Get(),"Sand",{.46*FMath::Cos(Phi),.46*FMath::Sin(Phi),.14},
                {2,2,4.6},FRotator(0,FMath::RadiansToDegrees(Phi),0));
        }
        Part(Cube.Get(),"Amber",{.16,0,.71},{8,2,1.3});
    }
    else if (Action == A::Screen)
    {
        Parent->SetMaterial(0,FinishFor("Sand"));
        Part(Cube.Get(),"Steel",{0,-.27,-.23},{13,13,4});
        for (int32 I=0;I<7;++I)
            Part(Cube.Get(),"Fog",{-.39+I*.13,-.39,-.52},{.9,9,3.9});
    }
    else if (Action == A::SmokeBreak)
    {
        // A copper bowl, recessed opening and tapered mouthpiece read from above.
        Part(Cylinder,"Amber",{0,0,.32},{19,19,7});
        Part(Cylinder,"Deck",{0,0,.52},{14,14,1.7});
        Part(Cylinder,"Sand",{0,-.8,-.08},{5.4,5.4,28},FRotator(0,0,80));
        Part(Cylinder,"Steel",{0,-1.69,.13},{4.3,4.3,13},FRotator(0,0,65));

    }
}

void ABasaGameMode::BuildSoundDeck()
{
    // One instance batch per surface keeps the seams, streaks and nail heads inexpensive.
    auto* Deck=Object("Box","Steel",WorldPosition(-1.25f,13.5f,-.035f),{615,215,7});
    auto Batch=[&](FName Finish)
    {
        auto* C=NewObject<UInstancedStaticMeshComponent>(Deck);
        Deck->AddInstanceComponent(C); C->SetMobility(EComponentMobility::Movable);
        C->SetStaticMesh(Cube); C->SetMaterial(0,FinishFor(Finish)); C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        C->RegisterComponent(); return C;
    };
    auto* Boards=Batch("Sand"); auto* Grain=Batch("Steel");
    auto Place=[](UInstancedStaticMeshComponent* C,FVector World,FVector Size)
    {
        C->AddInstance(FTransform(FQuat::Identity,World,Size/100.),true);
    };
    for(int32 I=0;I<22;++I)
    {
        const float Z=10.63f+I*.274f;
        Place(Boards,WorldPosition(-1.25f,Z,.013f),{26.8,213,2.6});
        const float Split=-1.85f+(I%4)*.36f;
        Place(Grain,WorldPosition(Split,Z,.028f),{26.5,1.1,.35});
        for(int32 J=0;J<3;++J)
        {
            const float X=-2.00f+J*.58f+FMath::Sin(float(I+J))*.19f;
            Place(Grain,WorldPosition(X,Z-.07f+J*.055f,.029f),{.36,18.+5*(I%3),.15});
        }
        for(const float X:{-2.22f,-.28f}) Place(Grain,WorldPosition(X,Z,.03f),{1.3,1.3,.24});
    }
    SoundTable=Object("Box","Sand",WorldPosition(-1.25f,10.05f,.95f),{62,145,12});
    for(float X:{-1.85f,-.65f}) for(float Z:{9.83f,10.27f})
        Object("Box","Steel",WorldPosition(X,Z,.45f),{6,6,90});
    const float X=.30f, Z=10.30f;
    Object("Box","Steel",WorldPosition(X,Z,.52f),{59,77,104});
    // Two recessed cones on the side facing the entrance.
    for(float H:{.30f,.75f})
    {
        Object("Ball","Deck",WorldPosition(X,Z+.295f,H),{8,39,39});
        Object("Ball","Sand",WorldPosition(X,Z+.329f,H),{5,30,30});
        Object("Ball","Steel",WorldPosition(X,Z+.355f,H),{5,13,13});
    }
}
