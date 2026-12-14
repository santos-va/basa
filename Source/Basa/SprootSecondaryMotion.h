#pragma once

#include "CoreMinimal.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Materials/MaterialInterface.h"

// Local inputs are authored in helmet metres. World simulation is in centimetres.
class FSprootSecondaryMotion
{
#if WITH_DEV_AUTOMATION_TESTS
    friend class FSprootMotionTest;
#endif
    static constexpr int32 Strands = 24;
    static constexpr int32 Nodes = 7;
    static constexpr double Step = 1.0 / 120.0;

    struct FStrand
    {
        FVector Rest[Nodes]{};
        FVector Now[Nodes]{};
        FVector Previous[Nodes]{};
        double Length[Nodes]{};
    };
    FStrand Leads[Strands];
    TWeakObjectPtr<AStaticMeshActor> Owner;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Metal;
    TWeakObjectPtr<UInstancedStaticMeshComponent> Phosphor;
    TArray<FTransform> CableInstances;
    TArray<FTransform> FaceInstances;
    FVector Origin = FVector::ZeroVector;
    double Unit = 1., Sign = -1., Carry = 0., BlinkTime = 0., Expression = 0.;
    FTransform LastPose = FTransform::Identity;
    bool HasPose = false;

    FVector FromHelmet(FVector P) const
    {
        return Origin + Unit * FVector(-P.Y, Sign * P.X, P.Z);
    }

    static FTransform Link(FVector A, FVector B, double Radius)
    {
        const FVector Delta = B - A;
        // The engine BasicShapes cylinder has diameter and height of 100 cm.
        return FTransform(FRotationMatrix::MakeFromZ(Delta).ToQuat(), (A + B) * .5,
            FVector(2 * Radius, 2 * Radius, Delta.Size() + Radius * .5) / 100.);
    }

    void PopulateRest()
    {
        for (int32 I = 0; I < Strands; ++I)
        {
            FStrand& L = Leads[I];
            const double Angle = 2. * UE_PI * I / Strands;
            const double C = FMath::Cos(Angle), S = FMath::Sin(Angle);
            const double Fall = .29 + .34 * (S + 1.) * .5 + .13 * FMath::Abs(C) + .075 * (I % 3);
            FVector P[Nodes] = {
                {C*.34, S*.205+.035, 1.71}, {C*.405, S*.262+.045, 1.79+.02*(I%2)},
                {C*.507, S*.341+.049, 1.81+.025*(I%3)}, {C*.595, S*.394+.049, 1.74},
                {C*.64, S*.417+.057, 1.67-Fall*.24}, {C*.669, S*.438+.07, 1.67-Fall*.62},
                {C*(.684+.026*(I%3)), S*.45+.085, 1.67-Fall}
            };
            for (int32 J = 0; J < Nodes; ++J)
            {
                if (S < -.2 && J > 2)
                {
                    P[J].X += FMath::Sign(C) * .13 * (J-2)/4.;
                    P[J].Z += .08 * (J-2)/4.;
                }
                L.Rest[J] = FromHelmet(P[J]);
                if (J) L.Length[J] = FVector::Dist(L.Rest[J], L.Rest[J-1]);
            }
        }
    }

    // Exclude the display and enclosure with a rounded rectangular helmet proxy.
    void ExcludeHelmet(FVector& World, const FTransform& Pose) const
    {
        FVector P = (Pose.InverseTransformPosition(World) - Origin) / Unit;
        if (P.Z < .79 || P.Z > 1.72) return;
        const double X = .365 - FMath::Abs(P.X), Y = .524 - FMath::Abs(P.Y);
        if (X <= 0. || Y <= 0.) return;
        if (X < Y) P.X = P.X < 0. ? -.365 : .365;
        else P.Y = P.Y < 0. ? -.524 : .524;
        World = Pose.TransformPosition(Origin + P * Unit);
    }

    void Simulate(const FTransform& Pose)
    {
        for (FStrand& L : Leads)
        {
            for (int32 J = 0; J < Nodes; ++J)
            {
                const FVector Target = Pose.TransformPosition(L.Rest[J]);
                if (J < 3)
                {
                    L.Previous[J] = L.Now[J] = Target;
                    continue;
                }
                const FVector Velocity = (L.Now[J] - L.Previous[J]) * .955;
                L.Previous[J] = L.Now[J];
                // The spring preserves the set of the braided metal under its own weight.
                L.Now[J] += Velocity + (Target - L.Now[J]) * .043 + FVector(0.,0.,-430.*Step*Step);
            }
            for (int32 Pass = 0; Pass < 5; ++Pass)
            {
                for (int32 J = 3; J < Nodes; ++J)
                {
                    const FVector D = L.Now[J] - L.Now[J-1];
                    const FVector Correction = D.GetSafeNormal() * (D.Size()-L.Length[J]);
                    const double FreeShare = J == 3 ? 0. : .4;
                    L.Now[J-1] += Correction * FreeShare;
                    L.Now[J] -= Correction * (1.-FreeShare);
                    ExcludeHelmet(L.Now[J], Pose);
                }
            }
        }
    }

    UInstancedStaticMeshComponent* Batch(AStaticMeshActor& Actor, UStaticMesh* Mesh, UMaterialInterface* Material)
    {
        auto* Component = NewObject<UInstancedStaticMeshComponent>(&Actor);
        Actor.AddInstanceComponent(Component);
        Component->SetMobility(EComponentMobility::Movable);
        Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Component->SetCanEverAffectNavigation(false);
        Component->SetCastShadow(false);
        Component->SetStaticMesh(Mesh);
        Component->SetMaterial(0, Material);
        Component->RegisterComponent();
        return Component;
    }

    static void Upload(UInstancedStaticMeshComponent& Components, const TArray<FTransform>& Instances)
    {
        if (Components.GetInstanceCount() == 0) Components.AddInstances(Instances, false, true, false);
        else Components.BatchUpdateInstancesTransforms(0, Instances, true, true, true);
    }

    void Draw(const FTransform& Pose)
    {
        CableInstances.Reset(Strands * Nodes);
        for (int32 I = 0; I < Strands; ++I)
        {
            const FStrand& L = Leads[I];
            for (int32 J = 1; J < Nodes; ++J)
                CableInstances.Add(Link(J <= 3 ? Pose.TransformPosition(L.Rest[J-1]) : L.Now[J-1],
                    J <= 2 ? Pose.TransformPosition(L.Rest[J]) : L.Now[J], Unit * (I % 3 ? .033 : .039)));
            const FVector Tip = L.Now[Nodes-1];
            CableInstances.Add(Link(Tip, Tip+(L.Now[Nodes-2]-Tip).GetSafeNormal()*.074*Unit, Unit*.043));
        }
        Upload(*Metal.Get(), CableInstances);
        FaceInstances.Reset(12);
        auto Stroke = [&](const FVector& A, const FVector& B, double R)
        {
            FaceInstances.Add(Link(Pose.TransformPosition(FromHelmet(A)), Pose.TransformPosition(FromHelmet(B)), R*Unit));
        };
        // Negative expression indicates vigilance; positive indicates a successful interaction.
        const double Alarm = FMath::Max(0.,-Expression), Smile = FMath::Max(0.,Expression);
        const double Blink = FMath::Clamp(FMath::Abs(FMath::Fmod(BlinkTime,3.8)-3.60)/.105, .055, 1.);
        for (double Side : {-1.,1.})
        {
            const double Half = (.05+.014*Alarm-.018*Smile)*Blink;
            Stroke({Side*.15,-.422,1.273-Half}, {Side*.15,-.422,1.273+Half}, .035);
            Stroke({Side*.076,-.426,1.36-.04*Alarm+.037*Smile},
                   {Side*.155,-.426,1.395+.012*Smile}, .013);
            Stroke({Side*.155,-.426,1.395+.012*Smile}, {Side*.237,-.426,1.38+.045*Alarm}, .013);
            Stroke({Side*.218,-.42,1.175},{Side*.269,-.42,1.186},.009);
        }
        const double Mid = 1.083 + .043*Alarm-.018*Smile;
        const double Edge = 1.12-.048*Alarm+.033*Smile;
        Stroke({-.15,-.425,Edge},{-.072,-.425,Mid+.008},.014);
        Stroke({-.072,-.425,Mid+.008},{.072,-.425,Mid+.008},.014);
        Stroke({.072,-.425,Mid+.008},{.15,-.425,Edge},.014);
        Upload(*Phosphor.Get(),FaceInstances);
    }

public:
    void Initialize(AStaticMeshActor& Actor, UStaticMesh* Cylinder, UMaterialInterface* Cable,
                    UMaterialInterface* Glow, FVector HeadOriginCm, double HeadUnitCm, double RightSign = -1.)
    {
        if (Metal.IsValid()) Metal->DestroyComponent();
        if (Phosphor.IsValid()) Phosphor->DestroyComponent();
        Metal.Reset();
        Phosphor.Reset();
        Owner = &Actor;
        Origin = HeadOriginCm; Unit = HeadUnitCm; Sign = RightSign;
        HasPose = false; Carry = BlinkTime = Expression = 0.;
        if (!Cylinder || !Cable || !Glow || Unit <= 0.) return;
        Metal = Batch(Actor, Cylinder, Cable);
        Phosphor = Batch(Actor, Cylinder, Glow);
        PopulateRest();
    }

    void Update(float DeltaSeconds, int32 Mood)
    {
        if (!Owner.IsValid() || !Metal.IsValid() || !Phosphor.IsValid()) return;
        const FTransform Pose(Owner->GetActorQuat(),Owner->GetActorLocation());
        const double Dt = FMath::Clamp(static_cast<double>(DeltaSeconds),0.,.1);
        // Discontinuous moves (spawn, respawn or returning from a locker) reset velocity.
        if (!HasPose || DeltaSeconds > .2f || FVector::DistSquared(Pose.GetLocation(), LastPose.GetLocation()) > 120.*120.)
        {
            for (FStrand& L : Leads)
                for (int32 J=0; J<Nodes; ++J) L.Now[J] = L.Previous[J] = Pose.TransformPosition(L.Rest[J]);
            HasPose = true; Carry = 0.;
            LastPose = Pose;
        }
        if (Owner->IsHidden()) { HasPose = false; return; }
        Carry += Dt;
        const int32 Steps = FMath::FloorToInt(Carry / Step);
        for (int32 K=1; K<=Steps; ++K)
        {
            FTransform Sub;
            Sub.Blend(LastPose,Pose,static_cast<double>(K)/Steps);
            Simulate(Sub);
        }
        Carry -= Steps*Step;
        if (Steps) LastPose=Pose;
        BlinkTime+=Dt;
        const double Goal = Mood==1 ? -1. : Mood==2 ? 1. : 0.;
        Expression = FMath::Lerp(Expression,Goal,1.-FMath::Exp(-11.*Dt));
        Draw(Pose);
    }
};
