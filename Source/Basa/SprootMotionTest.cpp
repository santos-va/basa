#include "SprootSecondaryMotion.h"

#if WITH_DEV_AUTOMATION_TESTS
#include "Misc/AutomationTest.h"

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FSprootMotionTest, "Basa.Characters.CableInertia",
    EAutomationTestFlags::EditorContext | EAutomationTestFlags::EngineFilter)

bool FSprootMotionTest::RunTest(const FString& Parameters)
{
    FSprootSecondaryMotion Motion;
    Motion.Unit = 54.;
    Motion.PopulateRest();
    for (auto& Lead : Motion.Leads)
        for (int32 J=0; J<Motion.Nodes; ++J)
            Lead.Now[J] = Lead.Previous[J] = Lead.Rest[J];

    const FTransform Turn(FRotator(0.,35.,0.),FVector(3.,9.,0.));
    Motion.Simulate(Turn);
    double InitialLag=0., FinalLag=0., MaxStretch=0.;
    for (const auto& Lead : Motion.Leads)
    {
        InitialLag=FMath::Max(InitialLag,FVector::Dist(Lead.Now[6],Turn.TransformPosition(Lead.Rest[6])));
        TestTrue(TEXT("Root follows head turn"),Lead.Now[0].Equals(Turn.TransformPosition(Lead.Rest[0]),1e-4));
    }
    for (int Step=0; Step<240; ++Step) Motion.Simulate(Turn);
    for (const auto& Lead : Motion.Leads)
    {
        FinalLag=FMath::Max(FinalLag,FVector::Dist(Lead.Now[6],Turn.TransformPosition(Lead.Rest[6])));
        for (int32 J=1; J<Motion.Nodes; ++J)
        {
            TestFalse(TEXT("Finite cable position"),Lead.Now[J].ContainsNaN());
            MaxStretch=FMath::Max(MaxStretch,FMath::Abs(FVector::Dist(Lead.Now[J],Lead.Now[J-1])-Lead.Length[J]));
        }
    }
    AddInfo(FString::Printf(TEXT("Max initial tip lag %.3f cm; after 2 seconds %.3f cm; stretch %.3f cm."),
        InitialLag, FinalLag, MaxStretch));
    TestTrue(TEXT("Free ends lag on a sudden turn"),InitialLag > 1.);
    TestTrue(TEXT("Ends settle back toward the helmet"), FinalLag < InitialLag*.5);
    TestTrue(TEXT("Length constraints converge"), MaxStretch < 1.);
    return true;
}
#endif
