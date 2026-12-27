# Blueprint channels for HorizonTween 5.9.1

Use a float channel to animate a progress bar. Use a widget translation channel
to slide a panel and reverse it in flight. Both examples run on the game thread.

**Compatibility.** Plugin `VersionName` is **5.9.1**. Its `EngineVersion` is
**5.9.0**. The [Win64 installer](../README.md) uses Demo package **5.9.1.457**
for UE 5.9 build **61469031**. These numbers identify different artifacts.
See the [release record](releases/5.9.1.md). The [4.17.0 Doxygen archive](../doc/doxygen/html/index.html)
predates channels.

This guide follows Demo `2f02b4b`, plugin `3cf2dcb` and runtime `2e9bb88`.
The node names below use the C++ spellings. Blueprint inserts spaces in their
display names. The traces are expected results for a fresh graph. A clean
Editor graph run and the HT-TSK-0012 playable example are still pending.

## Prepare the widget

1. Install into a clean copy. If the Editor cannot find the plugin, close it,
   match the package and engine build above and run the installer again.
   Verify both DLLs listed in the README and check the plugin is enabled.
   A binary from a different engine build can fail to load. If the channel
   nodes are missing when dragging from Manager, check the plugin version
   and the actual loaded module. A successful launch only proves it loaded.
2. In a new Widget Blueprint add a **Progress Bar** named `Meter`, a **Border**
   named `Panel` and two buttons for reverse and replace. Mark the two targets
   as variables. Leave Panel's render translation at `(0, 0)`.
3. In the Level Blueprint, connect Begin Play → Create Widget (your class,
   owning player set to the local player controller) → Add to Viewport.
4. In the widget's Construct event, save one valid `GetDefaultTweenSystem`
   result as `Manager`. Guard against duplicate setup on Construct. Make a
   `HorizonTweenChannelTransition` with Duration **3** seconds, Lerp Mode
   **Lerp** and an empty extra parameter list. Set Initial Delay Seconds to **0**.

A slot belongs to one manager and is keyed by **target object and channel name**.
A second name can still write the same property. Give each property one writer.
After each call, switch on `Result`. Only store a returned event on `Accepted`.
Save the typed event reference and its `GetLifecycleId` value (Integer64)
together for each example. Different event objects can have the same ID.

## Wire the two examples

| From Manager | Inputs in pin order | Output on success |
| --- | --- | --- |
| `CreateFloatChannel` | Meter as Target Identity, `Fill`, 0, 1, transition, 0 | Float event |
| `CreateWidgetTranslationChannel` | Panel as Target, `Slide`, (240, 0), transition, 0 | Widget translation event |
| `RetargetFloatChannel` | Float event, saved ID, 0.25, transition | Same event and ID |
| `RetargetWidgetTranslationChannel` | Widget event, saved ID, (0, 0), transition | Same event and ID |
| `ReplaceFloatChannel` | Expected float event, saved ID, 0.75, transition | New float event |
| `ReplaceWidgetTranslationChannel` | Expected widget event, saved ID, (120, 0), transition | New widget event |

Create both channels in Construct. The manager schedules playback. Bind
`OnChannelEnded` on each returned event immediately. In each terminal handler
print **Event, Lifecycle Id, Outcome, Last Committed Value**. Use the supplied
callback ID and value. Clear a saved pair only if both Event and ID still match.

**Float.** Bind `OnTweenUpdate` on the float event. Compare the incoming event
with the stored float event. On a match, read `GetLastCommittedValue` from the
typed float event and call Set Percent on Meter. The channel supplies the
number and the graph selects the property.

**Widget.** The widget event reads the current render translation at creation
and writes it directly. Leave Panel's canvas slot and render translation alone
while testing. Its committed value is a Vector2D.

## Interrupt during playback

Use a fresh Play in Editor session for each row. Click while Panel is moving.
Use the matching two retarget nodes for Reverse and the two replace nodes for
Replace. Check each result independently. For the stale-call test, save a
copy of the original pair before replacing it.

| Action | Expected trace and endpoint |
| --- | --- |
| Let both run | One `Completed` each. Meter reaches 1 and Panel reaches (240, 0). |
| Reverse | Each segment starts from its last committed value. No terminal callback for the interruption. Each original pair completes once at 0.25 or (0, 0). |
| Replace | Each active old event reports `Replaced` at its committed value. Bind the new events and save their IDs. They complete at 0.75 and (120, 0). |
| Reuse the old pair after replacement | Expect `NotCurrent` on retarget while the replacement continues. |

Replacement can notify the old listener **inside the call**. Keep its handler
limited to recording the result and clearing a matching pair. Store and bind
the new output after the call returns. A replay of a finished event while it
still owns the slot advances its ID. Refresh the saved pair before reuse.

## Diagnose a rejected call

| Result | What to check |
| --- | --- |
| `InvalidManager`, `InvalidTarget` | Use a live manager and target in the same world. Stop requests during teardown. |
| `InvalidChannel` | Supply a name other than None. |
| `InvalidValue`, `InvalidTransition`, `UnsupportedEasing` | Use finite inputs. Retry with the three-second linear transition, no extra parameters and zero delay. |
| `Occupied`, `TypeConflict` | The slot already has the same or another event type. Use its typed pair or choose the correct target and name. |
| `NotCurrent`, `Terminal` | Check manager, event and saved ID. Discard stale commands and allow a finishing event to retire. |

## End a channel and release the widget

On Destruct, block new requests. If Manager and the example targets are valid,
call `RemoveTweenEventByObject` for Meter and Panel separately. This affects
other tweens on those targets too. Use it only on targets dedicated to this
widget. Unbind this widget's listeners, clear references and reset the setup
guard. `Stop` resets and pauses a channel. It does not release the slot.

| `OnChannelEnded` outcome | Meaning |
| --- | --- |
| `Completed` | Normal completion at the goal. |
| `Replaced` | A new event took the active slot. |
| `Removed` | The active channel was explicitly removed. |
| `ForcedFinished` | `Finish` was requested. Tween To End selects the goal instead of the current value. |
| `TargetLost` | The manager detected that the target was no longer usable. |
| `ManagerEnded` | Manager teardown retired the channel. |
| `InvalidOutput` | The runtime rejected unsafe output or an unsupported change to playback settings. Check ranges and use the channel nodes to change goals. |

For a reproducible run, save the graph and record the engine build, all three
Git revisions, call results, event and ID pairs, terminal values and the final
Meter percentage and Panel render translation. Keep packaged results separate.
