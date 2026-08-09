# HorizonTween Source Audit Status

Historical audit: 2026-02-11

Current reconciliation: 2026-08-09

Runtime baseline: `4e1475c`

Demo baseline before this documentation update: `7975925`

The original `HTD-BUG-0002` through `HTD-BUG-0019` findings are retained as historical evidence. This document records their status against the source above; it does not rewrite or close the historical work items.

## Fixed

| Item | Current evidence |
| --- | --- |
| `HTD-BUG-0002` | Invalid tween-system dereference was guarded by `a754eee`. |
| `HTD-BUG-0003` | Division was guarded by `a754eee`; finite and infinite nonpositive-duration lifecycle behavior was completed by `b081171` and hardened through `a5968bf`. |
| `HTD-BUG-0004` | Expired SceneComponent target access was guarded by `a754eee`. |
| `HTD-BUG-0005` | Duplicate pending-kill entries and negative managed counts were fixed by `a754eee`. |

## Contract resolved

| Item | Current evidence |
| --- | --- |
| `HTD-BUG-0008` | No supported off-game-thread manager caller was found. Runtime `4e1475c` documents the game-thread-only contract and adds development assertions at manager mutation and iteration boundaries; no lock was added. |
| `HTD-BUG-0009` | Off-thread subsystem spawning was not reproduced. Runtime `4e1475c` asserts the game thread before subsystem lookup/map mutation and actor spawning. |

## Current source findings

| Item | Current evidence or constraint |
| --- | --- |
| `HTD-BUG-0006` | Actor and SceneComponent FadeOut still use PingPong while Widget FadeOut uses Forward. |
| `HTD-BUG-0007` | Spline scale constraints still read current location instead of current scale. |
| `HTD-BUG-0010` | Mobility is still assigned directly instead of through `SetMobility`. |
| `HTD-BUG-0011` | TextBlock font mutation still uses `const_cast`. |
| `HTD-BUG-0012` | A BlueprintPure getter still returns a mutable parameter reference; changing it requires public API and Blueprint compatibility review. |
| `HTD-BUG-0016` | Invalid named tween-system weak entries are replaced on lookup but are not generally pruned. |
| `HTD-BUG-0017` | A public UFUNCTION parameter typo remains; changing it may affect serialized Blueprint pins. |
| `HTD-BUG-0018` | Pending-add admission does not explicitly reject duplicate FNames before unconditional `TMap::Add`; collision behavior needs a focused regression test and contract decision. |
| `HTD-BUG-0019` | The demo module header still includes the broad `Engine.h` header. |

## Deferred or not yet demonstrated

| Item | Reason |
| --- | --- |
| `HTD-BUG-0013` | Linear name lookup remains, but direct `TMap::Find(EventName)` is not valid with the current object-name key semantics. Redesign needs evidence. |
| `HTD-BUG-0014` | By-object operations still perform repeated type casts; no benchmark demonstrates material cost. |
| `HTD-BUG-0015` | Parent-slot traversal remains in widget update paths; no benchmark demonstrates material cost. |

## Current validation

- UE 5.8 `HorizonTweenDemoEditor Win64 Development`: succeeded at runtime `4e1475c`.
- `Plugin.SmokeTest.HorizonTween`: 11 discovered, 11 passed, 0 failed or skipped.
- `Plugin.UnitTests.HorizonTween`: 2 discovered, 2 passed, 0 failed or skipped.
- The game-thread lifecycle test covers subsystem/system creation and reuse, pending-add promotion, synchronous callbacks, `Finish`, pending-removal draining, and idle tick disablement.
- Shared Build/Base suite routing, fail-closed zero-test evidence, and the 300-second Gauntlet timeout are owned by `HUP-BUG-0018`.
- Tween consumer adoption waits for the final HUP Build/Base SHA and published suite/fixture paths.

Future implementation should be driven by current `horizon-tween` product work items, with public API and Blueprint compatibility reviewed separately from internal fixes.
