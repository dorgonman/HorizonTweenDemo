# FadeOut endpoints · HT-TSK-0016

**Keep existing defaults for 5.9.** A caller that needs alpha to remain zero should use
the target-specific `CreateTween…FadeFromToWithParam` helper with alpha 1 → 0, Forward,
one iteration and an explicit duration. Changing the Actor and SceneComponent defaults
would remove a visible return leg for existing users. A consistently named one-way helper
would need a separate compatibility decision.

## Evidence

Win64 Development Editor 5.9.0 CL 61469031, NullRHI, Demo `6c7125e`, plugin
`3cf2dcb`, runtime `2e9bb88` plus opt-in instrumentation. The spline characterization
file was also compiled, outside this filter. Runtime DLL SHA-256
`91ccaa48f64aeeb1edbfa0b222988be877c867d0852a6b35fc4fe9fb8487b5d9`.

All three tests under `Project.HorizonTween.Characterization.Fade` passed, namely
`Actor`, `SceneComponent`, `Widget`. The report has no warning, failed, skipped
or pending cases. Fifteen traces cover five inputs per target. The Actor owns
a single PaperSprite component. The SceneComponent test directly targets that
component. Widget uses UImage. Measurements read actual sprite or image color
alpha. No material, GPU pixels or widget visibility flags are inferred.

| Defaults and explicit one iteration | Mode | Start | 0.25 s | 0.50 s | 0.75 s | 1 s | At finish | Next tick |
| --- | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| Actor | PingPong | 1 | 0.5 | 0 | 0.5 | 1 | 1 | 1 |
| SceneComponent | PingPong | 1 | 0.5 | 0 | 0.5 | 1 | 1 | 1 |
| Widget | Forward | 1 | 0.75 | 0.5 | 0.25 | 0 | 0 | 0 |

The helper declarations default to one second and one iteration. Legacy processing
publishes an update before incrementing time. The table labels the sampled time.
After the sample at 1 s, one more update publishes the clamped endpoint before
completion. A single PingPong iteration covers both legs. Explicit Forward yielded
the Widget row on all targets. Explicit PingPong yielded the Actor row on all targets.

Native order was start → six updates → finish with zero loop notifications. Calling
`Finish(true)` after the 0.25 s sample instead yielded start → three updates → finish,
including the forced endpoint. The finished delegate and following tick both observed
1 for Actor and SceneComponent and 0 for Widget. The test fails on a second finish,
an extra loop, a wrong mode or an alpha deviation above 1e-4.

The Demo README lists play modes and historical helper changes without promising a
specific terminal opacity. A literal search of the 487 Demo asset and map files found
no direct helper-name match. Indirect or external Blueprint consumers remain unknown.

## Reproduce

Use a disposable source copy with the listed pins. Copy `HorizonTweenFadeProbe.cpp`
to `Plugins/HorizonTweenPlugin/Source/HorizonTween/Private/Tests/`. Leave the
production module and default automation selectors unchanged. Set `$engine` to the
Engine directory and run these commands under the Unreal build lock.

```powershell
$project = (Resolve-Path .\HorizonTweenDemo.uproject).Path
& "$engine\Build\BatchFiles\Build.bat" HorizonTweenDemoEditor Win64 Development "-Project=$project" -MaxParallelActions=2 -NoHotReloadFromIDE -WaitMutex
if ($LASTEXITCODE) { throw 'Editor build failed' }
& "$engine\Binaries\Win64\UnrealEditor-Cmd.exe" $project /Engine/Maps/Entry -Unattended -NullRHI -NoSound -NoP4 -NoCompile -NoLiveCoding -Seconds=180 '-ExecCmds=Automation RunTests Project.HorizonTween.Characterization.Fade' '-TestExit=Automation Test Queue Empty' "-ReportExportPath=$PWD\FadeResults"
```

Check `FadeResults/index.json` for the exact three successful cases and 15
`FadeProbe` entries. Zero discovery or a process exit alone cannot establish a pass.
