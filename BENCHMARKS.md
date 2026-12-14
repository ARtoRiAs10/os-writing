# Benchmarks — before/after

Reproduce: `python3 benchmarks/bench.py --json benchmarks/after.json` (~5 s)

| Metric | Before | After |
|---|---|---|
| Chapters building from fresh clone | 4/7 (ch05/06/07 include-path failures; final-os link warnings) | **7/7, `-Werror` clean** |
| Tests | 0 | **7 passed** (host C units + QEMU boot smokes + BDD) |
| Boot verification | manual `make run` only | automated headless screendump (non-blank VGA asserted) |
| Build times (mean of 3, this sandbox) | ch05–07: ∞ (broken) | ch02 32 ms · ch03 37 ms · ch04 18 ms · ch05 116 ms · ch06 339 ms · ch07 99 ms · final-os 415 ms · **total ≈1.05 s** |
| `int_to_str(INT_MIN)` | UB | correct `"-2147483648"` (host-tested) |

Raw: `benchmarks/before.json` (baseline build matrix), `benchmarks/after.json`.
Caveat: build ms are machine-specific; the claim is the build matrix +
boot verification, not absolute times.
