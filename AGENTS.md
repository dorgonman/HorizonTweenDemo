# AGENTS.md — HorizonTweenDemo

Unreal Engine 5.9 plugin demo project. Product-owned scripts live under `Build/Script/`; shared Unreal build infrastructure is pinned under `Build/Base/`.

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

The product Gauntlet entrypoint requires an explicit semantic suite:

```sh
KANOBUILD_GAUNTLET_TEST_SUITE=smoke ./Build/Script/win64/editor/test.sh
KANOBUILD_GAUNTLET_TEST_SUITE=unit ./Build/Script/win64/editor/test.sh
KANOBUILD_GAUNTLET_TEST_SUITE=ci ./Build/Script/win64/editor/test.sh
```

There is no `default` or `full` suite; positional arguments are rejected and unsupported.
Jenkins explicitly selects `ci`, the union of every required suite, with a 600-second automation budget.
The Gauntlet node consumes the shared suite timeout; absent suite timeout retains the 300-second budget.

The shared Gauntlet router owns the final Automation command. HorizonTweenDemo adopts Build/Base SHA `910f03f13e50864f2432e3bfa2e3fca41b2201cf`.

Verified UE 5.9 automation at runtime `d880577`: the `ci` suite passed `40/40` tests with no warnings, failures, or skipped tests on 2026-11-11. Evidence is under `Intermediate/q59/r1/Result/`.
The required lanes split that union into `38/38` smoke cases (`Plugin.SmokeTest.HorizonTween`) and `2/2` unit cases (`Plugin.UnitTests.HorizonTween`).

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
- Build/Base SHA `910f03f13e50864f2432e3bfa2e3fca41b2201cf` owns shared suite routing, fail-closed zero-test evidence, and Gauntlet timeout policy.
- Product wrappers must not overwrite the final Automation command, resolved test filter, or timeout policy.
