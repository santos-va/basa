#include "BasaGameMode.h"
#include "CanvasItem.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/TextureRenderTarget2D.h"
#include "TextureResource.h"

namespace
{
// Crop the live 3:2 feed to a round lens. The black panel occludes the surrounding view.
void DrawDoorLens(UCanvas& Canvas, UTextureRenderTarget2D& Target, FVector2D Center, float Radius)
{
    const FTexture* Texture = Target.GetResource();
    if (!Texture || Target.SizeX <= 0 || Target.SizeY <= 0) return;
    const float Aspect = float(Target.SizeY) / Target.SizeX;
    TArray<FCanvasUVTri> Triangles;
    constexpr int Sides = 48;
    Triangles.Reserve(Sides);
    FVector2D Previous(1,0);
    for (int I = 1; I <= Sides; ++I)
    {
        const float Angle = 2.f * PI * I / Sides;
        const FVector2D Next(FMath::Cos(Angle), FMath::Sin(Angle));
        FCanvasUVTri& T = Triangles.AddDefaulted_GetRef();
        T.V0_Pos = Center;
        T.V1_Pos = Center + Previous * Radius;
        T.V2_Pos = Center + Next * Radius;
        T.V0_UV = FVector2D(.5,.5);
        T.V1_UV = T.V0_UV + Previous * FVector2D(.5*Aspect,.5);
        T.V2_UV = T.V0_UV + Next * FVector2D(.5*Aspect,.5);
        T.V0_Color = T.V1_Color = T.V2_Color = FLinearColor::White;
        Previous = Next;
    }
    FCanvasTriangleItem Lens(Triangles,Texture);
    Lens.BlendMode = SE_BLEND_Opaque;
    Canvas.DrawItem(Lens);
}
}

bool ABasaHUD::DrawDoorHUD(const ABasaGameMode& Mode, int32 Slot, float Scale)
{
    const auto& Door = Mode.DoorState();
    const auto& Round = Mode.State();
    if (!Door.canReach(Round.p[Slot]) ||
        Mode.StreetState().tasks[Slot].action != basa::StreetAction::None) return false;

    const bool Peeking = Door.peeker == Slot, Working = Door.owner == Slot;
    const FLinearColor Ink(.014f,.02f,.03f,.98f), Mint(.32f,1,.7f), White(1,1,1);
    const float X = Canvas->SizeX*.5f*Slot + 8*Scale;
    const float Width = FMath::Min(Canvas->SizeX*.5f-16*Scale,390.f*Scale);
    const float Height = Peeking ? 214 : Working ? 136 : 51;
    const float Y = Canvas->SizeY - (68+Height)*Scale;
    DrawRect(Ink,X,Y,Width,Height*Scale);
    auto Label = [&](const FString& S,float Left,float Top,float HeightPx,FLinearColor Color)
    {
        float TW=0,TH=0;
        UFont* Font=GEngine->GetMediumFont();
        GetTextSize(S,TW,TH,Font);
        if (TW>0 && TH>0) DrawText(S,Color,X+Left*Scale,Y+Top*Scale,Font,
            FMath::Min((Width-(Left+8)*Scale)/TW,HeightPx*Scale/TH));
    };
    const TCHAR* Engage = Slot ? TEXT("U") : TEXT("E");
    const TCHAR* Pressure = Slot ? TEXT("O") : TEXT("Q");
    const TCHAR* Action = Slot ? TEXT("J") : TEXT("F");
    if (Peeking)
    {
        Label(TEXT("Погляд крізь замок"),9,5,17,Mint);
        DrawRect(FLinearColor::Black,X+6*Scale,Y+26*Scale,Width-12*Scale,159*Scale);
        if (auto* Target=Mode.GetDoorPeekTexture(Slot))
            DrawDoorLens(*Canvas,*Target,FVector2D(X+Width*.5f,Y+105*Scale),76*Scale);
        Label(FString::Printf(TEXT("Огляд · RS / %s      Відпусти L2 / %s"),Slot?TEXT("стрілки"):TEXT("WASD"),Pressure),
            9,190,16,White);
        return true;
    }
    if (Working)
    {
        Label(FString::Printf(TEXT("Замок   ·   %d / 3      L3+R3 / %s   Скасувати"),Door.stage+1,Engage),9,5,16,Mint);
        const FVector2D Origin(X+34*Scale,Y+66*Scale);
        auto Needle = [&](float Angle,float Length,float Stroke,FLinearColor Color)
        {
            DrawLine(Origin.X,Origin.Y,Origin.X+FMath::Cos(Angle)*Length*Scale,
                Origin.Y-FMath::Sin(Angle)*Length*Scale,Color,Stroke*Scale);
        };
        Needle(Door.targetAngle,24,5,Mint);
        Needle(Door.angle,19,2,White);
        Label(FString::Printf(TEXT("Кут  RS / %s     Тиск  L2+R2 / %s"),Slot?TEXT("← →"):TEXT("A/D"),Pressure),73,31,16,White);
        const float BarX=X+99*Scale, Span=Width-113*Scale;
        const float Lo=FMath::Max(0.f,Door.targetPressure-Door.PressureTolerance);
        const float Hi=FMath::Min(1.f,Door.targetPressure+Door.PressureTolerance);
        auto Meter = [&](const TCHAR* Name, float Value, float Row)
        {
            Label(Name,73,Row-4,14,White);
            const float BarY=Y+Row*Scale;
            DrawRect(FLinearColor(.18f,.22f,.29f),BarX,BarY,Span,9*Scale);
            DrawRect(Mint,BarX+Span*Lo,BarY,Span*(Hi-Lo),9*Scale);
            DrawRect(White,BarX+Span*FMath::Clamp(Value,0.f,1.f)-Scale,BarY-3*Scale,2*Scale,15*Scale);
        };
        Meter(TEXT("L2"),Door.pressureLeft,59);
        Meter(TEXT("R2"),Door.pressureRight,85);
        Label(FString::Printf(TEXT("Утримуй у зоні   %d%%"),FMath::RoundToInt(Door.progress*100)),73,110,16,White);
        return true;
    }
    Label(Door.open?TEXT("Двері відчинені"):Door.locked?TEXT("Двері замкнені"):TEXT("Замок відімкнено"),9,4,16,Mint);
    FString Hint;
    if (Door.owner>=0 || Door.peeker>=0) Hint=TEXT("Замок зайнятий іншим гравцем");
    else if (Door.open && (Door.blocksClosing(Round.p[0]) || Door.blocksClosing(Round.p[1])))
        Hint=TEXT("Щоб зачинити, вийдіть і відступіть від порога");
    else if (Door.open) Hint=FString::Printf(TEXT("□ / %s   Зачинити"),Action);
    else if (Door.locked) Hint=FString::Printf(TEXT("L2 / %s   Підглянути      L3+R3 / %s   Відімкнути"),Pressure,Engage);
    else Hint=FString::Printf(TEXT("L2 / %s   Підглянути      □ / %s   Відчинити"),Pressure,Action);
    Label(Hint,9,28,16,White);
    return true;
}
