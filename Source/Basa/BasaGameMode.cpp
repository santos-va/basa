#include "BasaGameMode.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameInstance.h"
#include "Engine/LocalPlayer.h"
#include "Engine/World.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "DrawDebugHelpers.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

void ABasaGameMode::BeginPlay()
{
    Super::BeginPlay();
    if(GetGameInstance()->GetNumLocalPlayers()<2)
        UGameplayStatics::CreatePlayer(this,-1,true);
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
        Views[I]=GetWorld()->SpawnActor<ACameraActor>();
        Views[I]->GetCameraComponent()->bConstrainAspectRatio=false;
        Views[I]->GetCameraComponent()->SetFieldOfView(83);
        PC->SetViewTarget(Views[I].Get());
        PC->SetInputMode(FInputModeGameOnly());
    }
    BuildRoom();
}

int32 ABasaGameMode::Slot(const APlayerController* PC) const { return Pads[1].Get()==PC?1:0; }

void ABasaGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);
    if(!Pads[0].IsValid()||!Pads[1].IsValid()) return;
    auto* Keyboard=Pads[0].Get();
    auto Tap=[&](const FKey& Key)
    {
        return Pads[0]->WasInputKeyJustPressed(Key)||Pads[1]->WasInputKeyJustPressed(Key);
    };
    if(Tap(EKeys::F3)) ShowPlan=!ShowPlan;
    if(ShowPlan && (PlanTimer-=DeltaSeconds)<=0){ ReadPlan();PlanTimer=.55f; }
    const bool Accept=Tap(EKeys::Enter)||Tap(EKeys::Gamepad_FaceButton_Bottom);
    if(Game.result||Suspended)
    {
        if(Tap(EKeys::Gamepad_FaceButton_Top)||Tap(EKeys::Home))
        {
            Lobby=true;Suspended=false;Game.result=0;
            const bool Team=Game.coop, Orbit=Game.station;
            Game=basa::Round{};Game.coop=Team;Game.station=Orbit;
            BuildRoom();return;
        }
        if(Game.result)
        {
            if(Accept)
            {
                const bool Team=Game.coop, Orbit=Game.station;
                Game=basa::Round{};Game.coop=Team;Game.station=Orbit;
                BuildRoom();
            }
            return;
        }
    }
    if(Lobby)
    {
        if(Tap(EKeys::Left)||Tap(EKeys::Right)||Tap(EKeys::Gamepad_DPad_Left)||Tap(EKeys::Gamepad_DPad_Right))
            Game.coop=!Game.coop;
        if(Tap(EKeys::Up)||Tap(EKeys::Down)||Tap(EKeys::Gamepad_DPad_Up)||Tap(EKeys::Gamepad_DPad_Down))
        {
            Game.station=!Game.station;BuildRoom();
        }
        if(Accept){Lobby=false;Game.p[0].previous=Game.p[1].previous=basa::Jump;}
        return;
    }
    if(Tap(EKeys::P)||Tap(EKeys::Gamepad_Special_Right)||(Suspended&&Accept))
    {
        Suspended=!Suspended;
        return;
    }
    if(Suspended) return;
    basa::Pad Input[2]{};
    for(int I=0;I<2;I++)
    {
        auto* PC=Pads[I].Get();
        auto Axis=[PC](FKey Key)
        {
            const float V=PC->GetInputAnalogKeyState(Key);
            return FMath::Sign(V)*FMath::Max(0.f,(FMath::Abs(V)-.16f)/.84f);
        };
        auto Digital=[Keyboard](FKey Plus,FKey Minus)
        {
            return float(Keyboard->IsInputKeyDown(Plus))-float(Keyboard->IsInputKeyDown(Minus));
        };
        auto& K=Input[I];
        K.x=FMath::Clamp(Axis(EKeys::Gamepad_LeftX)+Digital(I?EKeys::Right:EKeys::D,I?EKeys::Left:EKeys::A),-1.f,1.f);
        K.z=FMath::Clamp(-Axis(EKeys::Gamepad_LeftY)+Digital(I?EKeys::Down:EKeys::S,I?EKeys::Up:EKeys::W),-1.f,1.f);
        K.turn=FMath::Clamp(Axis(EKeys::Gamepad_RightX)+Digital(I?EKeys::Period:EKeys::E,I?EKeys::Comma:EKeys::Q),-1.f,1.f);
        K.tilt=Axis(EKeys::Gamepad_RightY);
        auto Bind=[&](int Mask,FKey Button,FKey Key)
        {
            if(PC->IsInputKeyDown(Button)||Keyboard->IsInputKeyDown(Key)) K.keys|=Mask;
            if(PC->WasInputKeyJustPressed(Button)||Keyboard->WasInputKeyJustPressed(Key)) Pending[I]|=Mask;
        };
        Bind(basa::Use,EKeys::Gamepad_FaceButton_Left,I?EKeys::J:EKeys::F);
        Bind(basa::Smoke,EKeys::Gamepad_FaceButton_Right,I?EKeys::K:EKeys::G);
        Bind(basa::Stun,EKeys::Gamepad_FaceButton_Top,I?EKeys::L:EKeys::R);
        Bind(basa::Jump,EKeys::Gamepad_FaceButton_Bottom,I?EKeys::M:EKeys::SpaceBar);
        Bind(basa::Camera,EKeys::Gamepad_RightThumbstick,I?EKeys::N:EKeys::C);
    }
    Accumulator+=FMath::Min(DeltaSeconds,.2f);
    while(Accumulator>=basa::Dt)
    {
        basa::Pad Step[2]={Input[0],Input[1]};
        for(int I=0;I<2;I++){Step[I].keys|=Pending[I];Pending[I]=0;}
        Game.step(Step);Accumulator-=basa::Dt;
    }
    SyncScene();
}

void ABasaHUD::DrawHUD()
{
    Super::DrawHUD();
    const auto* Mode=GetWorld()->GetAuthGameMode<ABasaGameMode>();
    if(!Mode||!Canvas) return;
    const auto& R=Mode->State();
    const int I=Mode->Slot(GetOwningPlayerController());
    const auto& P=R.p[I];
    const FLinearColor Ink(.03f,.05f,.1f,.88f),Lime(.56f,1,.08f),White(1,1,1);
    const float W=Canvas->SizeX,H=Canvas->SizeY,Scale=FMath::Clamp(W/580.f,.7f,1.65f);
    auto TextAt=[&](const FString& S,float Y,FLinearColor C)
    {
        DrawText(S,C,18,Y,GEngine->GetMediumFont(),Scale,false);
    };
    DrawRect(Ink,0,0,W,67*Scale);
    TextAt(FString::Printf(TEXT("%s   •   %d / %d    |    %ds    |    %s"),
        I?TEXT("Sproot"):TEXT("Migill"),(R.coop?5:3)-R.remaining(I),R.coop?5:3,
        180-R.tick/basa::Rate,R.low()?TEXT("0.3 G"):TEXT("1 G")),8*Scale,Lime);
    TextAt(FString::Printf(TEXT("B   Дим  %.0f с      A   Стрибок      R3   Камера"),FMath::CeilToFloat(P.smoke)),33*Scale,White);
    DrawRect(FLinearColor::Red,0,63*Scale,W*P.alert,4*Scale);
    if(Mode->IsLobby()||Mode->IsSuspended()||R.result)
    {
        DrawRect(Ink,0,H*.36f,W,120*Scale);
        const TCHAR* Results[]={TEXT(""),TEXT("Переміг Migill"),TEXT("Переміг Sproot"),TEXT("Командна перемога"),TEXT("Нічия"),TEXT("Час вийшов")};
        TextAt(R.result?Results[R.result]:Mode->IsSuspended()?TEXT("Пауза"):TEXT("BASA   /   01 + 02"),H*.36f+12*Scale,Lime);
        TextAt(FString::Printf(TEXT("↔ %s     ↕ %s"),R.coop?TEXT("Кооперація"):TEXT("Дуель"),
            R.station?TEXT("Орбіта"):TEXT("Двір")),H*.36f+42*Scale,White);
        TextAt(Mode->IsLobby()?TEXT("A / Enter   Старт     F3   Ескіз"):TEXT("A / Enter   Далі     Y / Home   Меню"),H*.36f+76*Scale,Lime);
        return;
    }
    int Id;
    const TCHAR* Hints[]={TEXT(""),TEXT("X   Взяти модуль"),TEXT("X   Сховатися"),TEXT("X   Вийти зі схованки"),TEXT("X   Завершити"),TEXT("Зайнято")};
    const auto* Hint=Hints[R.action(I,Id)];
    if(P.stunned>0) Hint=TEXT("Оглушення");
    else if(P.done) Hint=TEXT("Чекаємо напарника");
    else if(!*Hint&&R.target(I)>=0) Hint=TEXT("Y   Оглушити");
    else if(!*Hint) Hint=R.remaining(I)<=0?TEXT("До зелених воріт"):TEXT("Збирай зелені модулі");
    DrawRect(Ink,0,H-42*Scale,W,42*Scale);TextAt(Hint,H-32*Scale,Lime);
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
            const FVector Q(-100*Pair[1]->AsNumber(),100*Pair[0]->AsNumber(),18);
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
