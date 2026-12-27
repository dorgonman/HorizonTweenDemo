// HT-TSK-0020. Read-only instrumentation for an isolated test module.
#include "Tests/HorizonTweenAutomationCommon.h"

#if WITH_EDITOR && WITH_DEV_AUTOMATION_TESTS

#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphNode.h"
#include "EdGraph/EdGraphPin.h"
#include "Engine/Blueprint.h"
#include "Engine/Engine.h"
#include "Engine/MemberReference.h"
#include "Engine/World.h"
#include "HorizonTweenSubsystem.h"
#include "Misc/DefinePrivateMemberPtr.h"
#include "Misc/ScopeExit.h"
#include "UObject/StrongObjectPtr.h"
#include "UObject/UnrealType.h"

// Test-only access to the private map's count. No production reflection or source change.
using FTweenNamedRegistry = TMap<FName, TWeakObjectPtr<AHorizonTweenSystem>>;
UE_DEFINE_PRIVATE_MEMBER_PTR(FTweenNamedRegistry, GTweenRegistryPtr, UHorizonTweenSubsystem, TweenSystemMap);

namespace
{
constexpr auto LegacyFlags = EAutomationTestFlags::EditorContext | EAutomationTestFlags::ProductFilter;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTweenLegacyNames,
    "Project.HorizonTween.Characterization.Legacy.NamedSystems", LegacyFlags)

bool FTweenLegacyNames::RunTest(const FString& Parameters)
{
    TWeakObjectPtr<AHorizonTweenSystem> Previous;
    // DestroyWorld releases world resources. UObject collection is a separate boundary.
    const auto CheckCollection = [&]()
    {
        const bool bBefore = Previous.IsValid();
        CollectGarbage(RF_NoFlags);
        AddInfo(FString::Printf(TEXT("RegistryProbe afterTeardown=%d afterCollection=%d"),
            bBefore, Previous.IsValid()));
        TestFalse(TEXT("Collected world has no surviving manager"), Previous.IsValid());
    };
    for (int32 Pass = 0; Pass < 2; ++Pass)
    {
        if (Pass > 0) { CheckCollection(); }
        UWorld::InitializationValues Values;
        Values.AllowAudioPlayback(false).RequiresHitProxies(false).CreatePhysicsScene(false)
            .CreateNavigation(false).CreateAISystem(false).ShouldSimulatePhysics(false)
            .SetTransactional(false).CreateFXSystem(false);
        TStrongObjectPtr<UWorld> World(UWorld::CreateWorld(EWorldType::Game, false, NAME_None, nullptr, false,
            ERHIFeatureLevel::Num, &Values));
        if (!TestNotNull(TEXT("Private world"), World.Get())) { return false; }
        World->SetShouldTick(false);
        GEngine->CreateNewWorldContext(EWorldType::Game).SetCurrentWorld(World.Get());
        ON_SCOPE_EXIT
        {
            World->DestroyWorld(false);
            GEngine->DestroyWorldContext(World.Get());
        };

        auto* Subsystem = World->GetSubsystem<UHorizonTweenSubsystem>();
        if (!TestNotNull(TEXT("World subsystem"), Subsystem)) { return false; }
        const auto& Registry = Subsystem->*GTweenRegistryPtr;
        TestEqual(TEXT("New world has a fresh registry"), Registry.Num(), 0);
        TestFalse(TEXT("Old world has no surviving manager"), Previous.IsValid());
        AddInfo(FString::Printf(TEXT("RegistryProbe world=%d initial=%d"), Pass, Registry.Num()));
        for (int32 Index = 0; Index < 8; ++Index)
        {
            const FName Key = Index < 4 ? FName(TEXT("Shared")) : FName(*FString::Printf(TEXT("Unique%d"), Index));
            AHorizonTweenSystem* System = Subsystem->GetOrCreateTweenSystemWithName(Key);
            if (!TestNotNull(TEXT("Manager created"), System)) { return false; }
            TestTrue(TEXT("Live manager reused"), Subsystem->GetOrCreateTweenSystemWithName(Key) == System);
            Previous = System;
            const int32 Before = Registry.Num();
            TestTrue(TEXT("Destroy accepted"), System->Destroy());
            CollectGarbage(RF_NoFlags);
            TestFalse(TEXT("Weak manager no longer resolves"), Previous.IsValid());
            int32 Live = 0;
            for (const auto& Pair : Registry) { Live += Pair.Value.IsValid() ? 1 : 0; }
            TestEqual(TEXT("No live managers remain"), Live, 0);
            AddInfo(FString::Printf(TEXT("RegistryProbe world=%d key=%s iteration=%d before=%d after=%d live=%d"),
                Pass, *Key.ToString(), Index, Before, Registry.Num(), Live));
        }
        Previous = Subsystem->GetOrCreateTweenSystemWithName(FName(TEXT("Shared")));
        TestTrue(TEXT("Manager available before teardown"), Previous.IsValid());
        AddInfo(FString::Printf(TEXT("RegistryProbe world=%d beforeTeardown=%d"), Pass, Registry.Num()));
    }
    CheckCollection();
    return true;
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FTweenLegacyPins,
    "Project.HorizonTween.Characterization.Legacy.SerializedPins", LegacyFlags)

bool FTweenLegacyPins::RunTest(const FString& Parameters)
{
    const UFunction* Color = AHorizonTweenSystem::StaticClass()->FindFunctionByName(
        TEXT("CreateTweenWidgetColorFromToWithParam"));
    const UFunction* Getter = UHorizonTweenEvent::StaticClass()->FindFunctionByName(TEXT("GetTweenEventParam"));
    if (!TestNotNull(TEXT("Color helper"), Color) || !TestNotNull(TEXT("Getter"), Getter)) { return false; }
    TestTrue(TEXT("Reflected parameter spelling"), FindFProperty<FProperty>(Color, TEXT("InTaInTweenTargetrget")) != nullptr);
    TestTrue(TEXT("Getter remains BlueprintPure"), Getter->HasAnyFunctionFlags(FUNC_BlueprintPure));

    for (const TCHAR* Name : {TEXT("WBP_Demo13"), TEXT("WBP_Demo16")})
    {
        const FString Path = FString::Printf(TEXT("/Game/HorizonTweenPluginDemo/UMG/%s.%s"), Name, Name);
        UBlueprint* Asset = LoadObject<UBlueprint>(nullptr, *Path);
        if (!TestNotNull(*Path, Asset)) { continue; }
        TArray<UEdGraph*> Graphs;
        Asset->GetAllGraphs(Graphs);
        int32 TweenCalls = 0;
        int32 Affected = 0;
        int32 Misspelled = 0;
        for (const UEdGraph* Graph : Graphs)
        {
            if (!Graph) { continue; }
            for (const UEdGraphNode* Node : Graph->Nodes)
            {
                if (!Node) { continue; }
                const auto* Ref = FindFProperty<FStructProperty>(Node->GetClass(), TEXT("FunctionReference"));
                if (Ref && Ref->Struct == FMemberReference::StaticStruct())
                {
                    const FName Member = Ref->ContainerPtrToValuePtr<FMemberReference>(Node)->GetMemberName();
                    if (Member.ToString().Contains(TEXT("Tween"))) { ++TweenCalls; }
                    if (Member == Color->GetFName() || Member == Getter->GetFName()) { ++Affected; }
                }
                for (const UEdGraphPin* Pin : Node->Pins)
                {
                    if (Pin && Pin->PinName == TEXT("InTaInTweenTargetrget")) { ++Misspelled; }
                }
            }
        }
        TestTrue(TEXT("Actual serialized tween calls examined"), TweenCalls > 0);
        AddInfo(FString::Printf(TEXT("PinProbe asset=%s graphs=%d tweenCalls=%d affectedCalls=%d typoPins=%d"),
            Name, Graphs.Num(), TweenCalls, Affected, Misspelled));
    }
    return true;
}
#endif
