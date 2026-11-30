#!/usr/bin/env python3
"""Summarises what tools/guest/probes/readback_bench.cmd wrote: for each mode
(`every`: every captured frame read back and checked, `none`: no read-back),
the presents per second of the captured window after its first second, and
whether every checked frame held the window's content.

    tools/readback_bench.py readback-bench-before.txt readback-bench-after.txt

The first second of each run is left out of the mean: it includes the swap
chain's and the capture's start. A file whose checked frames did not all hold
their content makes the exit status 1.
"""
import argparse
import re
import statistics
import sys

RUN_LINE = re.compile(r"^==== (\w+)(?: (\d+))?\s*$")
SECOND_LINE = re.compile(r"^second (\d+) painted (\d+) captured (\d+)\s*$")
PIXELS_LINE = re.compile(r"^pixels checked (\d+) held (\d+)\s*$")


class BenchRun:
    def __init__(self, mode):
        self.mode = mode
        self.painted = {}
        self.checked = 0
        self.held = 0

    def steady(self):
        later = [painted for second, painted in self.painted.items() if second > 1]
        return statistics.mean(later) if later else None


class BenchFile:
    def __init__(self, path):
        self.path = path
        self.runs = []

    def read(self, text):
        current = None
        for number, line in enumerate(text.splitlines(), 1):
            stripped = line.strip()
            if not stripped:
                continue
            run = RUN_LINE.match(stripped)
            if run is not None:
                current = None if run.group(1) == "end" else BenchRun(run.group(1))
                if current is not None:
                    self.runs.append(current)
                continue
            if current is None:
                raise ValueError(f"{self.path}:{number}: {stripped!r} is outside a run")
            second = SECOND_LINE.match(stripped)
            pixels = PIXELS_LINE.match(stripped)
            if second is not None:
                current.painted[int(second.group(1))] = int(second.group(2))
            elif pixels is not None:
                current.checked += int(pixels.group(1))
                current.held += int(pixels.group(2))
            else:
                raise ValueError(f"{self.path}:{number}: {stripped!r} is not a line the bench writes")
        return self

    def modes(self):
        return sorted({run.mode for run in self.runs})

    def lines(self):
        out = [str(self.path)]
        for mode in self.modes():
            runs = [run for run in self.runs if run.mode == mode]
            steady = [run.steady() for run in runs if run.steady() is not None]
            checked = sum(run.checked for run in runs)
            held = sum(run.held for run in runs)
            summary = (f"  {mode:6s} runs {len(runs)}  presents/s after the first second: "
                       f"mean {statistics.mean(steady):6.1f}  min {min(steady):6.1f}" if steady
                       else f"  {mode:6s} runs {len(runs)}  no second after the first")
            out.append(f"{summary}  frames checked {checked} held {held}")
        return out

    def holds(self):
        return all(run.held == run.checked for run in self.runs)


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument("files", nargs="+")
    args = parser.parse_args(argv)
    held = True
    for path in args.files:
        with open(path, encoding="utf-8", errors="replace") as handle:
            bench = BenchFile(path).read(handle.read())
        print("\n".join(bench.lines()))
        held = held and bench.holds()
    if not held:
        print("some checked frames did not hold the window's content")
    return 0 if held else 1


if __name__ == "__main__":
    sys.exit(main())
