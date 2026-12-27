# Spline scale constraints · HT-TSK-0015

**Reproduced on both paths.** Win64 Development Editor 5.9.0 CL 61469031,
Demo `6c7125e9624e0fb460336efc21c3e3125c7431c0`, plugin
`3cf2dcb95a9c7d56fbe6ad84cfcf65aeb248ec90`, runtime
`2e9bb885fac053384b88599eec7f5de1a23fde77` plus the opt-in test file.
The measured module DLL SHA-256 was
`ad48bf61773d159503f25b01aed74fa99e7843a0ea4b46887db0893423c4cae8`.

## Results

The Editor build completed. The process returned zero after draining automation.
**The JSON report failed both tests.** Each had eight failed assertions, zero warnings
and no skipped cases. Keep the original scale assertions until a separate fix is approved.

| Test under Project.HorizonTween.Characterization.SplineScale | Unmasked controls | Lock X | Lock YZ |
| --- | ---: | ---: | ---: |
| Actor | 4/4 pass | 0/4 pass | 0/4 pass |
| SceneComponent | 4/4 pass | 0/4 pass | 0/4 pass |

Each row covers local and world space with positive and signed nonuniform scale.
The parent has translation (50,60,70), yaw 30° and scale (2,3,4). Translation and
rotation tweening are disabled. The target's location stays (1200,500,300) in the
selected space. Both paths and both spaces produced the same observations.

| Input and mask | Expected scale | Observed scale |
| --- | --- | --- |
| (1,2,3) → (2,4,5), YZPlane, start | (1,2,3) | (1,500,300) |
| Same, midpoint | (1.5,2,3) | (1.5,500,300) |
| Same, endpoint and completion | (2,2,3) | (2,500,300) |
| Same, XOnly, completion | (1,4,5) | (1200,4,5) |
| (-1,2,-3) → (-2,4,-5), YZPlane, completion | (-2,2,-3) | (-2,500,300) |
| Same, XOnly, completion | (-1,4,-5) | (1200,4,-5) |

`ConstrainsVector` restores the named axes. To animate X alone select `YZPlane`.
With `XOnly`, X itself must remain fixed. The log contains 144 samples, six per case
at 0, 0.25, 0.5, 0.75, 1.0 and the subsequent completion tick. All 48 control
samples matched and all 96 constrained samples failed the 1e-4 tolerance.

## Reproduce in an isolated source copy

Keep this negative test outside the default suites. In a disposable Demo with the pinned
plugin and runtime populated, copy only `HorizonTweenSplineScaleProbe.cpp` into
`Plugins/HorizonTweenPlugin/Source/HorizonTween/Private/Tests/`. Set `$engine` to the
UE installation's Engine directory and run from the Demo root under the Unreal build lock.

```powershell
$project = (Resolve-Path .\HorizonTweenDemo.uproject).Path
& "$engine\Build\BatchFiles\Build.bat" HorizonTweenDemoEditor Win64 Development "-Project=$project" -MaxParallelActions=2 -NoHotReloadFromIDE -WaitMutex
if ($LASTEXITCODE) { throw 'Editor build failed' }
& "$engine\Binaries\Win64\UnrealEditor-Cmd.exe" $project /Engine/Maps/Entry -Unattended -NullRHI -NoSound -NoP4 -NoCompile -NoLiveCoding -Seconds=180 '-ExecCmds=Automation RunTests Project.HorizonTween.Characterization.SplineScale' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWD\SplineResults"
```

Inspect `SplineResults/index.json` for the exact two names, outcomes and `ScaleProbe`
entries. An empty report is inconclusive.

## Separate fix proposal

In the two spline `SetScale` implementations, supply `GetActorScale` or
`GetSceneComponentScale` in place of their location counterparts. Preserve coordinate-space
selection and mask semantics. Re-run the unchanged probe, including signed and transformed-parent
controls. This characterization makes no runtime change.
