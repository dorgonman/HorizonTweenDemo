#!/usr/bin/env python3
"""HT-ISS-0006. Candidate clock semantics, deliberately independent of Unreal."""

from dataclasses import dataclass, field


def check_time(ticks):
    if type(ticks) is not int or ticks < 0:
        raise ValueError("Time must be a nonnegative integer in 1/120 second units")


@dataclass
class Run:
    source: str
    duration: int = 60
    loops: int = 3
    step: int = 1
    cursor: int = field(default=0, init=False)
    pending: int = field(default=0, init=False)
    paused: bool = field(default=False, init=False)
    dispatching: bool = field(default=False, init=False)
    terminal: str = field(default="", init=False)
    trace: list = field(default_factory=list, init=False)

    def __post_init__(self):
        if self.source not in ("world", "real", "manual"):
            raise ValueError("Exactly one source is required")
        for count in (self.duration, self.loops, self.step):
            check_time(count)
            if not count:
                raise ValueError("Zero duration, loops or step")
        if self.loops > 64 or self.duration % self.step:
            raise ValueError("Use 1..64 loops and a step dividing the duration")

    @property
    def end(self):
        return self.duration * self.loops

    def seek(self, ticks):
        """Sample only. Scrubbing never mutates the clock or emits callbacks."""
        check_time(ticks)
        if ticks >= self.end:
            return 1.0
        return (ticks % self.duration) / self.duration

    def teardown(self):
        if not self.terminal:
            self.pending = 0
            self.terminal = "removed"
            self.trace.append((self.cursor, self.terminal))

    def advance(self, source, ticks, callback=None):
        check_time(ticks)
        if source != self.source or self.dispatching:
            raise ValueError("Wrong source or recursive advance")
        if self.paused or self.terminal or not ticks:
            return
        steps, self.pending = divmod(self.pending + ticks, self.step)
        stop = min(self.cursor + steps * self.step, self.end)
        first = self.cursor // self.duration + 1
        self.dispatching = True
        try:
            for iteration in range(first, stop // self.duration + 1):
                self.cursor = iteration * self.duration
                if self.cursor == self.end:
                    self.terminal = "finished"
                    self.pending = 0
                self.trace.append((self.cursor, self.terminal or "loop"))
                if callback:
                    callback(self)
                if self.terminal or self.paused:
                    self.pending = 0
                    return
            self.cursor = stop
        finally:
            self.dispatching = False


def reject(fn, *args):
    try:
        fn(*args)
    except ValueError:
        return
    raise AssertionError("Invalid input accepted")


def compare_partitions():
    schedules = ([4] * 15, [2] * 30, [1] * 60, [1, 7, 11, 41], [60])
    checks = 0
    for source in ("world", "real", "manual"):
        for step in (1, 5):
            for parts in schedules:
                run = Run(source, step=step)
                for cycle in range(3):
                    for dt in parts:
                        run.advance(source, dt)
                    end = cycle == 2
                    assert run.cursor == (cycle + 1) * 60 and run.pending == 0
                    assert abs(run.seek(run.cursor) - float(end)) <= 1e-12
                    assert run.trace == [(i * 60, "finished" if i == 3 else "loop")
                                         for i in range(1, cycle + 2)]
                    checks += 1
                run.advance(source, 120)
                assert len(run.trace) == 3
    print(f"PASS {checks} boundary observations: 3 sources x 2 steps x 5 schedules x 3 loops")


def main():
    if not __debug__:
        raise SystemExit("Run without -O to enable assertions")
    compare_partitions()
    run = Run("manual", step=5)
    run.advance("manual", 7)
    assert (run.cursor, run.pending) == (5, 2)
    run.paused = True
    run.advance("manual", 120)
    run.paused = False
    run.advance("manual", 3)
    assert (run.cursor, run.pending) == (10, 0)
    run.advance("manual", 117)
    assert (run.cursor, run.pending) == (125, 2)
    assert run.trace == [(60, "loop"), (120, "loop")]
    assert abs(run.seek(run.cursor) - 5 / 60) <= 1e-12
    state = run.cursor, run.pending, run.trace.copy()
    assert [run.seek(t) for t in (165, 30, 60, 800)] == [0.75, 0.5, 0.0, 1.0]
    assert (run.cursor, run.pending, run.trace) == state
    print("PASS fixed remainder, pause, multi-loop jump and silent forward/backward seek", state)

    world, real, manual = (Run(s) for s in ("world", "real", "manual"))
    # One paused interval, then a half-speed interval. World deltas are already scaled.
    for game, wall in ((0, 24), (12, 24)):
        world.advance("world", game)
        real.advance("real", wall)
    assert (world.cursor, real.cursor, manual.cursor) == (12, 48, 0)
    reject(manual.advance, "world", 1)
    for bad in (-1, 1.5, float("nan"), float("inf"), -float("inf")):
        reject(manual.advance, "manual", bad)
        reject(manual.seek, bad)
    for duration, loops, step in ((0, 1, 1), (60, 0, 1), (60, 65, 1), (60, 1, 7)):
        reject(Run, "manual", duration, loops, step)
    assert not manual.trace and manual.cursor == 0
    print("PASS clock isolation, world pause, dilation and rejected values")

    def interrupt(active):
        reject(active.advance, active.source, 60)
        active.teardown()

    manual.advance("manual", 500, interrupt)
    manual.teardown()
    manual.advance("manual", 60)
    assert manual.trace == [(60, "loop"), (60, "removed")] and manual.cursor == 60
    print("PASS callback reentry and teardown", manual.trace)
    run = Run("manual", step=5)
    run.advance("manual", 179, lambda active: setattr(active, "paused", True))
    assert (run.cursor, run.pending, run.trace) == (60, 0, [(60, "loop")])
    run.paused = False
    run.advance("manual", 120)
    assert run.trace == [(60, "loop"), (120, "loop"), (180, "finished")]
    print("PASS callback pause discards unconsumed delta and resumes at next boundary")
    run = Run("manual", loops=64)
    run.advance("manual", 10**9)
    run.teardown()
    assert len(run.trace) == 64 and run.trace[-1] == (3840, "finished")
    print("PASS bounded crossings and terminal precedence")


if __name__ == "__main__":
    main()
