# Choosing a clock for UI motion

HT-ISS-0006 · Private decision experiment for HorizonTween 5.9.1

**Recommendation.** Keep the actor clock for current tweens. For a future opt-in player,
prototype explicit manual advancement and a side-effect-free preview first. Defer real-time
playback until there is an owner that can actually supply ticks during pause, with a defined
suspend and resume policy. No existing node or callback changes in this experiment.

## Existing behavior

Reviewed at Demo `133474b`, plugin `3cf2dcb`, runtime `2e9bb88`.

- In `Private/Actor/HorizonTweenSystem.cpp`, the constructor enables ticking without opting into
  pause ticks. `Tick` rejects nested processing, passes its delta to each eligible event in both
  paths and disables ticking when idle. `EndPlay` closes channel admission and removes events.
- UE 5.9's `GameFramework/Actor.h` documents that global and custom dilation affect actor
  delta. Applying either multiplier again would slow a half-speed animation twice.
  `Engine/EngineBaseTypes.h` identifies pause ticks as a separate opt-in.
- In `Private/Event/HorizonTweenEvent.cpp`, paused events return immediately. Frozen events
  publish an update without advancing. The legacy path handles delay separately and calls
  update before incrementing duration. A near-zero duration crosses the terminal boundary
  for a subsequent processing call.
- In `Private/Event/HorizonTweenChannelLifecycle.cpp`, pending or reentrant operations are
  guarded. A frozen channel republishes its committed value. A nonnegative delta advances
  delay or progress, with a distinct start call. Completion after the final sample depends
  on matching lifecycle and revision. The existing single-iteration channel contract stands.

## Experimental rules

Select one source for the run. World takes effective actor time. Real takes elapsed
monotonic time from a hypothetical pause-capable driver. Manual accepts caller input only.
Reject other sources and recursive advancement. All three use integer units of 1/120 s.
The model tracks a linear normalized value. Each loop spans 60 units. A live internal
boundary samples the next iteration at zero. Natural completion clamps at one.

| Input | Clock and value | Ordered notifications |
| --- | --- | --- |
| World paused for 24 units, then 24 at half speed | World reaches 12, real reaches 48, manual stays at 0 | None |
| Explicit event pause | Ignore deltas, retain the prior partial step | None |
| Step 5, advance 7, pause, resume and advance 3 | Positions 5 then 10, remainder 2 then 0 | None |
| Advance 117 from 10 at step 5 | Reach 125 with 2 pending, sample 5/60 | Loop at 60, loop at 120 |
| Seek to 165, 30, 60, 800 on three loops | Preview 0.75, 0.5, 0, 1. Cursor stays at 125 | None, no writes or replay |
| Zero duration, bad step, invalid delta or invalid loop count | Reject before mutation. Zero delta is inert | None |
| Cross all three loops in one frame | Commit each boundary, end at 180 | Loop 60, loop 120, finished 180 once |
| Callback attempts nested advance then tears down | Nested advance rejected. Stop at first crossed boundary and drop the rest | Loop 60, removed 60 once |
| Advance or remove after finish | No further change | None |

For advancement, dispatch boundaries in the half-open interval (previous, new], in
ascending order. Record terminal state before the terminal callback. Callback pause or
teardown discards unused time in that advancing call. A preview seek is a pure query.
Changing the live cursor, reverse playback, infinite loops, fractional input ticks,
negative or nonfinite deltas and network determinism are unsupported. Limit the model to
1–64 iterations and a positive fixed step that divides the duration. A long input crosses
at most 64 boundaries without iterating across every frame.

## Reproduce

Run `python Build/Script/contracts/clock_experiment.py` with assertions enabled.
The private model checks world, real and manual inputs with unit and five-unit stepping.
It compares 30, 60 and 120 Hz, an irregular partition and a half-second jump against
the same expected timeline at 0.5, 1.0 and 1.5 s. All 90 boundary observations passed,
with exact event order, counts, cursor and remainder, and absolute value tolerance
1e-12. Separate checks exercise a non-boundary sample, invalid inputs, a crossed-loop
interruption, a very long delta and single settlement. These results describe an
offline numerical model. Engine pause delivery, render timing and actual Blueprint
callback execution require independent runtime tests.
