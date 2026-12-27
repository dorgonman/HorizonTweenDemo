# Swept movement and replay · HT-TSK-0026

**Both targets expose a stale blocking hit at replay start.** The first new movement
clears that hit. The probe includes a focused failing assertion for this distinction.
No endpoint overshoot, delayed overwrite of a replacement or duplicate terminal was
observed in the cases below. No runtime behavior was changed.

## Fixture

Win64 Development Editor 5.9 CL 61469031, NullRHI, Demo `6c7125e9624e0fb460336efc21c3e3125c7431c0`, plugin
`3cf2dcb95a9c7d56fbe6ad84cfcf65aeb248ec90`, runtime `2e9bb885fac053384b88599eec7f5de1a23fde77` with opt-in test files. DLL SHA-256
`80d4f8ec7e939642f43685914442015beb81f586e027236626f38ed2ba4b8bd6`. Both paths use a movable box with half-extent 5.
Actor moves the root through the actor API. SceneComponent moves the box directly.
A fixed wall at X=50 has half-width 5. The standalone 100-unit control sweep verified
a blocking hit on that wall, center X=40, impact X=45 and final X=38.900.
The difference comes from UE's distance-dependent `PullBackHit` in
`PrimitiveComponent.cpp`. The test world registers physics bodies synchronously.

The first two fixture runs rejected the valid pullback position. The third
measured the movement but incorrectly required the wall limit after disabling
collision in the freeze case. The final assertions check the limit only while
collision is enabled and test the replay-start hit separately.

## Results

Both `Project.HorizonTween.Characterization.Sweep.Actor` and
`Project.HorizonTween.Characterization.Sweep.SceneComponent` failed the replay
assertion only. Verify JSON case results even when the Editor exits zero.
All 18 motion checks matched. In each row the two target paths agree.
The normal step is 0.25 s for a 1 s move toward X=100. S means native start,
U means native update, F means native finish and R means replacement finish.
Each `SweepFrame` entry records the original event's most recent request
and the post-tick transform. The callback records the original finish position before any replay reset.

| Scenario | First finish X | Final and next tick X | Order |
| --- | ---: | ---: | --- |
| No wall or sweep disabled | 100 | 100 | SUUUUUUF |
| Sweep and stop, with or without teleport | 38.975 | 38.975 | SUUUF |
| No stop, freeze on impact then disable wall | 100 | 100 | SUUUUUUUF |
| Long frame of 2 s | 38.900 | 38.900 | SUUF |
| Clear wall and replay in finish callback | 38.975 | 100 | SUUUFSUUUUUUF |
| Replace in finish callback, new goal −100 | 38.975 | −100 | SUUUFR |
| Stop with tween-to-end enabled | 38.975 | 38.975 | SUUUUF |

The normal blocked step requests X=50 from X=25. The long frame requests X=100
from zero. Both stop before contact. Tween-to-end issues another update without
a second finish. After replacement, the old event produces no further updates.

## Minimal replay

1. Start the swept move with stop-on-hit enabled. In the first finished callback
   read the hit and position, disable the wall, reset X to zero and invoke Play.
2. In the second start callback read `TransformParam.SweepHitResult.bBlockingHit`.
   It is still true even though this run has not moved. The first new movement
   makes it false. The run then reaches X=100 and completes once.
3. In a separate lifecycle review, decide whether to clear the previous hit before
   announcing a new start. Preserve the original terminal callback's access to its hit.

## Reproduce

Use a disposable Demo with the listed source pins. Copy `HorizonTweenSweepProbe.cpp`
into `Plugins/HorizonTweenPlugin/Source/HorizonTween/Private/Tests/`.
The measured build also contained the spline, fade and legacy probes outside
this filter. Set `$engine` to the Engine directory and run under the Unreal lock.

```powershell
$project = (Resolve-Path .\HorizonTweenDemo.uproject).Path
& "$engine\Build\BatchFiles\Build.bat" HorizonTweenDemoEditor Win64 Development "-Project=$project" -MaxParallelActions=2 -NoHotReloadFromIDE -WaitMutex
if ($LASTEXITCODE) { throw 'Editor build failed' }
& "$engine\Binaries\Win64\UnrealEditor-Cmd.exe" $project /Engine/Maps/Entry -Unattended -NullRHI -NoSound -NoP4 -NoCompile -NoLiveCoding -Seconds=180 '-ExecCmds=Automation RunTests Project.HorizonTween.Characterization.Sweep' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWD\SweepResults"
```

Inspect `SweepResults/index.json`, including both wall controls, 18 `SweepProbe`
entries, the per-frame traces and exact failed assertion messages.
