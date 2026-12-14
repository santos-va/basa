#include "BasaGameMode.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/StaticMeshActor.h"

namespace {
const TCHAR* ActivityName(basa::StreetAction Action)
{
    using A=basa::StreetAction;
    switch(Action) {
        case A::Floor:return TEXT("Підлога пливе");
        case A::Drawer:return TEXT("Шухляда");
        case A::SmokeBreak:return TEXT("Люлька");
        case A::Grinder:return TEXT("Гріндер");
        case A::Screen:return TEXT("Сіточка");
        default:return TEXT("");
    }
}
FString PipeChoice(basa::PipeMode Mode)
{
    using M=basa::PipeMode;
    switch(Mode) {
        case M::Herb: return FString::Printf(TEXT("Трава · 1 порція → +%d мг олії"),basa::PipeState::OilPerUse);
        case M::Raw: return FString::Printf(TEXT("Чиста олія · %d мг · потім головний біль"),basa::PipeState::CostOilMg);
        case M::Craft: return FString::Printf(TEXT("Зробити гаш · %d мг олії + 1 трава"),basa::PipeState::CostOilMg);
        case M::Hash: return TEXT("Гаш · 1 порція");
    }
    return {};
}

}

// The sliding pickup follows the mission clock and rests when the deck is idle.
void ABasaGameMode::UpdateStreetProp()
{
    if(Game.station) return;
    if(!SlipObject.IsValid())
        SlipObject=Object("Box","Amber",WorldPosition(-1.25f,10.12f,.76f),FVector(22,17,14));
    const basa::StreetTask* Active=nullptr;
    for(const auto& T:Street.tasks)
        if(T.action==basa::StreetAction::Floor) Active=&T;
    float Slide=Active?Active->slide:0.f;
    float Height=.76f;
    bool Held=false;
    if(Active && Active->bass>.42f) Height+=FMath::Sin(Active->ticks*1.1f)*.018f*Active->bass;
    if(!Active)
        for(const auto& T:Street.tasks)
            if(T.messageTime>0 && T.lastAction==basa::StreetAction::Floor)
            {
                if(T.outcome==basa::Outcome::Dropped){ Slide=1.15f;Height=.12f; }
                Held|=T.outcome==basa::Outcome::Success;
            }
    SlipObject->SetActorHiddenInGame(Held);
    SlipObject->SetActorLocation(WorldPosition(-1.25f+.78f*Slide,10.12f,Height));
    const FName Finishes[]={"Sand","Sand","Steel","Ice"};
    const FVector Sizes[]={{38,62,18},{21,21,21},{28,28,12},{12,32,8}};
    for(int K=0;K<4;++K)
    {
        const auto& Spot=basa::StreetSpots[K+1];
        const basa::StreetTask* T=nullptr;
        for(const auto& PlayerTask:Street.tasks)
        {
            if(PlayerTask.action==Spot.action) { T=&PlayerTask;break; }
            if(PlayerTask.lastAction==Spot.action && PlayerTask.messageTime>0) T=&PlayerTask;
        }
        float Amount=T?T->progress:0.f;
        if(T && T->action==basa::StreetAction::None)
            Amount=T->outcome==basa::Outcome::Success?1.f:0.f;
        if(!StationPieces[K].IsValid())
        {
            StationPieces[K]=Object(K==1?"Ball":"Box",Finishes[K],WorldPosition(Spot.position.x,Spot.position.z,1.f),Sizes[K]);
            DressStreetPiece(StationPieces[K].Get(),Spot.action);
        }
        auto* Piece=StationPieces[K].Get();
        float X=Spot.position.x, Z=Spot.position.z, Y=1.08f, Yaw=0.f;
        switch(Spot.action)
        {
            case basa::StreetAction::Drawer: Z+=.55f*Amount;break;
            case basa::StreetAction::SmokeBreak: Yaw=Amount*300.f;break;
            case basa::StreetAction::Grinder:
                if(T && T->action==Spot.action) Yaw=FMath::RadiansToDegrees(T->rightAngle);
                break;
            case basa::StreetAction::Screen: X+=FMath::Sin(Amount*9.f)*.21f;break;
            default:break;
        }
        Piece->SetActorLocationAndRotation(WorldPosition(X,Z,Y),FRotator(0,Yaw,0));
    }
}

void ABasaHUD::DrawStreetHUD(const ABasaGameMode& Mode,float Scale)
{
    const auto& Street=Mode.StreetState();
    const float W=Canvas->SizeX,H=Canvas->SizeY;
    const FLinearColor Ink(.018f,.028f,.047f,.95f),White(1,1,1),Mint(.3f,1,.69f),Orange(1,.52f,.18f);
    auto Text=[&](const FString& S,float X,float Y,float Width,float Height,FLinearColor Color) {
        float TW=0,TH=0;
        GetTextSize(S,TW,TH,GEngine->GetMediumFont());
        if(TW>0 && TH>0) DrawText(S,Color,X,Y,GEngine->GetMediumFont(),FMath::Min(Width/TW,Height/TH));
    };
    if(Mode.IsMapOpen()) {
        for(const auto& Spot:basa::StreetSpots)
        {
            const FVector At=Project(Mode.WorldPosition(Spot.position.x,Spot.position.z,1.3f));
            const FString Title=ActivityName(Spot.action);
            const float Span=(18+Title.Len()*7.f)*Scale;
            DrawRect(Ink,At.X-Span/2,At.Y,Span,18*Scale);
            Text(Title,At.X-Span/2+3*Scale,At.Y+Scale,Span-6*Scale,15*Scale,Mint);
        }
        const FVector DoorAt=Project(Mode.WorldPosition(basa::DoorInteraction::CenterX,basa::DoorInteraction::FrontZ,1.3f));
        DrawRect(Ink,DoorAt.X-27*Scale,DoorAt.Y,54*Scale,18*Scale);
        Text(TEXT("Двері"),DoorAt.X-22*Scale,DoorAt.Y+Scale,44*Scale,15*Scale,Mint);
        return;
    }
    for(int I=0;I<2;++I) {
        const auto& Task=Street.tasks[I];
        const auto Near=Street.nearby(Mode.State().p[I]);
        const float Left=W*.5f*I+8*Scale, Width=FMath::Min(W*.5f-16*Scale,430.f*Scale);
        const float Bottom=H-66.f*Scale;
        const auto& Pipe=Street.pipe;
        const auto& P=Pipe.players[I];
        float BannerY=42.f*Scale;
        auto Banner=[&](const FString& Message,FLinearColor Color) {
            DrawRect(Ink,Left,BannerY,Width,21*Scale);
            Text(Message,Left+7*Scale,BannerY+2*Scale,Width-14*Scale,16*Scale,Color);
            BannerY+=22*Scale;
        };
        auto Seconds=[](int Ticks){ return (Ticks+basa::Rate-1)/basa::Rate; };
        if(P.highTicks>0)
            Banner(FString::Printf(TEXT("Накур · %d с%s"),Seconds(P.highTicks),
                P.rawPending?TEXT(" до головного болю"):TEXT("")),P.rawPending?Orange:Mint);
        if(P.headacheTicks>0)
            Banner(FString::Printf(TEXT("Головний біль · %d с · дії повільніші"),Seconds(P.headacheTicks)),Orange);
        const TCHAR* SignalKey=I?TEXT("N"):TEXT("V");
        if(Pipe.players[1-I].signalTicks>0)
            Banner(FString::Printf(TEXT("%s кличе тебе"),I?TEXT("Migill"):TEXT("Sproot")),Mint);
        if(P.signalHoldTicks>0 && !P.signalSent)
            Banner(FString::Printf(TEXT("Кличеш напарника · %d%%"),FMath::Min(100,100*P.signalHoldTicks/Pipe.signalThreshold(I))),White);
        else if(P.signalTicks>0) Banner(TEXT("Сигнал передано напарнику"),Mint);
        else if(P.headacheTicks>0 || Near==basa::StreetAction::SmokeBreak)
            Banner(FString::Printf(TEXT("Утримуй ↑ на D-pad / %s · покликати напарника"),SignalKey),White);

        if(Mode.State().socialYard) {
            const auto& Yard=Street.social;
            const auto& Guest=Yard.players[I];
            Banner(FString::Printf(TEXT("Запас · сировина %d · помел %d     Толер %d/3%s"),
                P.buds,P.herb,Guest.tolerance, Guest.craving()?TEXT(" · знову тягне"):TEXT("")),Guest.craving()?Orange:White);
            if(Guest.messageTicks) {
                const TCHAR* Message=TEXT("");
                switch(Guest.event) {
                    case basa::YardEvent::Found: Message=TEXT("У схованці є сировина · +1");break;
                    case basa::YardEvent::Empty: Message=TEXT("Порожньо · простеж за гостем із сумкою");break;
                    case basa::YardEvent::NoGuest: Message=TEXT("Підійди ближче до гостя");break;
                    case basa::YardEvent::Accepted: Message=TEXT("Гість погодився · скористайся люлькою поруч");break;
                    case basa::YardEvent::Refused: Message=TEXT("Гість відмовився");break;
                    case basa::YardEvent::Shared: Message=TEXT("Ви поділилися");break;
                    case basa::YardEvent::Offended: Message=TEXT("Гість бачив, що ти не поділився");break;
                    case basa::YardEvent::NoStock: Message=TEXT("Потрібна сировина · шукай у дворі");break;
                    default: break;
                }
                Banner(Message,White);
            }
            if(Guest.angryTicks>0) Banner(FString::Printf(TEXT("Гість ображений · %d с"),Seconds(Guest.angryTicks)),Orange);
            else if(Guest.inviteTicks>0) Banner(FString::Printf(TEXT("Запрошення діє · %d с"),Seconds(Guest.inviteTicks)),Mint);
            if(Task.action==basa::StreetAction::None) {
                if(Yard.nearbySpot(Mode.State(),I)>=0) Banner(I?TEXT("↓ / H · обшукати схованку"):TEXT("↓ / B · обшукати схованку"),Mint);
                if(Yard.nearbyGuest(Mode.State(),I)>=0) Banner(I?TEXT("← / Y · запропонувати поділитися"):TEXT("← / C · запропонувати поділитися"),Mint);
            }
        }
        if(DrawDoorHUD(Mode,I,Scale)) continue;
        if(Near==basa::StreetAction::SmokeBreak && Task.action==basa::StreetAction::None) {
            const bool Busy=Street.tasks[1-I].action==basa::StreetAction::SmokeBreak;
            const bool Boycott=Mode.State().socialYard && P.mode!=basa::PipeMode::Craft && !Street.social.canSmoke(Mode.State(),I);
            const bool Ready=Pipe.canUse(I) && !Busy && !Boycott;
            const float Top=Bottom-84*Scale;
            DrawRect(Ink,Left,Top,Width,82*Scale);
            Text(FString::Printf(TEXT("Люлька: %d мг олії    У тебе: трава ×%d · гаш ×%d"),Pipe.oilMg,P.herb,P.hash),
                Left+7*Scale,Top+3*Scale,Width-14*Scale,16*Scale,White);
            Text(PipeChoice(P.mode),Left+7*Scale,Top+22*Scale,Width-14*Scale,16*Scale,Ready?Mint:Orange);
            Text(FString::Printf(TEXT("D-pad → / %s   Змінити дію"),I?TEXT("I"):TEXT("T")),Left+7*Scale,
                Top+43*Scale,Width-14*Scale,15*Scale,White);
            FString Hint;
            if(Busy) Hint=TEXT("Люлька в напарника");
            else if(Boycott) Hint=TEXT("Ображений гість поруч · зачекай");
            else if(Ready) Hint=FString::Printf(TEXT("L3+R3 / %s   Почати"),I?TEXT("U"):TEXT("E"));
            else if((P.rawPending || P.headacheTicks>0) && P.mode!=basa::PipeMode::Craft)
                Hint=TEXT("Дочекайся завершення післядії");
            else Hint=TEXT("Бракує запасів для цієї дії");
            Text(Hint,Left+7*Scale,Top+62*Scale,Width-14*Scale,15*Scale,Ready?Mint:Orange);
            continue;
        }
        if(Task.action==basa::StreetAction::None) {
            if(Task.messageTime<=0 && Near==basa::StreetAction::None) continue;
            DrawRect(Ink,Left,Bottom-27*Scale,Width,25*Scale);
            FString Hint;
            if(Task.messageTime>0) {
                Hint=Task.outcome==basa::Outcome::Success?TEXT("Виконано"):
                    Task.outcome==basa::Outcome::Dropped?TEXT("Предмет впав · спробуй ще"):TEXT("Дію скасовано");
            } else if(Mode.State().socialYard && Near==basa::StreetAction::Grinder && P.buds==0) {
                Hint=TEXT("Гріндер порожній · простеж за гостем із сумкою");
            } else {
                const bool Completed=(Street.finished[I] & (1u<<static_cast<unsigned>(Near)))!=0;
                Hint=FString::Printf(TEXT("L3+R3 / %s   %s%s"),I?TEXT("U"):TEXT("E"),ActivityName(Near),
                    Completed?TEXT(" · повторити"):TEXT(""));
            }
            Text(Hint,Left+7*Scale,Bottom-23*Scale,Width-14*Scale,16*Scale,Mint);
            continue;
        }
        const float Top=Bottom-102*Scale;
        DrawRect(Ink,Left,Top,Width,100*Scale);
        const FString Title=Task.action==basa::StreetAction::SmokeBreak?PipeChoice(P.mode):FString(ActivityName(Task.action));
        Text(FString::Printf(TEXT("%s    ·    L3+R3 / %s   Відпустити"),*Title,I?TEXT("U"):TEXT("E")),
            Left+8*Scale,Top+5*Scale,Width-16*Scale,16*Scale,White);
        auto Meter=[&](float x,float y,float width,float value,float goal,float tolerance) {
            DrawRect(FLinearColor(.18f,.21f,.27f),x,y,width,8*Scale);
            const float Lo=FMath::Clamp(goal-tolerance,0.f,1.f),Hi=FMath::Clamp(goal+tolerance,0.f,1.f);
            DrawRect(Mint,x+width*Lo,y,width*(Hi-Lo),8*Scale);
            DrawRect(White,x+width*FMath::Clamp(value,0.f,1.f)-Scale,y-2*Scale,2*Scale,12*Scale);
        };
        if(Task.action==basa::StreetAction::Floor) {
            Text(TEXT("Лівий стік: уперед до столу, вбік проти крену"),Left+8*Scale,Top+25*Scale,Width-16*Scale,15*Scale,White);
            Meter(Left+10*Scale,Top+49*Scale,Width-20*Scale,(Task.tilt+1)*.5f,.5f,.23f);
            const FString Hint=Mode.State().p[I].z<11.36f?(Task.ticks<195?TEXT("Увага · скоро увімкнеться саб"):TEXT("L2 + R2   Перехопити предмет")):
                FString::Printf(TEXT("Наступний поштовх  %s      Предмет  %d%%"),Task.warning>.2f?TEXT("→"):Task.warning<-.2f?TEXT("←"):TEXT("·"),FMath::RoundToInt(Task.slide*100));
            Text(Hint,Left+8*Scale,Top+69*Scale,Width-16*Scale,16*Scale,Orange);
        } else if(Task.action==basa::StreetAction::Grinder) {
            Text(TEXT("Веди обидва стіки по колу в протилежні боки"),Left+8*Scale,Top+26*Scale,Width-16*Scale,15*Scale,White);
            const bool Jam=Task.grindKind==basa::GrindKind::Jammed;
            const TCHAR* Status=Jam ? TEXT("Заклинило · зміни напрямок одного стіка") :
                Task.grindKind==basa::GrindKind::Cutting ? TEXT("Іде помел") : TEXT("Поверни обидва стіки");
            Text(Status,Left+8*Scale,Top+48*Scale,Width-16*Scale,17*Scale,Jam?Orange:Mint);
            Text(FString::Printf(TEXT("%s    ·    Помел %d%%"),I?TEXT("←/→ та ↑/↓"):TEXT("A/D та W/S"),
                FMath::RoundToInt(Task.progress*100)),Left+8*Scale,Top+73*Scale,Width-16*Scale,15*Scale,White);
        } else {
            const FVector2D Center(Left+36*Scale,Top+60*Scale);
            auto Pointer=[&](float Angle,FLinearColor C,float Length,float Stroke) {
                DrawLine(Center.X,Center.Y,Center.X+FMath::Cos(Angle)*Length*Scale,Center.Y-FMath::Sin(Angle)*Length*Scale,C,Stroke*Scale);
            };
            Pointer(Task.targetAngle,Mint,25,5); Pointer(Task.requestedAngle,White,21,2);
            const float X=Left+73*Scale, Room=Width-83*Scale;
            const TCHAR* Gesture=Task.action==basa::StreetAction::SmokeBreak?TEXT("Веди стік за міткою · тримай L2 + R2"):
                TEXT("Правий стік · кут     L2 + R2 · тиск");
            Text(Gesture,X,Top+26*Scale,Room,16*Scale,White);
            Meter(X,Top+52*Scale,Room,Task.pressure,Task.targetPressure,.13f);
            Text(FString::Printf(TEXT("Готовність %d%%"),FMath::RoundToInt(Task.progress*100)),X,Top+72*Scale,Room,15*Scale,Mint);
        }
    }
}
