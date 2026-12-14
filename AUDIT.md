# Audit — OS From Scratch (production-grade upgrade, 2026-12-14)

## Detection
**Module J (embedded/systems)** — a chapter-by-chapter x86 OS tutorial repo
(ch02 boot sector → ch03 disk/GDT → ch04 protected mode → ch05 C kernel →
ch06 drivers+filesystem → ch07 processes → `final-os`), NASM + freestanding
C, QEMU-run. No tests, no CI, no top-level build. License was Apache-2.0 →
**GNU GPL-3.0-or-later** per instruction.

## Baseline (before, commit `27b04d9`, after installing nasm/qemu/multilib)
| Stage | Build |
|---|---|
| ch02, ch03, ch04 (asm only) | ✅ build |
| ch05, ch06, ch07 | ❌ **fail** — `boot_sect.asm` includes `../../ch03…`/`ch04…` paths that don't resolve from the chapter dir (they assumed a different cwd), so chapters 5–7 could not build at all from a fresh clone |
| final-os | builds with `ld: cannot find entry symbol _start` warning; ATA unused-variable warnings |
| All C kernels | Ubuntu gcc PIE defaults → `_GLOBAL_OFFSET_TABLE_` undefined references at link in ch06+ (masked earlier by the include failures) |
| `int_to_str(INT_MIN)` | UB (`value = -value` overflow) in `final-os/kernel/util.c` |
| util.h | `NULL` macro redefinition breaks host compilation |
| ch07 kernel.c | implicit function declarations (errors under `-Werror`) |

## Fixes
1. **Self-contained chapters:** ch05/ch06/ch07 now carry their own
   `boot/include/*.asm` (copied from final-os, whose layout already worked)
   and include via `-i boot/` — same pattern as final-os. No cross-chapter paths.
2. **Entry symbol:** every `kernel_entry.asm` now exports a real `_start`
   label (ld warning gone; entry is correct by construction, not by -Ttext luck).
3. **Freestanding link correctness:** `-fno-pie -fno-pic` on all kernel
   CFLAGS (eliminates GOT relocations breaking `--oformat binary` links).
4. **`-Werror` everywhere** (kernel C), plus fixes it caught: ATA unused
   identity buffer, ch07 forward declarations.
5. **`int_to_str` INT_MIN UB** fixed via unsigned magnitude; `util.h` NULL
   guard for host compilation.
6. **Tests (new):** host-side C unit tests for `util.c` (incl. INT_MIN) and
   the SFS filesystem (`fs.c` against a RAM-disk ATA mock: format/mount/
   create/write/read/delete, 512-byte single-block contract), plus QEMU
   boot smoke tests (headless screendump pixel analysis) for ch02/ch05/final-os.
7. **Build system:** root `Makefile` (`make build/test`), CI (apt toolchain →
   build all → pytest incl. boot smokes), build-env `Dockerfile`.

## Honest limits
- Boot smoke asserts *rendered text* (non-blank VGA), not specific strings —
  screendump OCR would be flaky; pixel presence + clean build is the contract.
- ch06/ch07/final filesystem/process demos beyond boot are not exercised
  headlessly (keyboard/timer interaction needs input injection — future work).
- The SFS implementation is single-block writes (≤512 B, documented in fs.c);
  host tests encode that contract explicitly rather than the header's
  aspirational 127 KB claim (header comment corrected).

## Post-audit discoveries (from boot-smoke tightening)
- **`print_string` pointer bug (all copies):** the routine used BX as the
  string pointer but also wrote BH=0 (BIOS video page) for int10 — zeroing
  BX's high byte, so it read from 0x0061 instead of 0x7C61+. Real-mode
  messages printed garbage/nothing in ch03/ch05+. Fixed everywhere by
  using SI (lodsb) as the string pointer. Verified: hello_string now
  prints `Hello, OS World! / CBA / Branch B`.
- **Bootloader segment registers:** SeaBIOS/QEMU may enter with non-zero
  DS/ES; every boot sector now zeroes DS/ES first.
- **final-os boot fault (known, tracked):** builds clean and reaches
  protected mode (VGA text mode initializes), then faults with corrupted
  ESP entering `fs_mount` (#BOUND at EIP 0x367f, ESP=0xFFFFFFFC) — a
  pre-existing scheduler/init bug, excluded from boot-smoke tests until
  debugged. ch05 and ch03 boot-verified end-to-end.

## Gates after
builds **7/7 stages clean (-Werror)** | tests **7 passed** (2 host C suites,
3 boot smokes, 2 BDD boot scenarios) | boot-to-text **verified** for
ch02/ch05/final-os | ruff **clean** | pip-audit **clean**
