# Tracking a moving destination

HT-ISS-0005 · Offline experiment for HorizonTween 5.9.1

**Recommendation — defer a public Follow API.** A 100 ms half-life greatly reduces peak lag with frequent
destination changes in this example. Constant speed settles sooner here. Use the half-life prototype for
responsive indicators where small trailing errors are acceptable. Keep a fixed-duration Retarget for
transitions with a deadline. A public node would need an explicit way to end tracking before settlement.

Run `python Build/Script/contracts/follow_experiment.py > traces.csv` from the Demo root.
The script writes positions, lag and terminal counts on stdout and a summary on stderr. Python's standard
library suffices. The 36 traces cover scalar and XY targets, three response laws, two frame schedules and
30, 60 and 120 Hz. The normal schedule emits 40 rows per trace, the hitch schedule 39.

## Reference and controls

At Demo `1dd3e0b`, plugin `3cf2dcb`, runtime `2e9bb88`, the channel implementation in
`Private/Actor/HorizonTweenChannel.cpp` starts a retarget from the committed value. The Widget adapter in
`Private/Event/HorizonTweenChannelEvent.cpp` publishes the translation. The experiment models that restart
with QuadIn, duration 0.5 s, and no pause, delay, callbacks or external writers. The speed control moves at
80 units/s along the vector to the current goal, clamped to the remaining distance. The third control uses
`alpha = 1 - 2^(-dt / halfLife)` and interpolates from the last committed value each frame. For a static
target the error after 0.1 s falls from 100 to 50. This law makes no promise about velocity continuity.

Start at zero. Send goals 10, 20, …, 100, 90, …, 0 every 100 ms from 0.0 through 1.9 s, then hold zero.
The translation follows the unit vector (0.6, -0.8). A 200 ms frame from 0.4 to 0.6 s holds the last
known goal until that frame ends. The 0.5 s command is dropped and the newest sample wins at 0.6 s.
Record Euclidean error **before** applying each new goal. Compare identical schedules at common sample
times across frame rates with absolute tolerance 1e-9 and exact terminal counts. The arithmetic uses
Python floats. Engine float quantization, Slate redraw and Blueprint execution are outside this model.

## Results

Mean and peak error use the first two seconds, with 20 samples normally and 19 during a hitch.
Settlement times are seconds from the beginning at 60 Hz. The two target shapes agree to the precision shown.

| Response | Normal mean | Normal peak | Hitch mean | Hitch peak | Normal / hitch settlement |
| --- | ---: | ---: | ---: | ---: | ---: |
| Restart QuadIn | 37.7414 | 80.4402 | 35.6093 | 77.5809 | 2.4000 / 2.4000 |
| Constant speed | 9.2000 | 20.0000 | 8.6316 | 20.0000 | 2.2000 / 2.2000 |
| Half-life | 8.5020 | 9.9902 | 8.4226 | 12.4219 | 3.0000 / 3.0000 |

A hitch changes the command stream and the sample count. Compare methods within each schedule.
For the given stream the half-life method cuts peak error but takes 1.1 seconds after the last command
to settle. Results depend on the chosen curve, speed, half-life and scale.

## Candidate behavior and Blueprint sketch

Keep one run while the input is live. Reject nonfinite targets, negative or nonfinite elapsed time and
nonpositive or nonfinite half-life before changing state. Zero elapsed time does nothing. A new sample
changes the goal and preserves the committed output. While tracking, crossing the snap threshold emits
no completion. After the final command, snap to the exact goal at distance <= 0.01 on an advancing frame,
record completion once, ignore subsequent ticks and reject new goals on that run. A fresh run must be
explicit. The experiment checks invalid inputs, same-time positions, terminal counts and post-settlement
reuse. It does not model target loss, cancellation or manager teardown.

For a private Blueprint prototype, cache Current, Goal, Tracking and Settled on one widget. On each health
sample, update Goal only. On Tick, validate Delta Seconds and Half Life, compute the weight above with
Power, then use Lerp (Float) or Lerp (Vector2D). Cache the output and set the progress or render translation
once. On the final sample clear Tracking. On the first advancing frame inside the threshold after that,
commit the exact endpoint instead, set Settled before notifying observers and stop updating. Disable any
other writer of that property for the experiment. These steps describe a proposed graph with standard
nodes. This experiment adds no Blueprint node and changes no tween behavior.
