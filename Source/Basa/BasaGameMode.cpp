#include "BasaGameMode.h"
#include "WorldHapticCues.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "Misc/App.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Engine/LocalPlayer.h"

namespace
{
    constexpr float HeaderHeight = 38.f;
    constexpr float FooterHeight = 64.f;

    float HudScale(float Width, float Height)
    {
        return FMath::Clamp(FMath::Min(Width / 980.f, Height / 660.f), .55f, 1.8f);
    }

    FString PlayerHint(const basa::Round& Round, int32 Index)
    {
        const auto& Player = Round.p[Index];
        if (Player.done) return TEXT("Біля виходу · чекаємо напарника");
        if (Player.stunned > 0) return TEXT("Оглушення");
        int32 Id;
        const TCHAR* Use = Index == 0 ? TEXT("X / F") : TEXT("X / J");
        switch (Round.action(Index, Id))
        {
            case basa::Take:   return FString::Printf(TEXT("%s   Взяти модуль"), Use);
            case basa::Hide:   return FString::Printf(TEXT("%s   Сховатися"), Use);
            case basa::Leave:  return FString::Printf(TEXT("%s   Вийти зі схованки"), Use);
            case basa::Finish: return FString::Printf(TEXT("%s   Вийти через ворота"), Use);
            case basa::Wait:   return TEXT("Схованку зайнято");
            default: break;
        }
        if (Round.target(Index) >= 0)
            return Index == 0 ? TEXT("Y / R   Оглушити") : TEXT("Y / L   Оглушити");
        return Round.remaining(Index) <= 0 ? TEXT("До зелених воріт") : TEXT("Збирай зелені модулі");
    }
}

void ABasaGameMode::BeginPlay()
{
    Super::BeginPlay();
    if(GetGameInstance()->GetNumLocalPlayers()<2)
        UGameplayStatics::CreatePlayer(this,-1,true);
    MapView = GetWorld()->SpawnActor<ACameraActor>();
    PlayView = GetWorld()->SpawnActor<ACameraActor>();
    for (ACameraActor* View : {MapView.Get(), PlayView.Get()})
    {
        auto* Camera = View->GetCameraComponent();
        Camera->SetProjectionMode(ECameraProjectionMode::Orthographic);
        Camera->SetConstraintAspectRatio(false);
        Camera->bOverrideAspectRatioAxisConstraint = true;
        Camera->SetAspectRatioAxisConstraint(AspectRatio_MaintainXFOV);
    }
    for(int I=0;I<2;I++)
    {
        auto* PC=UGameplayStatics::GetPlayerController(this,I);
        if(!PC)
        {
            UE_LOG(LogTemp,Error,TEXT("BASA needs two local players. Use Standalone Game."));
            SetActorTickEnabled(false);
            return;
        }
        Pads[I]=PC;
        AddTickPrerequisiteActor(PC);
        PC->SetViewTarget(PlayView.Get());
        PC->SetInputMode(FInputModeGameOnly());
    }
    if (FParse::Param(FCommandLine::Get(),TEXT("BasaYard")))
    {
        Game.station=false;
        Lobby=false;
    }
    FrameArena();
    BuildRoom();
}

void ABasaGameMode::StopTouchFeedback()
{
    for (int32 Slot = 0; Slot < basa::Players; ++Slot)
    {
        TouchOutput[Slot].Reset();
        LockCues[Slot].reset();
        StreetCues[Slot].reset();
        UsingGamepad[Slot] = false;
    }
}

void ABasaGameMode::UpdateTouchFeedback(int32 Slot, const basa::Grip& Physical,bool YardEventChanged)
{
    auto& Output = TouchOutput[Slot];
    auto* PC = Pads[Slot].Get();
    const auto* Player = PC->GetLocalPlayer();
    if (!UsingGamepad[Slot] || !Player)
    {
        Output.Reset();
        LockCues[Slot].reset();
        StreetCues[Slot].reset();
        return;
    }

    const auto& Task = Street.tasks[Slot];
    float BandStart = -1.f, BandEnd = -1.f;
    if (Door.owner == Slot)
    {
        BandStart = Door.targetPressure - Door.PressureTolerance;
        BandEnd = Door.targetPressure + Door.PressureTolerance;
    }
    else if (Task.action == basa::StreetAction::Floor && Task.canCatch(Game.p[Slot]))
    {
        BandStart = Task.CatchPressure;
        BandEnd = 1.f;
    }
    else if (Task.action != basa::StreetAction::None && Task.action != basa::StreetAction::Floor && Task.action != basa::StreetAction::Grinder)
    {
        BandStart = Task.targetPressure - Task.PressureTolerance;
        BandEnd = Task.targetPressure + Task.PressureTolerance;
    }
    Output.Update(Player->GetControllerId(), Game.result ? -1.f : BandStart, BandEnd, PC);
    basa::DoorPulse Lock;
    if (Door.owner == Slot)
        Lock = LockCues[Slot].step(Door, Physical);
    else
        LockCues[Slot].reset();
    auto Tool = StreetCues[Slot].step(Task, Physical, Game.p[Slot]);
    basa::DoorPulse Social;
    if(YardEventChanged) {
        switch(Street.social.players[Slot].event) {
            case basa::YardEvent::Found: Social={.19f,.44f,64};break;
            case basa::YardEvent::Accepted: case basa::YardEvent::Shared: Social={.13f,.29f,55};break;
            default: Social={.34f,.09f,90};break;
        }
    }
    auto Contact = basa::worldHapticPulse(Game, Door, Slot);
    // An object transition takes precedence over an incidental touch during the same tick.
    const auto Cue = Lock.milliseconds ? Lock : Tool.milliseconds ? Tool : Social.milliseconds ? Social : Contact;
    if (Cue.milliseconds) Output.Pulse(Cue.low, Cue.high, Cue.milliseconds);
}

void ABasaGameMode::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (MapOpen) GetWorld()->bShouldSimulatePhysics = PhysicsBeforeMap;
    StopTouchFeedback();
    StopFloorAudio();
    Super::EndPlay(EndPlayReason);
}

void ABasaGameMode::FrameArena()
{
    FIntPoint Viewport;
    Pads[0]->GetViewportSize(Viewport.X, Viewport.Y);
    if (Viewport.X <= 0 || Viewport.Y <= 0 || Viewport == FramedViewport) return;
    FramedViewport = Viewport;

    const FRotator Rotation(-60, 0, 0);
    const FVector Up = Rotation.RotateVector(FVector::UpVector);
    FBox Bounds(ForceInit);
    for (const auto& Box : basa::Map)
    {
        Bounds += WorldPosition(Box.x - Box.w / 2, Box.z - Box.d / 2, 0);
        Bounds += WorldPosition(Box.x + Box.w / 2, Box.z + Box.d / 2, Box.h);
    }
    const float Scale = HudScale(Viewport.X, Viewport.Y);
    const float FreeHeight = FMath::Max(1.f, Viewport.Y - (HeaderHeight + FooterHeight) * Scale);
    const FVector Size = Bounds.GetSize();
    // Both maps share these collision bounds. Keep a metre around each edge for player tags and jumps.
    const double UnitsPerPixel = FMath::Max((Size.Y + 200) / Viewport.X,
        (Size.X * Up.X + Size.Z * Up.Z + 200) / FreeHeight);
    const FVector Center = Bounds.GetCenter() + Up * ((HeaderHeight - FooterHeight) * Scale * UnitsPerPixel / 2);
    MapView->SetActorLocationAndRotation(Center - Rotation.Vector()*6000, Rotation);
    MapView->GetCameraComponent()->SetOrthoWidth(UnitsPerPixel*Viewport.X);
    FramePlayers();
}

void ABasaGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    const bool FeedbackFocused = FApp::HasFocus();
    ON_SCOPE_EXIT {
        SyncFloorAudio();
        if (Lobby || Suspended || MapOpen ||
            !FeedbackFocused || !Pads[0].IsValid() || !Pads[1].IsValid())
            StopTouchFeedback();
    };
    if(!Pads[0].IsValid()||!Pads[1].IsValid()) return;
    FrameArena();
    auto* Keyboard=Pads[0].Get();
    auto Tap=[&](const FKey& Key)
    {
        return Pads[0]->WasInputKeyJustPressed(Key)||Pads[1]->WasInputKeyJustPressed(Key);
    };
    basa::Pad Input[2]{};
    int32 Pressed[2]{};
    basa::Grip Grips[2]{}, PhysicalGrips[2]{};
    for(int I=0;I<2;I++)
    {
        auto* PC=Pads[I].Get();
        auto Axis=[PC](FKey Key)
        {
            const float V=PC->GetInputAnalogKeyState(Key);
            return FMath::Sign(V)*FMath::Max(0.f,(FMath::Abs(V)-.16f)/.84f);
        };
        bool PadUsed = false, KeysUsed = false;
        auto Digital=[Keyboard, &KeysUsed](FKey Plus,FKey Minus)
        {
            bool Up = Keyboard->IsInputKeyDown(Plus), Down = Keyboard->IsInputKeyDown(Minus);
            KeysUsed |= Up || Down;
            return float(Up)-float(Down);
        };
        auto& K=Input[I];
        K.x=FMath::Clamp(Axis(EKeys::Gamepad_LeftX)+Digital(I?EKeys::Right:EKeys::D,I?EKeys::Left:EKeys::A),-1.f,1.f);
        K.z=FMath::Clamp(-Axis(EKeys::Gamepad_LeftY)+Digital(I?EKeys::Down:EKeys::S,I?EKeys::Up:EKeys::W),-1.f,1.f);
        auto Bind=[&](int Mask,FKey Button,FKey Key)
        {
            PadUsed |= PC->IsInputKeyDown(Button) || PC->WasInputKeyJustPressed(Button);
            KeysUsed |= Keyboard->IsInputKeyDown(Key) || Keyboard->WasInputKeyJustPressed(Key);
            if(PC->IsInputKeyDown(Button)||Keyboard->IsInputKeyDown(Key)) K.keys|=Mask;
            if(PC->WasInputKeyJustPressed(Button)||Keyboard->WasInputKeyJustPressed(Key)) Pressed[I]|=Mask;
        };
        auto& Grip=Grips[I];
        Grip.leftStickX=PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftX);
        Grip.leftStickY=PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftY);
        Grip.orientationX=PC->GetInputAnalogKeyState(EKeys::Gamepad_RightX);
        Grip.orientationY=PC->GetInputAnalogKeyState(EKeys::Gamepad_RightY);
        Grip.leftPressure=PC->GetInputAnalogKeyState(EKeys::Gamepad_LeftTriggerAxis);
        Grip.rightPressure=PC->GetInputAnalogKeyState(EKeys::Gamepad_RightTriggerAxis);
        const FKey NextKey = I ? EKeys::I : EKeys::T;
        const FKey SignalKey = I ? EKeys::N : EKeys::V;
        const bool PadNext = PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Right);
        const bool PadSignal = PC->IsInputKeyDown(EKeys::Gamepad_DPad_Up);
        Grip.pipeNext = PadNext || Keyboard->WasInputKeyJustPressed(NextKey);
        Grip.signal = PadSignal || Keyboard->IsInputKeyDown(SignalKey);
        PadUsed |= PadNext || PadSignal;
        KeysUsed |= Keyboard->WasInputKeyJustPressed(NextKey) || Keyboard->IsInputKeyDown(SignalKey);
        const bool PadSearch=PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Down);
        const bool PadOffer=PC->WasInputKeyJustPressed(EKeys::Gamepad_DPad_Left);
        const bool KeySearch=Keyboard->WasInputKeyJustPressed(I?EKeys::H:EKeys::B);
        const bool KeyOffer=Keyboard->WasInputKeyJustPressed(I?EKeys::Y:EKeys::C);
        Grip.yardSearch=PadSearch || KeySearch;
        Grip.yardOffer=PadOffer || KeyOffer;
        PadUsed |= PadSearch || PadOffer;
        KeysUsed |= KeySearch || KeyOffer;
        const FKey GripKey=I?EKeys::U:EKeys::E;
        auto& Physical = PhysicalGrips[I];
        Physical = Grip;
        Physical.engage = PC->IsInputKeyDown(EKeys::Gamepad_LeftThumbstick) &&
                          PC->IsInputKeyDown(EKeys::Gamepad_RightThumbstick);
        const bool Chord = Physical.engage || Keyboard->IsInputKeyDown(GripKey);
        Grip.engage=Chord && !GripHeld[I];
        GripHeld[I]=Chord;
        // The keyboard fallback rotates continuously and ramps pressure while held.
        if(!Lobby && !Suspended && !MapOpen && !Game.result && Street.tasks[I].action==basa::StreetAction::Grinder)
        {
            auto Spin=[DeltaSeconds](float Direction,float& Angle,float& X,float& Y) {
                if(Direction==0)return;
                Angle=FMath::UnwindRadians(Angle+Direction*DeltaSeconds*4.8f);
                X=FMath::Cos(Angle);Y=FMath::Sin(Angle);
            };
            Spin(Digital(I?EKeys::Right:EKeys::D,I?EKeys::Left:EKeys::A),LeftAngle[I],Grip.leftStickX,Grip.leftStickY);
            Spin(Digital(I?EKeys::Up:EKeys::W,I?EKeys::Down:EKeys::S),RightAngle[I],Grip.orientationX,Grip.orientationY);
            KeyPressure[I]=0;
        }
        else if(!Lobby && !Suspended && !MapOpen && !Game.result && (Street.tasks[I].action!=basa::StreetAction::None || Door.owner==I))
        {
            const bool Squeeze=Keyboard->IsInputKeyDown(I?EKeys::O:EKeys::Q);
            KeyPressure[I]=FMath::Clamp(KeyPressure[I]+DeltaSeconds*(Squeeze?.65f:-.65f),0.f,1.f);
            if(KeyPressure[I]>.001f)
            {
                Grip.leftPressure=FMath::Max(Grip.leftPressure,KeyPressure[I]);
                Grip.rightPressure=FMath::Max(Grip.rightPressure,KeyPressure[I]);
            }
            const float Rotate=Digital(I?EKeys::Right:EKeys::D,I?EKeys::Left:EKeys::A);
            KeyOrientation[I]=FMath::UnwindRadians(KeyOrientation[I]+Rotate*DeltaSeconds*2.7f);
            if(FMath::Abs(Grip.orientationX)+FMath::Abs(Grip.orientationY)<.18f &&
               (Rotate!=0 || Squeeze || KeyPressure[I]>.001f))
            {
                Grip.orientationX=FMath::Cos(KeyOrientation[I]);
                Grip.orientationY=FMath::Sin(KeyOrientation[I]);
            }
        }
        else {
            KeyPressure[I]=0; KeyOrientation[I]=0;
            if(!Game.station && Door.canReach(Game.p[I]) && Keyboard->IsInputKeyDown(I?EKeys::O:EKeys::Q)) {
                Grip.leftPressure=1;
                Grip.orientationX=Digital(I?EKeys::Right:EKeys::D,I?EKeys::Left:EKeys::A);
                Grip.orientationY=Digital(I?EKeys::Up:EKeys::W,I?EKeys::Down:EKeys::S);
            }
        }
        Bind(basa::Use,EKeys::Gamepad_FaceButton_Left,I?EKeys::J:EKeys::F);
        Bind(basa::Smoke,EKeys::Gamepad_FaceButton_Right,I?EKeys::K:EKeys::G);
        Bind(basa::Stun,EKeys::Gamepad_FaceButton_Top,I?EKeys::L:EKeys::R);
        Bind(basa::Jump,EKeys::Gamepad_FaceButton_Bottom,I?EKeys::M:EKeys::SpaceBar);
        PadUsed |= Physical.engage || Physical.leftPressure>.08f || Physical.rightPressure>.08f ||
            FMath::Abs(Physical.orientationX)+FMath::Abs(Physical.orientationY)>.3f ||
            Axis(EKeys::Gamepad_LeftX)!=0 || Axis(EKeys::Gamepad_LeftY)!=0;
        KeysUsed |= Keyboard->IsInputKeyDown(GripKey) || Keyboard->IsInputKeyDown(I?EKeys::O:EKeys::Q);
        if (PadUsed || KeysUsed) UsingGamepad[I] = PadUsed && !KeysUsed;
    }
    if (!Game.result && (Tap(EKeys::Tab) || Tap(EKeys::Gamepad_Special_Left)))
    {
        Door.suspendInput();
        PlayMenuClick();
        MapOpen = !MapOpen;
        if (MapOpen) PhysicsBeforeMap = GetWorld()->bShouldSimulatePhysics;
        GetWorld()->bShouldSimulatePhysics = !MapOpen && PhysicsBeforeMap;
        for (int32 I = 0; I < basa::Players; ++I)
        {
            Pads[I]->SetViewTarget(MapOpen ? MapView.Get() : PlayView.Get());
            Pending[I] = 0; GripPending[I]=false; PipeNextPending[I]=false; SearchPending[I]=OfferPending[I]=false;
            HeldOnMapClose[I] = MapOpen ? 0 : Input[I].keys;
        }
        return;
    }
    if(Tap(EKeys::F3)) ShowPlan=!ShowPlan;
    if(ShowPlan && (PlanTimer-=DeltaSeconds)<=0){ ReadPlan();PlanTimer=.55f; }
    if (MapOpen) return;
    for (int32 I = 0; I < basa::Players; ++I)
    {
        // A button held while consulting the map becomes usable on its next press.
        HeldOnMapClose[I] &= Input[I].keys & ~Pressed[I];
        Input[I].keys &= ~HeldOnMapClose[I];
        Pressed[I] &= ~HeldOnMapClose[I];
    }
    const bool Accept=Tap(EKeys::Enter)||Tap(EKeys::Gamepad_FaceButton_Bottom);
    if(Game.result||Suspended)
    {
        if(Tap(EKeys::Gamepad_FaceButton_Top)||Tap(EKeys::Home))
        {
            PlayMenuClick();
            Lobby=true;Suspended=false;Game.result=0;
            const bool Team=Game.coop, Orbit=Game.station;
            Street=basa::StreetPlay{};Door=basa::DoorInteraction{};
            Game=basa::Round{};Game.coop=Team;Game.station=Orbit;
            StopTouchFeedback();BuildRoom();return;
        }
        if(Game.result)
        {
            if(Accept)
            {
                PlayMenuClick(true);
                const bool Team=Game.coop, Orbit=Game.station;
                Street=basa::StreetPlay{};Door=basa::DoorInteraction{};
                Game=basa::Round{};Game.coop=Team;Game.station=Orbit;
                Game.p[0].previous=Game.p[1].previous=basa::Jump;
                StopTouchFeedback();BuildRoom();
            }
            return;
        }
    }
    if(Lobby)
    {
        if(Tap(EKeys::Left)||Tap(EKeys::Right)||Tap(EKeys::Gamepad_DPad_Left)||Tap(EKeys::Gamepad_DPad_Right))
            { Game.coop=!Game.coop; PlayMenuClick(); }
        if(Tap(EKeys::Up)||Tap(EKeys::Down)||Tap(EKeys::Gamepad_DPad_Up)||Tap(EKeys::Gamepad_DPad_Down))
        {
            PlayMenuClick(); Game.station=!Game.station;Door=basa::DoorInteraction{};Game.streetDoorOpen=false;BuildRoom();
        }
        if(Accept){PlayMenuClick(true);Lobby=false;Game.p[0].previous=Game.p[1].previous=basa::Jump;}
        return;
    }
    if(Tap(EKeys::P)||Tap(EKeys::Gamepad_Special_Right)||(Suspended&&Accept))
    {
        Door.suspendInput();
        PlayMenuClick(); Suspended=!Suspended;
        for(int I=0;I<2;++I) SearchPending[I]=OfferPending[I]=false;
        GripPending[0]=GripPending[1]=false;
        PipeNextPending[0]=PipeNextPending[1]=false;
        return;
    }
    if(Suspended) return;
    if(!Game.station) {
        if(Tap(EKeys::F6)) Radio.next();
        if(Tap(EKeys::F7)) Radio.muted=!Radio.muted;
    }
    for (int32 I = 0; I < basa::Players; ++I) {
        Pending[I] |= Pressed[I]; GripPending[I]|=Grips[I].engage;
        SearchPending[I] |= Grips[I].yardSearch; OfferPending[I] |= Grips[I].yardOffer;
        PipeNextPending[I] |= Grips[I].pipeNext;
    }
    Accumulator+=FMath::Min(DeltaSeconds,.2f);
    while(Accumulator>=basa::Dt)
    {
        basa::Pad Step[2]={Input[0],Input[1]};
        for(int I=0;I<2;I++){Step[I].keys|=Pending[I];Pending[I]=0;}
        for(int I=0;I<2;++I){
            Grips[I].engage=GripPending[I]; GripPending[I]=false;
            Grips[I].yardSearch=SearchPending[I]; SearchPending[I]=false;
            Grips[I].yardOffer=OfferPending[I]; OfferPending[I]=false;
            Grips[I].pipeNext=PipeNextPending[I]; PipeNextPending[I]=false;
        }
        const basa::StreetAction Before[]={Street.tasks[0].action,Street.tasks[1].action};
        const int PrevPeeker=Door.peeker, PrevOwner=Door.owner, PrevStage=Door.stage;
        const bool WasLocked=Door.locked, WasOpen=Door.open;
        const basa::Person BeforeMove[]={Game.p[0],Game.p[1]};
        Door.step(Game,Step,Grips,Street);
        if(PrevPeeker!=Door.peeker || PrevOwner!=Door.owner || PrevStage!=Door.stage ||
           WasLocked!=Door.locked || WasOpen!=Door.open)
            UE_LOG(LogTemp,Display,TEXT("BASA door peeker=%d owner=%d stage=%d locked=%d open=%d tick=%d"),
                Door.peeker,Door.owner,Door.stage,int(Door.locked),int(Door.open),Game.tick);
        const unsigned LastEvent[]={Street.social.players[0].eventSerial,Street.social.players[1].eventSerial};
        Street.step(Game,Step,Grips);
        for(int I=0;I<2;++I)
            if(Before[I]!=Street.tasks[I].action)
                UE_LOG(LogTemp,Display,TEXT("BASA street player=%d from=%d to=%d outcome=%d tick=%d"),
                    I+1,int(Before[I]),int(Street.tasks[I].action),int(Street.tasks[I].outcome),Game.tick);
        Game.step(Step);
        if(!Game.station && !Game.result) {
            Radio.step();
            YardEvents.step(Game,Door,Street,BeforeMove,Before,
                [this](const basa::YardHit& Hit){ PlayYardHit(Hit); });
        }
        if (FeedbackFocused)
            for (int32 Slot = 0; Slot < basa::Players; ++Slot)
                UpdateTouchFeedback(Slot, PhysicalGrips[Slot],LastEvent[Slot]!=Street.social.players[Slot].eventSerial);
        Accumulator -= basa::Dt;
        if (Game.result) break;
    }
    SyncScene();
    UpdateStreetProp();
}

void ABasaHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* Mode=GetWorld()->GetAuthGameMode<ABasaGameMode>();
    if (!Mode || !Canvas || !GetOwningPlayerController()->IsPrimaryPlayer()) return;

    const auto& Round = Mode->State();
    const bool Map = Mode->IsMapOpen();
    const float W = Canvas->SizeX, H = Canvas->SizeY;
    const float Scale = HudScale(W, H);
    const FLinearColor Ink(.018f, .028f, .047f, .96f), Muted(.67f, .74f, .82f), Lime(.65f, 1.f, .14f);
    const FLinearColor Accent[] = {FLinearColor(.18f, .91f, 1.f), FLinearColor(1.f, .47f, .24f)};
    const TCHAR* Names[] = {TEXT("Migill"), TEXT("Sproot")};
    const TCHAR* Location = Round.station ? TEXT("ОРБІТА") : TEXT("НІЧНИЙ ДВІР");
    const TCHAR* Rule = Round.coop ? TEXT("Кооперація") : TEXT("Дуель");
    auto Label = [&](const FString& S, FLinearColor Color, float X, float Y, float Width, float Height, bool Center = false)
    {
        float TextWidth = 0, TextHeight = 0;
        UFont* Font = GEngine->GetMediumFont();
        GetTextSize(S, TextWidth, TextHeight, Font);
        if (TextWidth <= 0 || TextHeight <= 0 || Width <= 0) return;
        const float Zoom = FMath::Min(Height * Scale / TextHeight, Width / TextWidth);
        DrawText(S, Color, X + (Center ? (Width - TextWidth * Zoom) / 2 : 0), Y, Font, Zoom);
    };

    const float Margin = 12 * Scale;
    DrawRect(Ink, 0, 0, W, HeaderHeight * Scale);
    const FString Heading = Map ? FString::Printf(TEXT("Тактична мапа   /   %s"), Location)
                                : FString::Printf(TEXT("%s   /   %s"), Location, Rule);
    Label(Heading, Map ? Lime : FLinearColor::White, Margin, 9 * Scale, W * .32f - Margin, 20);
    const FString Goal = Round.coop
        ? FString::Printf(TEXT("Модулі   %d / %d"), basa::Caches - Round.remaining(0), basa::Caches)
        : FString(TEXT("3 модулі й вихід"));
    Label(Goal, Lime, W * .33f, 9 * Scale, W * .34f, 20, true);
    const int32 Seconds = 180 - Round.tick / basa::Rate;
    const FString Clock = FString::Printf(TEXT("%d:%02d%s"), Seconds / 60, Seconds % 60,
        Round.station ? (Round.low() ? TEXT("   ·   0.3 G") : TEXT("   ·   1 G")) : TEXT(""));
    const FString ClockAndMapKey = (Map || Round.result) ? Clock : FString::Printf(TEXT("%s     Tab / View   Мапа"), *Clock);
    Label(ClockAndMapKey, FLinearColor::White, W * .67f, 9 * Scale, W * .33f - Margin, 19, true);

    if (!Map && (Mode->IsLobby() || Mode->IsSuspended() || Round.result))
    {
        const bool Lobby = Mode->IsLobby();
        const float CardW = FMath::Min(W - 2 * Margin, 568 * Scale);
        const float CardH = (Lobby ? 263 : 108) * Scale;
        const float X = (W - CardW) / 2, Y = (H - CardH) / 2;
        DrawRect(Ink, X, Y, CardW, CardH);
        DrawRect(Lime, X, Y, CardW, 2 * Scale);
        const TCHAR* Results[] = {TEXT(""), TEXT("Переміг Migill"), TEXT("Переміг Sproot"),
            TEXT("Командна перемога"), TEXT("Нічия"), TEXT("Час вийшов")};
        Label(Lobby ? TEXT("BASA") : Round.result ? Results[Round.result] : TEXT("Пауза"),
            Lime, X + Margin, Y + 10 * Scale, CardW - 2 * Margin, 32, true);
        if (Lobby)
        {
            Label(FString::Printf(TEXT("← →   %s       ↑ ↓   %s"), Rule, Location), FLinearColor::White,
                X + Margin, Y + 53 * Scale, CardW - 2 * Margin, 20, true);
            Label(Round.coop ? TEXT("Зберіть п’ять модулів на двох і разом вийдіть через ворота.")
                             : TEXT("Збери три модулі та першим вийди через ворота."),
                Muted, X + Margin, Y + 81 * Scale, CardW - 2 * Margin, 16, true);
            const TCHAR* Controls[4][6] = {
                {TEXT(""), TEXT("Рух"), TEXT("Дія"), TEXT("Дим"), TEXT("Оглушення"), TEXT("Стрибок")},
                {TEXT("Геймпад"), TEXT("Лівий стік"), TEXT("□"), TEXT("○"), TEXT("△"), TEXT("×")},
                {Names[0], TEXT("WASD"), TEXT("F"), TEXT("G"), TEXT("R"), TEXT("Пробіл")},
                {Names[1], TEXT("Стрілки"), TEXT("J"), TEXT("K"), TEXT("L"), TEXT("M")}
            };
            const float CellW = (CardW - 2 * Margin) / 6;
            for (int32 Row = 0; Row < 4; ++Row)
                for (int32 Col = 0; Col < 6; ++Col)
                    Label(Controls[Row][Col], Row >= 2 ? Accent[Row - 2] : Muted,
                        X + Margin + Col * CellW, Y + (113 + 22 * Row) * Scale, CellW, 16, true);
            Label(TEXT("A / Enter   Почати раунд"), Lime, X + Margin, Y + 210 * Scale, CardW - 2 * Margin, 22, true);
            Label(Round.station ? TEXT("Start / P   Пауза       Tab / View   Мапа       F3   Ескіз")
                                : TEXT("P   Пауза     Tab   Мапа     F3   Ескіз     F6   Наступний біт     F7   Музика"), Muted, X + Margin, Y + 238 * Scale, CardW - 2 * Margin, 15, true);
        }
        else
        {
            const TCHAR* Action = Round.result ? TEXT("A / Enter   Зіграти ще") : TEXT("A / Enter   Продовжити");
            Label(FString::Printf(TEXT("%s       Y / Home   Меню"), Action), FLinearColor::White,
                X + Margin, Y + 60 * Scale, CardW - 2 * Margin, 19, true);
        }
        return;
    }

    for (int32 I = 0; I < basa::Caches; ++I)
    {
        if (Round.owner[I]) continue;
        const auto& Loot = basa::Loot[I];
        const FVector At = Project(Mode->WorldPosition(Loot.x, Loot.z, 1.24f));
        auto Diamond = [&](float Side, FLinearColor Color)
        {
            const FVector2D Size(Side * Scale, Side * Scale);
            FCanvasTileItem Tile(FVector2D(At.X, At.Y) - Size / 2, Size, Color);
            Tile.PivotPoint = FVector2D(.5, .5);
            Tile.Rotation.Yaw = 45;
            Canvas->DrawItem(Tile);
        };
        Diamond(13, Ink);
        Diamond(9, Lime);
    }

    FVector Anchors[basa::Players];
    for (int32 I = 0; I < basa::Players; ++I)
    {
        const auto& P = Round.p[I];
        FVector At = Mode->WorldPosition(P.x, P.z, P.y + 1.8f);
        if (P.locker >= 0)
        {
            const auto& Locker = basa::Map[P.locker];
            At = Mode->WorldPosition(Locker.x, Locker.z, Locker.h);
        }
        Anchors[I] = Project(At);
    }
    const float Tag = 18 * Scale;
    const bool Close = FMath::Abs(Anchors[0].X - Anchors[1].X) < Tag + 2 * Scale &&
        FMath::Abs(Anchors[0].Y - Anchors[1].Y) < Tag + 2 * Scale;
    const int32 Left = Anchors[0].X <= Anchors[1].X ? 0 : 1;
    for (int32 I = 0; I < basa::Players; ++I)
    {
        const float Shift = Close ? (I == Left ? -Tag : Tag) * .6f : 0;
        const float X = Anchors[I].X + Shift, Y = Anchors[I].Y - Tag - 5 * Scale;
        if (Round.station || Mode->DoorState().open || !basa::DoorInteraction::inside(Round.p[I]))
        {
            DrawLine(X, Y + Tag, Anchors[I].X, Anchors[I].Y, Accent[I], 2 * Scale);
            DrawRect(Ink, X - Tag / 2, Y, Tag, Tag);
            Label(I == 0 ? TEXT("1") : TEXT("2"), Accent[I], X - Tag / 2, Y + Scale, Tag, 16, true);
        }
        if (Map) continue;

        const auto& P = Round.p[I];
        const float CardX = W * .5f * I, CardW = W * .5f - Scale, CardY = H - FooterHeight * Scale;
        DrawRect(Ink, CardX, CardY, CardW, FooterHeight * Scale);
        DrawRect(Accent[I], CardX, CardY, 3 * Scale, FooterHeight * Scale);
        const FString Smoke = P.smoke > 0
            ? FString::Printf(TEXT("Дим за %d с"), FMath::CeilToInt(P.smoke)) : FString(TEXT("Дим готовий"));
        const FString Status = FString::Printf(TEXT("%d   %s     %d мод.     %s"), I + 1, Names[I], P.score, *Smoke);
        Label(Status, Accent[I], CardX + Margin, CardY + 6 * Scale, CardW - 2 * Margin, 18);
        Label(PlayerHint(Round, I), FLinearColor::White, CardX + Margin, CardY + 30 * Scale, CardW - 2 * Margin, 18);
        DrawRect(FLinearColor(.19f, .22f, .26f), CardX + Margin, H - 7 * Scale, CardW - 2 * Margin, 3 * Scale);
        DrawRect(FLinearColor(1.f, .15f, .11f), CardX + Margin, H - 7 * Scale, (CardW - 2 * Margin) * P.alert, 3 * Scale);
    }
    if(!Round.station) DrawStreetHUD(*Mode,Scale);
    if (Map)
    {
        const float Top = H - FooterHeight * Scale;
        DrawRect(Ink, 0, Top, W, FooterHeight * Scale);
        Label(TEXT("1   Migill"), Accent[0], Margin, Top + 6 * Scale, W * .18f - Margin, 17, true);
        Label(TEXT("2   Sproot"), Accent[1], W * .18f, Top + 6 * Scale, W * .18f, 17, true);
        Label(TEXT("Ромб   ·   Модуль"), Lime, W * .36f, Top + 6 * Scale, W * .27f, 17, true);
        Label(Round.station?TEXT("Кільце · Радіус патруля"):TEXT("Двір · Гість із сумкою лишає схованки"), Muted, W * .63f, Top + 6 * Scale, W * .37f - Margin, 17, true);
        const TCHAR* Back = Mode->IsLobby() ? TEXT("До лобі") : Mode->IsSuspended() ? TEXT("До паузи") : TEXT("До гри");
        Label(FString::Printf(TEXT("Tab / View   %s"), Back), FLinearColor::White, Margin, Top + 34 * Scale,
            W - 2 * Margin, 19, true);
    }
}

// Development overlay only. The board never writes level geometry or source.
void ABasaGameMode::ReadPlan()
{
#if ENABLE_DRAW_DEBUG
    FString Raw;
    const FString File=FPaths::Combine(FPaths::ProjectSavedDir(),TEXT("Design/layout.json"));
    if(!FFileHelper::LoadFileToString(Raw,*File)) return;
    TSharedPtr<FJsonObject> Root;
    const auto Reader=TJsonReaderFactory<>::Create(Raw);
    if(!FJsonSerializer::Deserialize(Reader,Root)||!Root.IsValid()) return;
    const TArray<TSharedPtr<FJsonValue>>* Marks=nullptr;
    if(!Root->TryGetArrayField(Game.station?TEXT("station"):TEXT("yard"),Marks)) return;
    int Budget=3000;
    for(const auto& V:*Marks)
    {
        const auto M=V->AsObject();
        if(!M.IsValid()) continue;
        const TArray<TSharedPtr<FJsonValue>>* Points=nullptr;
        if(!M->TryGetArrayField(TEXT("pts"),Points)||Points->IsEmpty()) continue;
        const FString Id=M->GetStringField(TEXT("ink"));
        FColor C=Id==TEXT("lime")?FColor(202,250,98):Id==TEXT("aqua")?FColor::Cyan:
            Id==TEXT("coral")?FColor(255,128,107):FColor(190,155,255);
        auto Line=[&](FVector A,FVector B){DrawDebugLine(GetWorld(),A,B,C,false,.6f,1,4);};
        FVector Start=FVector::ZeroVector,Prev=Start;
        int N=0;
        for(const auto& Pt:*Points)
        {
            if(--Budget<0)return;
            const auto& Pair=Pt->AsArray();
            if(Pair.Num()!=2) continue;
            const FVector Q = WorldPosition(Pair[0]->AsNumber(), Pair[1]->AsNumber(), .18f);
            if(!N) Start=Q;
            else if(M->GetStringField(TEXT("kind"))==TEXT("rect"))
            {
                const FVector U(Start.X,Q.Y,18),W(Q.X,Start.Y,18);
                Line(Start,U);Line(U,Q);Line(Q,W);Line(W,Start);
            }
            else Line(Prev,Q);
            Prev=Q;N++;
        }
        if(N==1) DrawDebugSphere(GetWorld(),Start,25,10,C,false,.6f,1,3);
        if(N==2&&M->GetStringField(TEXT("kind"))==TEXT("arrow"))
            DrawDebugDirectionalArrow(GetWorld(),Start,Prev,70,C,false,.6f,1,4);
        const FString Note=M->GetStringField(TEXT("label"));
        if(!Note.IsEmpty())DrawDebugString(GetWorld(),Start+FVector(0,0,90),Note,nullptr,C,.6f,true);
    }
#endif
}
