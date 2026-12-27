#!/usr/bin/env python3
"""HT-ISS-0005. Offline Float and RenderTranslation tracking experiment."""

import csv
import math
import sys
from dataclasses import dataclass

HZ = 120
HALF_LIFE = 0.1
SNAP = 0.01
TOLERANCE = 1e-9
MODES = ("restart", "speed", "half_life")


def weight(dt, half_life):
    if not math.isfinite(dt) or dt < 0 or not math.isfinite(half_life) or half_life <= 0:
        raise ValueError("Expected finite dt >= 0 and half-life > 0")
    return -math.expm1(-math.log(2) * dt / half_life)


@dataclass
class Tracker:
    mode: str
    value: tuple
    terminal: int = 0
    elapsed: float = 0

    def aim(self, goal):
        if self.terminal or len(goal) != len(self.value) or not all(map(math.isfinite, goal)):
            raise ValueError("Invalid destination or settled run")
        self.start = self.value
        self.goal = goal
        self.elapsed = 0

    def advance(self, dt, final=False):
        alpha = weight(dt, HALF_LIFE)
        if self.terminal or dt == 0:
            return
        self.elapsed += dt
        base = self.value
        if self.mode == "restart":
            base = self.start
            alpha = min(1, self.elapsed / 0.5) ** 2  # QuadIn, restarted on each sample
        elif self.mode == "speed":
            distance = math.dist(base, self.goal)
            alpha = min(1, 80 * dt / distance) if distance else 1
        self.value = tuple(x + (y - x) * alpha for x, y in zip(base, self.goal))
        if final and math.dist(self.value, self.goal) <= SNAP:
            self.value = self.goal
            self.terminal += 1


def target(index, widget):
    # Ten outward commands, ten returning commands, then hold zero.
    distance = 10 * min(index + 1, 19 - index)
    return (0.6 * distance, -0.8 * distance) if widget else (distance,)


def simulate(mode, widget, fps, hitch):
    tracker = Tracker(mode, (0.0, 0.0) if widget else (0.0,))
    tracker.aim(target(0, widget))
    samples = {}
    settled = None
    previous = 0
    for tick in range(HZ // fps, 4 * HZ + 1, HZ // fps):
        if hitch and 48 < tick < 72:
            continue  # No frame at 500 ms. Hold the old goal and consume the latest at 600 ms.
        tracker.advance((tick - previous) / HZ, final=previous >= 228)
        previous = tick
        if tracker.terminal and settled is None:
            settled = tick
        if tick % 12 == 0:
            samples[tick] = (tracker.value, math.dist(tracker.value, tracker.goal), tracker.terminal)
            if tick < 240:
                committed = tracker.value
                tracker.aim(target(tick // 12, widget))
                assert tracker.value == committed, "Destination change caused a jump"
    assert tracker.value == target(19, widget) and tracker.terminal == 1
    try:
        tracker.aim(target(0, widget))
    except ValueError:
        pass
    else:
        raise AssertionError("Settled run was reused")
    return samples, settled


def check_inputs():
    for dt, half in ((-1, 1), (float("inf"), 1), (float("nan"), 1), (1, 0),
                     (1, -1), (1, float("inf")), (1, float("nan"))):
        try:
            weight(dt, half)
        except ValueError:
            continue
        raise AssertionError((dt, half))
    for widget in (False, True):
        t = Tracker("half_life", (0, 0) if widget else (0,))
        t.aim(target(9, widget))
        t.advance(0)
        assert math.dist(t.value, t.goal) == 100
        t.advance(HALF_LIFE)
        assert abs(math.dist(t.value, t.goal) - 50) < TOLERANCE
        for bad in (float("nan"), float("inf")):
            try:
                t.aim((bad,) * len(t.value))
            except ValueError:
                continue
            raise AssertionError("Nonfinite goal accepted")


def main():
    if not __debug__:
        raise SystemExit("Run without -O to keep assertions enabled")
    check_inputs()
    writer = csv.writer(sys.stdout, lineterminator="\n")
    writer.writerow(("target", "mode", "hitch", "fps", "time_s", "x", "y", "lag", "terminal"))
    for widget in (False, True):
        for mode in MODES:
            for hitch in (False, True):
                reference = None
                for fps in (30, 60, 120):
                    samples, settled = simulate(mode, widget, fps, hitch)
                    if reference is None:
                        reference = samples
                    assert samples.keys() == reference.keys()
                    for tick, (value, lag, terminal) in samples.items():
                        assert math.dist(value, reference[tick][0]) <= TOLERANCE
                        assert terminal == reference[tick][2]
                        writer.writerow(("widget" if widget else "float", mode, int(hitch), fps,
                                         f"{tick/HZ:.1f}", f"{value[0]:.8f}",
                                         f"{value[-1]:.8f}" if widget else "", f"{lag:.8f}", terminal))
                    if fps == 60 and not widget:
                        lags = [row[1] for tick, row in samples.items() if tick <= 240]
                        print(f"{mode:10} hitch={int(hitch)} mean={sum(lags)/len(lags):.4f} "
                              f"peak={max(lags):.4f} settle={settled/HZ:.4f}s", file=sys.stderr)
    print("PASS 36 traces, static half-error, matched times, input rejection and single settlement",
          file=sys.stderr)


if __name__ == "__main__":
    main()
