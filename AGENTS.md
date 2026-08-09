# AGENTS.md — HorizonTweenDemo

Unreal Engine 5.8 plugin demo project. Product-owned scripts live under `Build/Script/`; shared Unreal build infrastructure is pinned under `Build/Base/`.

## Quick Start

Initialize the dependency revisions recorded by the current checkout from Git Bash on Windows:

```sh
./git_submodule_update.sh
```

Do not use `git_checkout_main.sh` on a pinned validation or review branch: that legacy script force-switches the parent and every nested repository to `main`.

## Build Commands

Plugin Shipping:

```sh
./Build/Script/win64/plugin/shipping.sh
```

Editor Development:

```sh
./Build/Base/Script/platform/win64/editor/build_development.sh
```

Standalone Development:

```sh
./Build/Base/Script/platform/win64/standalone/build_development.sh
```

## Automation Tests

The product Gauntlet entrypoint is:

```sh
./Build/Script/win64/editor/test.sh
```

Shared semantic suite routing and zero-test enforcement are awaiting `HUP-BUG-0018`; do not treat the current shared aliases as the final smoke/unit contract.

For direct UE 5.8 validation, set `UNREAL_ENGINE_ROOT` and run:

```sh
"$UNREAL_ENGINE_ROOT/Engine/Binaries/Win64/UnrealEditor-Cmd.exe" \
  "$PWD/HorizonTweenDemo.uproject" \
  -unattended -nop4 -nosplash -NullRHI -NoSound \
  -stdout -FullStdOutLogOutput \
  '-ExecCmds=Automation RunTests Plugin.SmokeTest.HorizonTween' \
  '-TestExit=Automation Test Queue Empty'
```

Verified automation prefixes at runtime `4e1475c`:

- `Plugin.SmokeTest.HorizonTween`: 11 discovered, 11 passed.
- `Plugin.UnitTests.HorizonTween`: 2 discovered, 2 passed.

Tests are under `Plugins/HorizonTweenPlugin/Source/HorizonTween/Private/Tests/` and are guarded by `WITH_DEV_AUTOMATION_TESTS`.

## Runtime Contract

- Tween subsystem lookup, manager/event creation and mutation, target updates, and delegate execution are game-thread-only.
- Do not add locks, worker-thread support, or automatic task dispatch without a separately proven requirement and work item.
- Blueprint async-action event types are creation facades, not worker-thread APIs.
- Preserve callback ordering, finite/infinite loop behavior, and manager pending-add/pending-removal semantics unless a focused lifecycle item changes them.

## Code Style and Ownership

- Follow Unreal naming and ownership conventions (`U`, `A`, `F`, `E`, `T`, `b`; `TObjectPtr`, `TWeakObjectPtr`, and `TSoftObjectPtr` as appropriate).
- Keep generated headers last in Unreal headers and prefer forward declarations where practical.
- Use `LogHorizonTween` for plugin logging.
- Follow `.editorconfig`; avoid unrelated formatting rewrites.
- Runtime module: `Plugins/HorizonTweenPlugin/Source/HorizonTween/`.
- Plugin descriptor: `Plugins/HorizonTweenPlugin/HorizonTweenPlugin.uplugin`.

## CI Boundaries

- Product CI lives under `.azure-pipelines/` and `Build/Script/`.
- Shared Build/Base suite routing, fail-closed zero-test evidence, and Gauntlet timeout fixtures are owned by `HUP-BUG-0018` until its final SHA and adoption paths are published.
- Do not overwrite shared Gauntlet `ExecCmds`, filters, or timeout policy in an unrelated Tween change.
