// HT-TSK-0016. Opt-in Win64 Editor characterization for a disposable runtime checkout.
#include "Tests/HorizonTweenAutomationCommon.h"

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "Components/Image.h"
#include "Engine/Engine.h"
#include "Engine/World.h"
#include "Event/HorizonTweenActorEvent.h"
#include "Event/HorizonTweenSceneComponentEvent.h"
#include "Event/HorizonTweenWidgetEvent.h"
#include "Misc/ScopeExit.h"
#include "PaperSpriteComponent.h"
#include "UObject/StrongObjectPtr.h"

namespace
{
enum class EProbeTarget { Actor, Component, Widget };
enum class EProbeRun { Default, ExplicitOne, Forced, Forward, PingPong };
constexpr auto FadeFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;

bool RunFadeProbe(FAutomationTestBase& Test, EProbeTarget Kind)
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

    AActor* Actor = World->SpawnActor<AActor>();
    AHorizonTweenSystem* System = World->SpawnActor<AHorizonTweenSystem>();
    if (!Actor || !System)
    {
        Test.AddError(TEXT("Fixture spawn failed"));
        return false;
    }
    // Use a supported color target, with no unrelated actor components.
    UPaperSpriteComponent* Sprite = NewObject<UPaperSpriteComponent>(Actor);
    Sprite->SetMobility(EComponentMobility::Movable);
    Actor->AddInstanceComponent(Sprite);
    Actor->SetRootComponent(Sprite);
    Sprite->RegisterComponent();
    TStrongObjectPtr<UImage> Image(NewObject<UImage>(World));
    const bool bWidget = Kind == EProbeTarget::Widget;
    const TCHAR* Label = bWidget ? TEXT("Widget") : Kind == EProbeTarget::Actor ? TEXT("Actor") : TEXT("Component");
    const auto ReadAlpha = [&]() { return bWidget ? Image->GetColorAndOpacity().A : Sprite->GetSpriteColor().A; };

    for (EProbeRun Run : {EProbeRun::Default, EProbeRun::ExplicitOne, EProbeRun::Forced,
                          EProbeRun::Forward, EProbeRun::PingPong})
    {
        const bool bOverride = Run == EProbeRun::Forward || Run == EProbeRun::PingPong;
        const bool bOne = Run == EProbeRun::ExplicitOne;
        const bool bForce = Run == EProbeRun::Forced;
        const bool bPing = bOverride ? Run == EProbeRun::PingPong : !bWidget;
        const FString Case = FString::Printf(TEXT("%s/%s"), Label,
            bOverride ? (bPing ? TEXT("PingPong") : TEXT("Forward")) :
            bOne ? TEXT("ExplicitOne") : bForce ? TEXT("Forced") : TEXT("Default"));
        FHorizonTweenEventParameters Params;
        Params.Duration = 1.f;
        Params.NumOfLoop = 1;
        Params.PlayMode = bPing ? EHorizonTweenPlayMode::PingPong : EHorizonTweenPlayMode::Forward;
        Sprite->SetSpriteColor(FLinearColor::White);
        Image->SetColorAndOpacity(FLinearColor::White);
        UHorizonTweenEvent* Event = nullptr;
        if (Kind == EProbeTarget::Actor)
        {
            Event = bOverride ? System->CreateTweenActorFadeFromToWithParam(Actor, Params, 1.f, 0.f) :
                bOne ? System->CreateTweenActorFadeOut(Actor, 1.f, 1) : System->CreateTweenActorFadeOut(Actor);
        }
        else if (Kind == EProbeTarget::Component)
        {
            Event = bOverride ? System->CreateTweenSceneComponentFadeFromToWithParam(Sprite, Params, 1.f, 0.f) :
                bOne ? System->CreateTweenSceneComponentFadeOut(Sprite, 1.f, 1) : System->CreateTweenSceneComponentFadeOut(Sprite);
        }
        else
        {
            Event = bOverride ? System->CreateTweenWidgetFadeFromToWithParam(Image.Get(), Params, 1.f, 0.f) :
                bOne ? System->CreateTweenWidgetFadeOut(Image.Get(), 1.f, 1) : System->CreateTweenWidgetFadeOut(Image.Get());
        }
        if (!Test.TestNotNull(*Case, Event)) { continue; }

        FString Order;
        float AlphaAtFinish = -1.f;
        Event->OnTweenStartNative.AddLambda([&](UHorizonTweenEvent*) { Order += TEXT("S"); });
        Event->OnTweenUpdateNative.AddLambda([&](UHorizonTweenEvent*) { Order += TEXT("U"); });
        Event->OnTweenLoopNative.AddLambda([&](UHorizonTweenEvent*) { Order += TEXT("L"); });
        Event->OnTweenFinishedNative.AddLambda([&](UHorizonTweenEvent*)
        {
            AlphaAtFinish = ReadAlpha();
            Order += TEXT("F");
        });
        ON_SCOPE_EXIT
        {
            Event->OnTweenStartNative.Clear();
            Event->OnTweenUpdateNative.Clear();
            Event->OnTweenLoopNative.Clear();
            Event->OnTweenFinishedNative.Clear();
        };

        System->Tick(0.f);
        bool bPass = Event->GetTweenEventParam().PlayMode == Params.PlayMode
            && Event->GetTweenEventParam().NumOfLoop == 1 && Order == TEXT("S");
        FString Samples;
        // Legacy updates publish the previous alpha before advancing current duration.
        for (int32 Index = 0; Index <= (bForce ? 1 : 5); ++Index)
        {
            System->Tick(0.25f);
            const float T = FMath::Min(1.f, 0.25f * Index);
            const float Expected = bPing ? FMath::Abs(1.f - 2.f * T) : 1.f - T;
            Samples += FString::Printf(TEXT("%.2f,"), ReadAlpha());
            bPass &= FMath::IsNearlyEqual(ReadAlpha(), Expected, 1.e-4f);
        }
        if (bForce) { Event->Finish(true); }
        const float Terminal = bPing ? 1.f : 0.f;
        System->Tick(0.25f);
        bPass &= Event->IsFinished() && FMath::IsNearlyEqual(AlphaAtFinish, Terminal, 1.e-4f)
            && FMath::IsNearlyEqual(ReadAlpha(), Terminal, 1.e-4f)
            && Order == (bForce ? TEXT("SUUUF") : TEXT("SUUUUUUF"));
        Test.AddInfo(FString::Printf(TEXT("FadeProbe %s samples=%s finish=%.2f post=%.2f order=%s ok=%d"),
            *Case, *Samples, AlphaAtFinish, ReadAlpha(), *Order, bPass));
        Test.TestTrue(Case + TEXT(" property, terminal value and native callback order"), bPass);
    }
    return true;
}
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTweenActorFadeProbe,
    "Project.HorizonTween.Characterization.Fade.Actor", FadeFlags)
bool FTweenActorFadeProbe::RunTest(const FString& Parameters) { return RunFadeProbe(*this, EProbeTarget::Actor); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTweenSceneFadeProbe,
    "Project.HorizonTween.Characterization.Fade.SceneComponent", FadeFlags)
bool FTweenSceneFadeProbe::RunTest(const FString& Parameters) { return RunFadeProbe(*this, EProbeTarget::Component); }

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTweenWidgetFadeProbe,
    "Project.HorizonTween.Characterization.Fade.Widget", FadeFlags)
bool FTweenWidgetFadeProbe::RunTest(const FString& Parameters) { return RunFadeProbe(*this, EProbeTarget::Widget); }

#endif
