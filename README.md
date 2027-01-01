## Get it on Fab

[Horizon Tween Plugin on Fab](https://www.unrealengine.com/marketplace/en-US/horizontween-plugin) — USD 19.99 (price checked 2026-12-13; see the Fab page for current pricing and licensing).

Try before you buy: this demo project plus the free NuGet editor build ([nuget.org/packages/HorizonTweenDemo](https://www.nuget.org/packages/HorizonTweenDemo/)) let you run the packaged demo before purchase. See "How to Run Demo Project before purchase" below.

[Marketplace](https://www.unrealengine.com/marketplace/en-US/horizontween-plugin) 


[![Build Status](https://dev.azure.com/hsgame/UEHorizonPlugin/_apis/build/status/HorizonTween/HorizonTweenDemo-Shipping-CI?repoName=HorizonTweenDemo&branchName=main)](https://dev.azure.com/hsgame/UEHorizonPlugin/_build/latest?definitionId=26&repoName=HorizonTweenDemo&branchName=main)

public feed: nuget.org  

[![nuget.org package in feed in ](https://img.shields.io/nuget/v/HorizonTweenDemo.svg)](https://www.nuget.org/packages/HorizonTweenDemo/)

## Repository and release status

Start with the [5.9.1 Blueprint channel guide](docs/blueprint-channels-5.9.1.md) for a progress bar, an interruptible panel and callback diagnostics.

The Unreal Engine 5.9 upgrade uses the `dev/5.9` branch. Release evidence is recorded under [`docs/releases/`](docs/releases/); use a published package or tag only when its artifact is explicitly available.


----------------------------------------------  
How to run the packaged demo before purchase (Win64 Editor, no source code):
1. Close the Editor. From a clean Demo ZIP or clone, run `install_game_package_from_nuget_org.cmd`
   on Windows with Windows PowerShell. The script downloads the pinned HorizonTweenDemo 5.9.1.457
   archive, checks SHA-256 and installs the Win64 modules for UE 5.9 build 61469031. No elevation,
   Git tags, Git client or global package manager is required. For offline use, pass
   `-Package "D:\Downloads\HorizonTweenDemo.5.9.1.457.nupkg"` to the same command.
2. Verify `UnrealEditor-HorizonTweenDemo.dll` in `Binaries\Win64` and
   `UnrealEditor-HorizonTween.dll` in `Plugins\HorizonTweenPlugin\Binaries\Win64`.
   A missing plugin descriptor is generated for binary-only ZIPs. Existing descriptors are preserved.
   If verification fails, check the archive version and your engine build. Use a fresh copy for a
   different plugin version. The installer never selects the newest cached package.
3. Open `HorizonTweenDemo.uproject`.

Legacy `UE4Editor-*` filenames are not valid UE 5.9 installation evidence.

----------------------------------------------

 

----------------------------------------------  
<h2 align="center">				
			HorizonTweenPlugin<br>
					5.9.1   <br>
			http://dorgon.horizon-studio.net  <br>
				dorgonman@hotmail.com  <br>
</h2>
----------------------------------------------  

The goal of this plugin is to provide on the fly tween animation for UnrealEngine with full control of tween event.



## Current compatibility evidence

Repository metadata currently targets Unreal Engine 5.9:

* `HorizonTweenDemo.uproject`: `EngineAssociation` 5.9
* `HorizonTweenPlugin.uplugin`: `EngineVersion` 5.9.0 and `VersionName` 5.9.1
* Project version: 5.9.1.387

The 5.9.0 baseline validation (runtime `d880577`) passed Visual Studio generation, Win64 Development Editor and Game builds, all 40 CI automation tests, and Development cook, stage, pak, and archive on 2026-11-11. The CI run had no warnings, failures, or skipped tests. Historical support for older Unreal Engine versions remains in Version History.

Visual Studio generation and Automation builds resolve the active engine from UBT's `EngineDir` or the generated `.csproj.props` before falling back to `UNREAL_ENGINE_ROOT`. Installed engines use prebuilt AutomationTool DLLs automatically. Regenerate Visual Studio project files after changing engines; `.sln`, `.slnx`, and `.props` are local generated outputs.

## UE 5.9 local validation

Run from `Build/Base` with process-local settings. Leave `KANOBUILD_UBT_ARGS` and `PROJECT_UBT_ARGS` unset so Unreal selects its preferred compiler.

```powershell
$env:UNREAL_ENGINE_ROOT = 'H:/EpicGames/Installed/UE_5.9'
$env:PROJECT_BRANCH = 'dev/5.9'
$env:KANOBUILD_SKIP_SUBST = '1'
pixi run "$env:UNREAL_ENGINE_ROOT/Engine/Build/BatchFiles/Build.bat" -projectfiles -project=D:/_work/_Horizon/HorizonTweenDemo/HorizonTweenDemo.uproject -game -rocket -progress
$env:BUILD_GRAPH_TARGET = 'CompileEditorOnly'
pixi run build-win64-editor-development
Remove-Item Env:BUILD_GRAPH_TARGET

$qaProjectRoot = "$env:UNREAL_ENGINE_ROOT/HorizonTweenDemo"
$env:KANOBUILD_QA_WORKSPACE = $qaProjectRoot
$env:KANOBUILD_TEST_REPORT_ROOT_DIRECTORY = "$qaProjectRoot/Intermediate/q59/r1"
$env:KANOBUILD_TEST_RESULT_REPORT_DIRECTORY = "$env:KANOBUILD_TEST_REPORT_ROOT_DIRECTORY/Result"
$env:KANO_RENDER_REPORT_ROOT = $env:KANOBUILD_TEST_REPORT_ROOT_DIRECTORY
$env:KANOBUILD_GAUNTLET_TEMP_DIR = "$qaProjectRoot/Intermediate/q59/t1"
$env:KANOBUILD_GAUNTLET_TEST_SUITE = 'ci'
$env:KANOBUILD_GAUNTLET_ADDITIONAL_COMMAND_LINE = '-ini:EditorPerProjectUserSettings:[/Script/ModelContextProtocol.ModelContextProtocolSettings]:bAutoStartServer=False'
$env:KANOBUILD_SKIP_TAR = '1'
pixi run run-win64-editor-gauntlet-test-no-coverage

$env:KANOBUILD_SKIP_ARCHIVE_PLATFORM_CLEAN = '1'
$env:KANOBUILD_EXTRA_BUILDCOOKRUN_ARGUMENTS = '-stagingdirectory=D:/_work/_Horizon/HorizonTweenDemo/Saved/StagedBuilds/UE59-20261111-b'
pixi run build-win64-standalone-development
```

The shared wrapper certifies the project junction under the engine root. Keep report and temp paths on that junction and use fresh short paths when retaining earlier runs. The `ci` suite selects `Plugin.SmokeTest.HorizonTween+Plugin.UnitTests.HorizonTween` with a 600-second budget.

Local evidence is under `Intermediate/q59/`: `gen.log`, `editor.log`, `tests.log`, `package.log`, `package-final.log`, `r1/Result/index.json`, and `artifact-hashes.json`. The final package rerun passed after removing a cook-list entry for a map deleted in 2019. The missing-map warning is gone. Cook reported zero errors and nine warning entries: six existing asset warnings plus three incremental-replay duplicates. These cover three assets with empty engine versions, two enum display-name migrations, and an old skeleton serialization version. Existing assets were not resaved.

The rebuilt, staged, and archived executables have matching SHA-256 hashes in `artifact-hashes.json`. The archive is under `Intermediate/BuildArtifacts/BuildPackage/Win64/dev-5.9/5.9.0.387.299/Development/Standalone`. Packaging also reports that the existing `../../Engine/Content/Automation` NonUFS staging directory is absent. Packaged-app launch, packaged automation reports, Shipping, and other target platforms remain unverified.

-----------------------
Installation Guide
-----------------------  

put HorizonTweenPlugin into YOUR_PROJECT/Plugins folder, 
and then add module to your project 
YOUR_PROJECT.Build.cs:
PublicDependencyModuleNames.AddRange(new string[] { "HorizonTween" });

-----------------------
User Guide
-----------------------  

Just drag HorizonTweenSystem to your level and start create your tween animation.

-----------------------
Technical Details
-----------------------  

List of Modules: HorizonTween (Runtime)  

Currently verified platform: Win64 Editor and Development packaging on Unreal Engine 5.9

Other platforms and older engine versions require release-specific evidence.

Demo Project: https://github.com/dorgonman/HorizonTweenDemo 

DemoVideo: https://www.youtube.com/watch?v=8AbLq0jagak&feature=youtu.be  

-----------------------
What does your plugin do/What is the intent of your plugin
-----------------------  

The core feature in this plugin:  

* Tween for Actor, SceneComponent and UMG Widget, no C++ code required. (MoveFromTo, RotationFromTo, ScaleFromTo, ColorFromTo and MoveSplinePath)

* Blueprint only, no C++ code required. Of course, you can also use it in C++.  

* Event Callback:OnTweenStart, OnTweenUpdate, OnTweenLoop OnTweenFinished, so you can fire your own custom event at any point (powered by the Unreal Engine delegate system).

* Collision detection support for Actor and SceneComponent, use flag bSweep, bTeleport, bCollideAndFinishEvent for tween event control. You can also check SweepHitResult in OnTweenUpdate callback to fire your own custom function if you want additional behavior.  

* Support tween along spline path for Actor, SceneComponent and Widget.  

* Support multiple TweenStart and TweenEnd for TweenEvent param that helping user design fancy tweening animation.  

* TweenSystem event control method: StopTweenEventByName, PlayTweenEventByName, PauseTweenEventByName, ResumeTweenEventByName, RemoveTweenEventByName, StopAllTweenEvent, PlayAllTweenEvent, PauseAllTweenEvent, ResumeAllTweenEvent, RemoveAllTweenEvent.  

* About 30 type of Lerp mode are implemented: Linear Lerp, BounceInOut, InterpSinInOut...you can also design a custom curve in Unreal Editor if the default lerp modes do not meet the requirement.

* Implemented PlayMode: Forward, Reverse and PingPong.  

* Use NumOfLoop, Duration, DelayInit and DelayLoop in TweenEvent parameter to control loop behavior.  

* Use bSweep, bTeleport, bCollideAndFinishEvent and SweepHitResult in TweenEvent parameter to control collision behavior.  

-----------------------
Contact and Support
-----------------------  

email: dorgonman@hotmail.com


-----------------------
 Version History
----------------------- 


*5.9.1

  Update to 5.9.1

  Added retargetable float and widget-translation tween channels with lifecycle IDs, outcome notifications, admission and reentrancy guards (HT-TSK-0011).

  See docs/releases/5.9.1.md for details.

*5.9.0

* Update to 5.9.0

* Reject occupied typed event names before construction so a returned unfinished event is not silently discarded (HT-BUG-0007)

* Document and assert the game-thread-only tween lifecycle contract (HT-TSK-0001)

* Define and implement the Play replay and finite-completion contract (HT-TSK-0005)

* Fix nonpositive-duration iterations, reentrant Finish recursion, per-iteration Loop emission, and the registered module accessor (HT-BUG-0001/0002/0003/0004)

* Keep the reflected Finished observer visible in packaged builds (HT-BUG-0006)

*5.8.0

* Update to 5.8.0

*5.7.0

* Update to 5.7.0

*5.6.0

* Update to 5.6.0

*5.5.0

* Add EditorCustomVirtualPath for uplugin

*5.4.0

* Use TObjectPtr instead of RawPointer

* [CppCheck] Fix Condition 'pFont' is always true

* [BugFix] Fix warning: UE_NODISCARD has been deprecated and should be replaced with [[nodiscard]].

*5.3.0

	Update to 5.3.0

*5.2.0  

* [TweenWidgetColor] Refactor TweenStart get DefaultValue

* [TweenSystem] Fix CreateTweenWidgetEventWithParam category

* [BugFix][TweenSystem] Fix TweenEvent failed to Tick when added during OnTweenFinished calback

* [New][TweenSystem] VisibleAnwhere for TweenEventMap, PendingKillTweenEvenList, PendingAddTweenEvenList, so we can see it in editor


*5.1.0  

	Update Plugin to 5.1.0

*5.0.0    

* [Refactor] Make all Plugin Functions Naming convention consistance With Unreal. WARNING: this change may break BP compile, you will need to relink parameters of afftected BP Nodes.

* [BugFix] UE5's FMath::Lerp<T> not work as expect for FRotator

*4.27.0    

	Update to 4.27

*4.26.0    
  
* [New][HorizonTweenSystemLibrary] GetTweenSystemWithName will call SetActorLabel in editor

* [Refactor] Implement HorizonTweenSubsystem for TweenSystem instance management


*4.25.0 
	
	Update to 4.25

*4.24.0 

	[Fix] InlineEditConditionToggle Crash  
	


*4.23.0  

	New: Tween color for UPaperSpriteComponent and WidgetComponent  

	New: Implement CreateTweenActorColorFromToWithParam, CreateTweenActorFadeFromToWithParam, CreateTweenActorFadeIn, CreateTweenActorFadeOut, CreateTweenActorFadeInOut  

	New: Implement CreateTweenActorShake, CreateTweenActorShakeWithParam  

	New: Implement CreateTweenActorRotatorFromToWithParam  

	New: Implement CreateTweenActorScaleIn, CreateTweenActorScaleOut, CreateTweenActorScaleInOut, CreateTweenActorScaleFromToWithParam  

	New: Implement CreateTweenActorMoveFromTo, CreateTweenActorMoveFromToWithParam   

	BugFix: [HorizonTweenSystem] Fix GetNumTweenEvent, should be TweenEventMap.Num() + PendingAddTweenEvenList.Num() - PendingKillTweenEvenList.Num();  

	Refactor: Deprecated CreateTween for default TweenSystem  


*4.22.0  

	New: [HorizonTweenSystem] GetTweenSystemWithName  

	New: [HorizonTweenSystemProxy] Add TweenFrom and TweenTo param to HorizonTweenSystemProxy  

	Refactor: Adjust all getter to BlueprintPure

	BugFix:Fix Array has changed during ranged-for iteration warning when add event in tween event callbacks




*4.21.0  

	BugFix: CurrentAlpha in UHorizonTweenEvent::Finish for EHorizonTweenPlayMode::PingPong

	BugFix: Expose bUseCustomCurve for BP to fix bUseCustomCurve are set to true by engine.  

	BugFix: CurrentAlpha in Reverse PlayMode of first update is 0(should be 1)

	BugFix: CurrentDuration and CurrentAlpha value in UHorizonTweenEvent::Finish(bool bTweenToEnd = true)

	Update to 4.21


*4.20.1  

	BugFix: Expose bUseCustomCurve for BP to fix bUseCustomCurve are set to true by engine.

	BugFix: CurrentDuration and CurrentAlpha value in UHorizonTweenEvent::Finish(bool bTweenToEnd = true)

	BugFix: CurrentAlpha in UHorizonTweenEvent::Finish for EHorizonTweenPlayMode::PingPong




*4.20.0  

	New: Flag to Pause TweenEvent when TweenLoop is triggered(TweenEventParam.bPauseOnTweenLoop)

*4.19.0  

	New: MultiTween Event for Actor, SceneCompoent and Widget, [check video demo here](https://www.youtube.com/watch?v=Tg0sqlCbAHU)

	New: Implement GetTimeRange for FHorizonTweenEventCustomCurve and FHorizonTweenEventCustomColorCurve

	New: Add UHorizonTweenEvent::GetTweenSystem

	Refactor: change .h and .cpp folder structure

	Refactor: meta = (EditCondition = "bUseCustomCurve") for Custom curve

	Refactor EventMacro

	Refactor: Change widget dependency module from PrivateDependencyModuleName to PublicDependencyModuleName

	Refactor Classes folders

*4.18.0  

	REFACTOR: Change the inheritance of AHorizonTweenSystem from AActor to AInfo.


*4.17.0  

	UPDATE: Update to engine 4.17.0, and plugin's VersionName will also follow engine's version.

	UPDATE: Now BP user can call GetCurrentLerp in any TweenEvent for customize their own tween event.

	UPDATE: Refactor parameter name: pTarget to TweenTarget for BP display in TweenSystem's tween creating function.

	NEW: implement StopTweenEventByObject, PlayTweenEventByObject, ResumeTweenEventByObject, RemoveTweenEventByObject, FinishTweenEventByObject in TweenSystem. If your UObject are associated with a TweenEvent in TweenSystem, then it will execute corresponding action.

	NEW: implement global DefaultTweenSystem and CreateDefaultTweenEventFunctions for all exist tween events.

	New: implement CreateTweenBaseTypes(float FVector, FVector2D, FRotator, SplinePath)

	Refactor: redesign blueprint function Category, all functions in plugins are put into relative Category group. Currently all Plugin functions are grouped into following Category: HorizonPlugin|TweenFunctionLibrary, HorizonPlugin|TweenSystemLibrary, HorizonPlugin|TweenSystemLibraryProxy, HorizonPlugin|TweenSystemProxy. TweenFunctions in TweenSystemLibrary and TweenSystemLibraryProxy will use global DefaultTweenSystem to create TweenEvents.

	Deprecated: paramImpl.bShortestPath in CreateTweenActorRotatorFromToEventWithParam and CreateTweenSceneComponentRotatorFromToEventWithParam are deprecated and will be removed in future plugin release, please recreate paramImpl and use bUseShortestPath instead.


*1.2.1  

	upgrade engine version to 4.16

*1.2.0  

	UPDATE: upgrade engine version to 4.15

	NEW: Add HorizonTweenSystemProxy for blueprint user, now you can create an async node in EventGraph for all TweenEvent. All tween creation method put under HorizonPlugin|TweenSystemProxy category. Please check http://horizon-studio.net/ue4/horizon_tween_plugin/doc/doxygen/html/index.html for more detail.

*1.1.0  

	UPDATE: upgrade engine to 4.14

	NEW: add FinishTweenEventByName and FinishAllTweenEvent with param bTweenToEnd that can control if we want to set current tween alpha to 1 before finish the event.

*1.0.1   

	FIX package error by adding category to all parameter, ref: https://answers.unrealengine.com/que...de-plugin.html

*1.0.0  

	NEW: First Version including core features.
