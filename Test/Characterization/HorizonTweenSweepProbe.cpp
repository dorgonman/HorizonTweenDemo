// HT-TSK-0026. Opt-in collision probes for a disposable development module.
#include "Tests/HorizonTweenAutomationCommon.h"

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "Components/BoxComponent.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Event/HorizonTweenActorEvent.h"
#include "Event/HorizonTweenSceneComponentEvent.h"
#include "Misc/ScopeExit.h"

namespace
{
constexpr auto SweepFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

UBoxComponent* AddBox(UWorld* World, bool bWall)
{
    AActor* Owner = World->SpawnActor<AActor>();
    if (!Owner) { return nullptr; }
    UBoxComponent* Box = NewObject<UBoxComponent>(Owner);
    Owner->AddInstanceComponent(Box);
    Owner->SetRootComponent(Box);
    Box->SetMobility(bWall ? EComponentMobility::Static : EComponentMobility::Movable);
    Box->InitBoxExtent(bWall ? FVector(5, 100, 100) : FVector(5));
    Box->SetWorldLocation(FVector(bWall ? 50 : 0, 0, 0));
    Box->SetCollisionObjectType(bWall ? ECC_WorldStatic : ECC_WorldDynamic);
    Box->SetCollisionResponseToAllChannels(ECR_Block);
    Box->SetGenerateOverlapEvents(false);
    Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    Box->RegisterComponent();
    return Box;
}

struct FSweepScenario
{
    const TCHAR* Name;
    bool bSweep = true;
    bool bStop = true;
    bool bTeleport = false;
    bool bWall = true;
    bool bLong = false;
    bool bReplay = false;
    bool bReplace = false;
    bool bTweenToEnd = false;
};

bool RunSweepProbe(FAutomationTestBase& Test, bool bActor)
{
    UWorld::InitializationValues Values;
    Values.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(true)
        .CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false)
        .SetTransactional(false).CreateFXSystem(false);
    UWorld* World = UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, false,
        ERHIFeatureLevel::Num, &Values);
    if (!Test.TestNotNull(TEXT("Private world"), World)) { return false; }
    GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World);
    ON_SCOPE_EXIT
    {
        World->DestroyWorld(false);
        GEngine->DestroyWorldContext(World);
    };
    // This fixture ticks only the tween manager, so no world frame can flush deferred bodies.
    World->SetAllowDeferredPhysicsStateCreation(false);
    UBoxComponent* Wall = AddBox(World, true);
    UBoxComponent* Moving = AddBox(World, false);
    if (!Wall || !Moving) { Test.AddError(TEXT("Missing box")); return false; }
    FHitResult Control;
    Moving->SetWorldLocation(FVector(100, 0, 0), true, &Control);
    const double Limit = Moving->GetComponentLocation().X;
    Test.AddInfo(FString::Printf(TEXT("ControlProbe wall=%.3f limit=%.3f hit=%d registered=%d/%d"),
        Wall->GetComponentLocation().X, Limit, Control.bBlockingHit, Wall->IsPhysicsStateCreated(), Moving->IsPhysicsStateCreated()));
    // PrimitiveComponent::PullBackHit retreats 1 + 0.001 * distance for a 100-unit sweep.
    // The hit records geometric contact. The component stops slightly before it.
    Test.AddInfo(FString::Printf(TEXT("ControlContact center=%.3f point=%.3f"),
        Control.Location.X, Control.ImpactPoint.X));
    if (!Test.TestTrue(TEXT("Wall contact and 100-unit pullback"), Control.bBlockingHit &&
        Control.GetComponent() == Wall && FMath::IsNearlyEqual(Control.Location.X, 40., 0.01) &&
        FMath::IsNearlyEqual(Control.ImpactPoint.X, 45., 0.01) && FMath::IsNearlyEqual(Limit, 38.9, 0.01))) { return false; }
    Test.AddInfo(FString::Printf(TEXT("WallProbe limit=%.4f"), Limit));

    const FSweepScenario Cases[] = {
        { TEXT("Free"), true, true, false, false },
        { TEXT("Unswept"), false },
        { TEXT("Stop") },
        { TEXT("Teleport"), true, true, true },
        { TEXT("Freeze"), true, false },
        { TEXT("Long"), true, true, false, true, true },
        { TEXT("Replay"), true, true, false, true, false, true },
        { TEXT("Replace"), true, true, false, true, false, false, true },
        { TEXT("TweenToEnd"), true, true, false, true, false, false, false, true }
    };
    for (const FSweepScenario& C : Cases)
    {
        Wall->SetCollisionEnabled(C.bWall ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
        Moving->SetWorldLocation(FVector::ZeroVector, false);
        AHorizonTweenSystem* System = World->SpawnActor<AHorizonTweenSystem>();
        if (!System) { Test.AddError(TEXT("Missing manager")); return false; }
        const FString Label = FString::Printf(TEXT("%s/%s"), bActor ? TEXT("Actor") : TEXT("Component"), C.Name);
        auto Position = [&]() { return Moving->GetComponentLocation().X; };
        auto Create = [&](double From, double To) -> UHorizonTweenEvent*
        {
            FHorizonTweenEventParameters P;
            P.Duration = 1.f;
            P.NumOfLoop = 1;
            auto Configure = [&](FHorizonTweenEventVectorParameters& Impl)
            {
                Impl.TweenStartList.Add(FVector(From, 0, 0));
                Impl.TweenEndList.Add(FVector(To, 0, 0));
                Impl.TransformParam.CoordinateSpaceType = EHorizonTweenCoordinateSpace::World;
                Impl.TransformParam.bSweep = C.bSweep;
                Impl.TransformParam.bTeleport = C.bTeleport;
                Impl.TransformParam.bCollideAndFinishEvent = C.bStop;
                Impl.TransformParam.bCollideAndFinishEventTweenToEnd = C.bTweenToEnd;
            };
            if (bActor)
            {
                FHorizonTweenEventActorMoveFromToParameters Impl;
                Configure(Impl);
                return System->CreateTweenActorMoveFromToEventWithParam(Moving->GetOwner(), P, Impl);
            }
            FHorizonTweenEventSceneComponentMoveFromToParameters Impl;
            Configure(Impl);
            return System->CreateTweenSceneComponentMoveFromToEventWithParam(Moving, P, Impl);
        };

        UHorizonTweenEvent* Event = Create(0, 100);
        if (!Test.TestNotNull(*Label, Event)) { return false; }
        auto Hit = [&]() -> const FHitResult&
        {
            if (bActor)
            {
                return CastChecked<UHorizonTweenActorMoveFromToEvent>(Event)->GetEventParam_Implementation().TransformParam.SweepHitResult;
            }
            return CastChecked<UHorizonTweenSceneComponentMoveFromToEvent>(Event)->GetEventParam_Implementation().TransformParam.SweepHitResult;
        };
        int32 Starts = 0, Finishes = 0, Updates = 0, ReplacementFinishes = 0;
        bool bReplayStartHit = false, bReplayWriteHit = false, bOldWrite = false;
        bool bBlocked = false, bFreeze = false;
        double FirstFinish = -1, Request = 0;
        FString Order;
        UHorizonTweenEvent* Replacement = nullptr;
        Event->OnTweenStartNative.AddLambda([&](UHorizonTweenEvent*)
        {
            Order += TEXT("S");
            if (++Starts == 2) { bReplayStartHit = Hit().bBlockingHit; }
        });
        Event->OnTweenUpdateNative.AddLambda([&](UHorizonTweenEvent*)
        {
            ++Updates;
            Order += TEXT("U");
            Request = Event->GetCurrentAlpha() * 100;
            bOldWrite |= Replacement != nullptr;
        });
        Event->OnTweenFinishedNative.AddLambda([&](UHorizonTweenEvent*)
        {
            Order += TEXT("F");
            if (++Finishes != 1) { return; }
            FirstFinish = Position();
            if (C.bReplay)
            {
                Wall->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Moving->SetWorldLocation(FVector::ZeroVector, false);
                Event->Play();
            }
            if (C.bReplace)
            {
                Replacement = Create(Position(), -100);
                if (Replacement)
                {
                    Replacement->OnTweenFinishedNative.AddLambda([&](UHorizonTweenEvent*)
                    {
                        ++ReplacementFinishes;
                        Order += TEXT("R");
                    });
                }
            }
        });

        const bool bExpectBlock = C.bSweep && C.bWall;
        bool bPass = true;
        for (int32 Frame = 0; Frame < 20; ++Frame)
        {
            System->Tick(C.bLong ? 2.f : 0.25f);
            const bool bHit = Hit().bBlockingHit && Hit().GetComponent() == Wall;
            bBlocked |= bHit;
            if (Starts == 2 && Order.EndsWith(TEXT("U"))) { bReplayWriteHit |= Hit().bBlockingHit; }
            bFreeze |= Event->IsFreeze();
            Test.AddInfo(FString::Printf(TEXT("SweepFrame %s frame=%d oldRequest=%.2f x=%.3f hit=%d updates=%d finishes=%d order=%s"),
                *Label, Frame, Request, Position(), bHit, Updates, Finishes, *Order));
            if (bExpectBlock && Wall->GetCollisionEnabled() != ECollisionEnabled::NoCollision)
            {
                bPass &= Position() <= 40.01;
                if (bHit && !C.bStop) { bPass &= Event->IsFreeze() && Finishes == 0; }
            }
            if (!C.bStop && bHit) { Wall->SetCollisionEnabled(ECollisionEnabled::NoCollision); }
            if (Finishes == (C.bReplay ? 2 : 1) && (!C.bReplace || ReplacementFinishes == 1)) { break; }
        }

        const double Before = Position();
        const FString BeforeOrder = Order;
        System->Tick(0.25f);
        const bool bStopAtWall = bExpectBlock && C.bStop;
        const double ExpectedFinal = C.bReplace ? -100 : bStopAtWall && !C.bReplay ? Limit : 100;
        bPass &= bBlocked == bExpectBlock && bFreeze == !C.bStop && !bOldWrite && !bReplayWriteHit;
        bPass &= Starts == (C.bReplay ? 2 : 1) && Finishes == Starts && ReplacementFinishes == int32(C.bReplace);
        bPass &= FMath::IsNearlyEqual(FirstFinish, bStopAtWall ? Limit : 100., 0.1);
        bPass &= FMath::IsNearlyEqual(Before, ExpectedFinal, 0.1) && Position() == Before && Order == BeforeOrder;
        Test.AddInfo(FString::Printf(TEXT("SweepProbe %s hit=%d first=%.3f final=%.3f next=%.3f replayStartHit=%d replayWriteHit=%d oldWrite=%d order=%s ok=%d"),
            *Label, bBlocked, FirstFinish, Before, Position(), bReplayStartHit, bReplayWriteHit, bOldWrite, *Order, bPass));
        Test.TestTrue(Label + TEXT(" blocking and lifecycle contract"), bPass);
        if (C.bReplay)
        {
            // A hit from the previous run is observable before the first new movement.
            Test.TestFalse(Label + TEXT(" replay start must not expose the previous blocking hit"), bReplayStartHit);
        }
        Event->OnTweenStartNative.Clear();
        Event->OnTweenUpdateNative.Clear();
        Event->OnTweenFinishedNative.Clear();
        if (Replacement) { Replacement->OnTweenFinishedNative.Clear(); }
        System->Destroy();
    }
    return true;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTweenActorSweepProbe,
    "Project.HorizonTween.Characterization.Sweep.Actor", SweepFlags)
bool FTweenActorSweepProbe::RunTest(const FString& Parameters) { return RunSweepProbe(*this, true); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTweenComponentSweepProbe,
    "Project.HorizonTween.Characterization.Sweep.SceneComponent", SweepFlags)
bool FTweenComponentSweepProbe::RunTest(const FString& Parameters) { return RunSweepProbe(*this, false); }

#endif
