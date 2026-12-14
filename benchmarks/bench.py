"""Build-time benchmarks per chapter (repeat-timed make clean && make).

    python3 benchmarks/bench.py --json benchmarks/after.json
Before-state facts are in benchmarks/before.json (recorded pre-upgrade).
"""

from __future__ import annotations

import argparse
import json
import os
import statistics
import subprocess
import time

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CHAPTERS = [
    "ch02-boot-process",
    "ch03-boot-sector",
    "ch04-protected-mode",
    "ch05-kernel",
    "ch06-drivers",
    "ch07-processes",
    "final-os",
]


def _timed_ms(fn, repeat):
    samples = []
    for _ in range(repeat):
        t0 = time.perf_counter()
        fn()
        samples.append((time.perf_counter() - t0) * 1000)
    return round(statistics.mean(samples), 2)


def main() -> int:
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--repeat", type=int, default=3)
    ap.add_argument("--json", default=None)
    args = ap.parse_args()
    out: dict = {"builds_ms": {}}
    for ch in CHAPTERS:
        d = os.path.join(ROOT, "os-from-scratch", ch)

        def build(d=d):
            subprocess.run(["/usr/bin/make", "clean"], cwd=d, capture_output=True)  # noqa: S607
            r = subprocess.run(["/usr/bin/make"], cwd=d, capture_output=True, timeout=300)  # noqa: S607
            assert r.returncode == 0, r.stderr.decode()[-400:]

        out["builds_ms"][ch] = _timed_ms(build, args.repeat)
    out["build_total_1pass_ms"] = round(sum(out["builds_ms"].values()), 2)
    print(json.dumps(out, indent=2))
    if args.json:
        with open(args.json, "w", encoding="utf-8") as f:
            json.dump(out, f, indent=2)
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
