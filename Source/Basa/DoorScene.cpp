#include "BasaGameMode.h"
#include "Components/SceneCaptureComponent2D.h"
#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Engine/PointLight.h"
#include "Engine/SceneCapture2D.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

UTextureRenderTarget2D* ABasaGameMode::GetDoorPeekTexture(int32 Slot) const
{
    if (Slot < 0 || Slot != DoorCaptureSlot || Slot != DoorState().peeker ||
        DoorState().open || Lobby || Suspended || MapOpen || Game.result || Game.station)
        return nullptr;
    return DoorTarget.Get();
}

void ABasaGameMode::BuildStreetDoor()
{
    using Door = basa::DoorInteraction;
    const float CenterZ = (Door::BackZ + Door::FrontZ) * .5f;
    const float RoomWidth = Door::RightX - Door::LeftX;
    const float RoomDepth = Door::FrontZ - Door::BackZ;
    const float WallThickness = Door::HalfWall * 200.f;
    const float Shoulder = RoomWidth * .5f - Door::HalfOpening;
    auto Box = [&](FName Finish, float X, float Z, float H, FVector Size) {
        return Object("Box", Finish, WorldPosition(X, Z, H), Size);
    };
    auto Interior = [&](FName Finish, float X, float Z, float H, FVector Size) {
        auto* Part = Box(Finish, X, Z, H, Size);
        auto* Mesh = Part->GetStaticMeshComponent();
        Mesh->SetCastShadow(false);
        Mesh->SetLightingChannels(true, true, false);
        Mesh->SetVisibleInRayTracing(false);
        Mesh->SetAffectDistanceFieldLighting(false);
        Mesh->SetVisibleInSceneCaptureOnly(true);
        DoorInterior.Add(Part);
        return Part;
    };

    // Upper shell lifts as a group when the shutter opens. The low outline
    // remains on the shared camera so the solid wall footprint stays legible.
    auto Wall = [&](float X, float Z, float Depth, float Width) {
        Box("Steel", X, Z, .25f, {Depth, Width, 50});
        DoorCutaway.Add(Box("Steel", X, Z, 1.65f, {Depth, Width, 230}));
    };
    Wall(Door::CenterX, Door::BackZ, WallThickness, 100*RoomWidth);
    for (float X : {Door::LeftX, Door::RightX})
    {
        Wall(X, CenterZ, 100*RoomDepth+WallThickness, WallThickness);
        const float Side = X < Door::CenterX ? 1.f : -1.f;
        Wall(X + Side*Shoulder*.5f, Door::FrontZ, WallThickness, 100*Shoulder);
    }
    DoorCutaway.Add(Box("Deck", Door::CenterX, CenterZ, 2.85f, {RoomDepth*100+16, RoomWidth*100+16, 14}));
    for (float X : {Door::LeftX+.35f, Door::RightX-.35f})
        DoorCutaway.Add(Box("Steel", X, CenterZ, 2.95f, {RoomDepth*100, 8, 8}));
    DoorCutaway.Add(Box("Steel", Door::CenterX, Door::FrontZ, 2.54f, {22, Door::HalfOpening*200+12, 54}));
    DoorCutaway.Add(Box("Deck", Door::CenterX, Door::FrontZ, 1.12f, {WallThickness, Door::HalfOpening*200, 224}));
    for (int Slat=1; Slat<=7; ++Slat)
        DoorCutaway.Add(Box("Steel", Door::CenterX, Door::FrontZ+.10f, .29f*Slat, {3, Door::HalfOpening*200-8, 3}));
    DoorCutaway.Add(Box("Amber", Door::CenterX, Door::FrontZ+.1f, 1.35f, {6, 12, 20}));
    DoorCutaway.Add(Box("Deck", Door::CenterX, Door::FrontZ+.14f, 1.36f, {3, 5, 6}));
    DoorLamp = Box("Red", Door::CenterX+Door::HalfOpening+.12f, Door::FrontZ+.115f, .48f, {5, 17, 15});
    Box("Amber", Door::CenterX, Door::FrontZ+.14f, .025f, {27, Door::HalfOpening*200, 4});

    // A lit equipment rack and a moving amber indicator share one transform
    // between the lens view and the open-room cutaway.
    Interior("Deck", Door::CenterX, CenterZ, .035f, {RoomDepth*100-12, RoomWidth*100-12, 6});
    Interior("Steel", Door::CenterX, Door::BackZ+.12f, 1.35f, {12, RoomWidth*100-18, 268});
    Interior("Deck", Door::CenterX, Door::BackZ+.38f, 1.15f, {42, 215, 136});
    Interior("Ice", Door::CenterX, Door::BackZ+.60f, 1.25f, {4, 192, 6});
    for (int Index=-4; Index<=4; ++Index)
        Interior("Steel", Door::CenterX+.2f*Index, Door::BackZ+.61f, 1.40f, {3, 3, 12});
    DoorCarriage = Interior("Amber", Door::CenterX, Door::BackZ+.66f, 1.29f, {17, 26, 40});
    for (float X : {Door::CenterX-1.42f, Door::CenterX+1.42f})
    {
        Interior("Deck", X, Door::BackZ+.39f, .80f, {44, 44, 150});
        Interior("Lime", X, Door::BackZ+.62f, 1.31f, {4, 26, 7});
    }

    // A work light on its own channel keeps the rack readable through the lens
    // without illuminating the shutter or giving away motion on the street.
    auto* RackLight = GetWorld()->SpawnActor<APointLight>(
        WorldPosition(Door::CenterX, Door::BackZ+1.6f, 1.95f), FRotator::ZeroRotator);
    Built.Add(RackLight);
    auto* Bulb = RackLight->PointLightComponent.Get();
    Bulb->SetMobility(EComponentMobility::Movable);
    Bulb->SetLightingChannels(false, true, false);
    Bulb->SetCastShadows(false);
    Bulb->SetAttenuationRadius(320.f);
    Bulb->SetIntensity(1250.f);
    Bulb->SetLightColor(FLinearColor(.74f,.85f,1.f));

    auto* Capture = GetWorld()->SpawnActor<ASceneCapture2D>(
        WorldPosition(Door::CenterX, Door::FrontZ-.12f, 1.36f), FRotator::ZeroRotator);
    Built.Add(Capture);
    DoorCapture = Capture;
    auto* Lens = Capture->GetCaptureComponent2D();
    Lens->bCaptureEveryFrame = false;
    Lens->bAlwaysPersistRenderingState = true;
    Lens->bCaptureOnMovement = false;
    Lens->FOVAngle = 39.f;
    Lens->MaxViewDistanceOverride = 510.f;
    Lens->PrimitiveRenderMode = ESceneCapturePrimitiveRenderMode::PRM_UseShowOnlyList;
    Lens->CaptureSource = SCS_FinalColorLDR;
    Lens->ShowFlags.SetMotionBlur(false);
    Lens->ShowFlags.SetEyeAdaptation(false);
    for (auto& Part : DoorInterior)
        Lens->ShowOnlyActorComponents(Part.Get());
}

void ABasaGameMode::SyncStreetDoor()
{
    if (Game.station || !DoorCapture.IsValid()) return;
    using Door = basa::DoorInteraction;
    const auto& State = DoorState();
    if (!DoorWasOpen.IsSet() || DoorWasOpen.GetValue() != State.open)
    {
        for (auto& Part : DoorCutaway)
            Part->SetActorHiddenInGame(State.open);
        for (auto& Part : DoorInterior)
            Part->GetStaticMeshComponent()->SetVisibleInSceneCaptureOnly(!State.open);
        DoorWasOpen = State.open;
    }
    auto* Lamp = DoorLamp->GetStaticMeshComponent();
    auto* Signal = FinishFor(State.locked ? "Red" : "Lime");
    if (Lamp->GetMaterial(0) != Signal) Lamp->SetMaterial(0, Signal);
    const float SliderX = Door::CenterX + .80f*FMath::Sin(Game.tick*basa::Dt*1.65f);
    DoorCarriage->SetActorLocation(WorldPosition(SliderX, Door::BackZ+.66f, 1.29f));

    if (State.peeker < 0 || State.open || Lobby || Suspended || MapOpen || Game.result)
    {
        DoorCaptureSlot = INDEX_NONE;
        return;
    }
    if (DoorCaptureSlot == State.peeker && Game.tick >= DoorCaptureTick && Game.tick-DoorCaptureTick < 3)
        return;
    auto* Lens = DoorCapture->GetCaptureComponent2D();
    if (!DoorTarget)
    {
        DoorTarget = NewObject<UTextureRenderTarget2D>(this);
        DoorTarget->RenderTargetFormat = RTF_RGBA8_SRGB;
        DoorTarget->ClearColor = FLinearColor::Black;
        DoorTarget->InitAutoFormat(384, 256);
        Lens->TextureTarget = DoorTarget;
    }
    Lens->SetWorldRotation(FRotator(-3.f + 10.f*State.lookY, 16.f*State.lookX, 0));
    Lens->CaptureScene();
    DoorCaptureTick = Game.tick;
    DoorCaptureSlot = State.peeker;
}
