# Legacy integration audit · HT-TSK-0020

Demo `6c7125e`, plugin `3cf2dcb`, runtime `2e9bb88`. UE 5.9.0 CL 61469031, Win64
Development Editor, NullRHI. Inspection and opt-in tests only. The existing public
API, object lifetime policy and serialized assets are unchanged.

## Findings

| Historical reference | Current evidence and expected behavior | Impact and disposition |
| --- | --- | --- |
| HTD-BUG-0010 | `Public/Event/HorizonTweenActorEvent.h:26` and `HorizonTweenSceneComponentEvent.h:25` write Mobility directly. A registered component needs consistent engine state after a mobility change. | A direct assignment could skip registration updates. The automation targets were already movable. Exercise static registered roots before proposing a private setter change. |
| HTD-BUG-0011 | `Private/Event/HorizonTweenWidgetEvent.cpp:324` casts away const on the TextBlock font. A displayed font change should invalidate affected UI. | A stale outline is possible. A headless UImage check does not cover TextBlock rendering. Compare copy-and-set against the current path under a rendered test before changing it. |
| HTD-BUG-0012 | `Public/Event/HorizonTweenEvent.h:117` returns a mutable parameter reference. Reflection confirms BlueprintPure. Querying parameters should not unexpectedly mutate playback. | Native callers can change parameters through the reference. Blueprint writable aliasing was not established. Preserve this signature and review a value-returning alternative separately. |
| HTD-BUG-0016 | `Private/HorizonTweenSubsystem.cpp:32–54` replaces stale values on same-name lookup. The map should not keep the manager alive. Tests below found stale keys with zero live actors. | Distinct names grow the per-world key set. Measure long-world churn before proposing bounded private pruning. No evidence here of retained live actors after collection. |
| HTD-BUG-0017 | `Public/Actor/HorizonTweenSystem.h:498` declares `InTaInTweenTargetrget` on `CreateTweenWidgetColorFromToWithParam`. The reflected spelling matches. Saved node links depend on stable pin identities. | A rename could break existing graphs. Preserve the pin pending a migration fixture that actually uses this helper. |
| HTD-BUG-0019 | `Source/HorizonTweenDemo/HorizonTweenDemo.h:5` includes `Engine.h`. The Demo should compile with explicit dependencies. | Win64 Editor compiles. No isolated include-cost comparison was run. Defer header cleanup to a scoped build test. |

## Measured lifetime and serialized callers

`Project.HorizonTween.Characterization.Legacy.NamedSystems` and
`Project.HorizonTween.Characterization.Legacy.SerializedPins` passed on the instrumented
DLL with SHA-256 `f89211c62624936be56033855ccb7a0a8b6c45d8dece971a6449cf66f9e4611a`.
There were zero warnings, failures or skipped cases in the final report.

Two private game worlds produced identical registry traces. Each started at zero.
Four destroy/collect/recreate iterations on Shared left one entry each time. Four
additional distinct keys raised the count to 2, 3, 4 and 5. All 16 destruction checks
found zero live managers after collection. Recreating Shared before world destruction
kept the count at five. The new world began at zero.

The first test assumed that destroying the world immediately invalidated the last
weak pointer. That assertion failed in both worlds. The second test measures the two
boundaries separately. In both cases the weak pointer still resolved after world
teardown and stopped resolving after garbage collection. Checking a weak pointer alone
cannot prove that the owner world is still usable.

The probe loaded the original WBP_Demo13 and WBP_Demo16 assets without saving them.
It inspected two graphs each, with 22 and seven tween-named function references
respectively. Neither graph set had a call to the affected color helper or getter,
or a pin matching the misspelling. This is a bounded sample. The similarly named
`CreateTweenWidgetColorFromToEventWithParam` is a different function.

## Reproduce

In a disposable Demo with the listed source pins, copy `HorizonTweenLegacyProbe.cpp`
into `Plugins/HorizonTweenPlugin/Source/HorizonTween/Private/Tests/`. The test uses
UE's private-member pointer macro solely to observe the registry. Its dependency on a
private field is deliberate. Keep it outside production and default test discovery.
The measured build also contained the spline and Fade probes, excluded by the filter.

Under the Unreal lock, from the Demo root with `$engine` set to the Engine directory, use these commands.

```powershell
$project = (Resolve-Path .\HorizonTweenDemo.uproject).Path
& "$engine\Build\BatchFiles\Build.bat" HorizonTweenDemoEditor Win64 Development "-Project=$project" -MaxParallelActions=2 -NoHotReloadFromIDE -WaitMutex
if ($LASTEXITCODE) { throw 'Editor build failed' }
& "$engine\Binaries\Win64\UnrealEditor-Cmd.exe" $project /Engine/Maps/Entry -Unattended -NullRHI -NoSound -NoP4 -NoCompile -NoLiveCoding -Seconds=180 '-ExecCmds=Automation RunTests Project.HorizonTween.Characterization.Legacy' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWD\LegacyResults"
```

Check both case states and the `RegistryProbe` and `PinProbe` entries in
`LegacyResults/index.json`. The process can return zero when assertions fail.
