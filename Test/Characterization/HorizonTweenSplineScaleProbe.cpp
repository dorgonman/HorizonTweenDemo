// HT-TSK-0015. Opt-in reproduction for a disposable HorizonTween module checkout.
#include "Tests/HorizonTweenAutomationCommon.h"

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "Components/SplineComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Event/HorizonTweenActorEvent.h"
#include "Event/HorizonTweenSceneComponentEvent.h"
#include "Misc/ScopeExit.h"

namespace
{
constexpr auto ScaleFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

USceneComponent* AddScaleRoot(AActor* Actor)
{
    USceneComponent* Root = NewObject<USceneComponent>(Actor);
    Root->SetMobility(EComponentMobility::Movable);
    Actor->AddInstanceComponent(Root);
    Actor->SetRootComponent(Root);
    Root->RegisterComponent();
    return Root;
}

bool RunScaleProbe(FAutomationTestBase& Test, bool bActor)
{
    UWorld::InitializationValues Values;
    Values.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
        .CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false)
        .SetTransactional(false).CreateFXSystem(false);
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, false,
        ERHIFeatureLevel::Num, &Values);
    if (!Test.TestNotNull(TEXT("Private world"), World)) { return false; }
    World->SetShouldTick(false);
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT
    {
        World->DestroyWorld(false);
        GEngine->DestroyWorldContext(World);
    };

    AActor* Parent = World->SpawnActor<AActor>();
    AActor* Target = World->SpawnActor<AActor>();
    AHorizonTweenSystem* System = World->SpawnActor<AHorizonTweenSystem>();
    if (!Parent || !Target || !System)
    {
        Test.AddError(TEXT("Fixture actors unavailable"));
        return false;
    }

    USceneComponent* Anchor = AddScaleRoot(Parent);
    Anchor->SetWorldTransform(FTransform(FRotator(0, 30, 0), FVector(50, 60, 70), FVector(2, 3, 4)));
    USceneComponent* Root = AddScaleRoot(Target);
    if (!Root->AttachToComponent(Anchor, FAttachmentTransformRules::KeepRelativeTransform))
    {
        Test.AddError(TEXT("Transformed parent attachment failed"));
        return false;
    }

    USplineComponent* Path = NewObject<USplineComponent>(Parent);
    Parent->AddInstanceComponent(Path);
    Path->SetupAttachment(Anchor);
    Path->RegisterComponent();
    Path->ClearSplinePoints(false);
    Path->AddSplinePoint(FVector::ZeroVector, ESplineCoordinateSpace::Local, false);
    Path->AddSplinePoint(FVector(100, 0, 0), ESplineCoordinateSpace::Local, true);

    const FVector Location(1200, 500, 300);
    for (bool bLocal : {true, false})
    {
        for (bool bSigned : {false, true})
        {
            const FVector Initial = bSigned ? FVector(-1, 2, -3) : FVector(1, 2, 3);
            const FVector Goal = bSigned ? FVector(-2, 4, -5) : FVector(2, 4, 5);
            Path->SetScaleAtSplinePoint(0, Initial, false);
            Path->SetScaleAtSplinePoint(1, Goal, true);
            for (auto Mask : {EHorizonTweenVectorConstraints::None,
                EHorizonTweenVectorConstraints::XOnly, EHorizonTweenVectorConstraints::YZPlane})
            {
                const bool bLockX = Mask == EHorizonTweenVectorConstraints::XOnly;
                const bool bLockYZ = Mask == EHorizonTweenVectorConstraints::YZPlane;
                const FString Case = FString::Printf(TEXT("%s/%s/%s/%s"),
                    bActor ? TEXT("Actor") : TEXT("Component"), bLocal ? TEXT("Local") : TEXT("World"),
                    bSigned ? TEXT("Signed") : TEXT("Positive"),
                    bLockX ? TEXT("LockX") : bLockYZ ? TEXT("LockYZ") : TEXT("Control"));
                if (bLocal)
                {
                    Root->SetRelativeLocation(Location);
                    Root->SetRelativeScale3D(Initial);
                }
                else
                {
                    Root->SetWorldLocation(Location);
                    Root->SetWorldScale3D(Initial);
                }
                const auto Read = [&]() { return bLocal ? Root->GetRelativeScale3D() : Root->GetComponentScale(); };
                if (!Read().Equals(Initial, 1.e-4))
                {
                    Test.AddError(Case + TEXT(" invalid starting scale"));
                    continue;
                }

                FHorizonTweenEventParameters Params;
                Params.Duration = 1.f;
                Params.NumOfLoop = 1;
                auto Configure = [&](FHorizonTweenEventSplinePathParameters& Impl)
                {
                    Impl.SplineComponent = Path;
                    Impl.bTweenLocation = false;
                    Impl.bTweenRotation = false;
                    Impl.bTweenScale = true;
                    Impl.ScaleConstraintType = Mask;
                    Impl.TransformParam.CoordinateSpaceType =
                        bLocal ? EHorizonTweenCoordinateSpace::Local : EHorizonTweenCoordinateSpace::World;
                };
                UHorizonTweenEvent* Event = nullptr;
                if (bActor)
                {
                    FHorizonTweenEventActorMoveSplinePathParameters Impl;
                    Configure(Impl);
                    Event = System->CreateTweenActorMoveSplinePathEventWithParam(Target, Params, Impl);
                }
                else
                {
                    FHorizonTweenEventSceneComponentMoveSplinePathParameters Impl;
                    Configure(Impl);
                    Event = System->CreateTweenSceneComponentMoveSplinePathEventWithParam(Root, Params, Impl);
                }
                if (!Test.TestNotNull(*Case, Event)) { continue; }
                System->Tick(0.f); // Promote and start. Legacy updates publish before advancing alpha.
                bool bPass = true;
                for (int32 Index = 0; Index <= 5; ++Index)
                {
                    System->Tick(0.25f);
                    const float Time = FMath::Min(1.f, Index * 0.25f);
                    FVector Expected = Time == 1.f ? Goal : Path->GetScaleAtTime(Time, false);
                    if (bLockX) { Expected.X = Initial.X; }
                    if (bLockYZ) { Expected.Y = Initial.Y; Expected.Z = Initial.Z; }
                    const FVector Observed = Read();
                    const FVector Position = bLocal ? Root->GetRelativeLocation() : Root->GetComponentLocation();
                    const bool bMatch = Observed.Equals(Expected, 1.e-4) && Position.Equals(Location, 1.e-4)
                        && Event->IsFinished() == (Index == 5);
                    bPass &= bMatch;
                    Test.AddInfo(FString::Printf(TEXT("ScaleProbe %s sample=%d expected=%s observed=%s location=%s finished=%d ok=%d"),
                        *Case, Index, *Expected.ToString(), *Observed.ToString(), *Position.ToString(),
                        Event->IsFinished(), bMatch));
                }
                Test.TestTrue(Case + TEXT(" preserves constrained scale through completion"), bPass);
                System->Tick(0.f);
            }
        }
    }
    return true;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTweenActorSplineScaleProbe,
    "Project.HorizonTween.Characterization.SplineScale.Actor", ScaleFlags)
bool FTweenActorSplineScaleProbe::RunTest(const FString& Parameters) { return RunScaleProbe(*this, true); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTweenComponentSplineScaleProbe,
    "Project.HorizonTween.Characterization.SplineScale.SceneComponent", ScaleFlags)
bool FTweenComponentSplineScaleProbe::RunTest(const FString& Parameters) { return RunScaleProbe(*this, false); }

#endif
