# OS From Scratch 📟

Learning to write an operating system from scratch — chapter by chapter:
boot sector → BIOS printing & disk loading → protected mode/GDT → a C kernel
→ drivers (screen, keyboard, timer, ATA disk) + a simple filesystem →
processes & context switching → the integrated **final-os**.

> Production-grade upgraded (branch `production-grade-upgrade`): **every
> chapter now builds clean from a fresh clone** (ch05–07 previously failed
> on cross-chapter include paths), kernels link correctly with a real
> `_start` entry and `-fno-pie`, `-Werror` everywhere, host-side C unit
> tests, and automated QEMU boot smoke tests. License: **GNU GPL-3.0-or-later**.

## Build & run

```bash
sudo apt install -y nasm gcc-multilib qemu-system-x86   # toolchain
make build          # all 7 stages, -Werror clean (~1 s total)
make test           # host unit tests + headless QEMU boot smokes (pytest)
make boot-final     # boot final-os in QEMU (graphical window)
# or per chapter:  make -C os-from-scratch/ch05-kernel run
```

## Chapters

| Stage | What you learn |
|---|---|
| ch02 Boot process | BIOS boot sector, magic signature, hex printing |
| ch03 Boot sector | String printing, disk loading via BIOS interrupts |
| ch04 Protected mode | GDT, switching CPU to 32-bit protected mode |
| ch05 Kernel | Boot sector + freestanding C kernel, linker script basics |
| ch06 Drivers | VGA text screen, keyboard, PIT timer, ATA disk, SFS filesystem |
| ch07 Processes | Process table, round-robin scheduling, context switching |
| final-os | Everything integrated: drivers + SFS + scheduler + shell-ish kernel |

## Tests & benchmarks

- `make test` — host-compiled C unit tests (`util` string/number ops incl.
  `INT_MIN`; SFS filesystem against a RAM-disk mock: format/mount/create/
  write/read/delete), QEMU boot smokes (headless screendump asserts rendered
  text), and BDD boot scenarios (`tests/os_boot.feature`).
- `python3 benchmarks/bench.py` — per-chapter build timings.
  Before: **4/7 stages built** (ch05–07 broken includes) → After: **7/7 clean**.

## What improved (X improved Y by doing Z)

| X (before) | Improved Y (after) | By doing Z |
|---|---|---|
| ch05/ch06/ch07 didn't build from a fresh clone (`../../ch03…` includes) | Every chapter self-contained & building | Copying the boot includes into each chapter (`boot/include/`, `-i boot/`) — the layout final-os already used |
| `ld: cannot find entry symbol _start` (entry by -Ttext luck) | Explicit `_start` export in every kernel entry stub | Adding `[global _start]` + label in all `kernel_entry.asm` |
| Freestanding links broke under Ubuntu gcc PIE defaults (`_GLOBAL_OFFSET_TABLE_` undefined) | Correct flat-binary kernels | `-fno-pie -fno-pic` in all kernel CFLAGS |
| `int_to_str(INT_MIN)` was UB | Correct `"-2147483648"` (host-tested) | Unsigned-magnitude conversion in `util.c` |
| No verification a kernel actually boots | Headless QEMU screendump asserts rendered text (ch03 hello + ch05 kernel) | Monitor-socket screendump + PPM pixel/size analysis in pytest/BDD |
| `print_string` clobbered its own pointer (BH=0 zeroed BX high byte) — real-mode text printed garbage | All real-mode prints correct (`Hello, OS World!` verified on screen) | Rewriting the routine to use SI/lodsb as the pointer in every copy |
| final-os kernel silently truncated by 31-sector load | Sector-at-a-time loader + per-kernel sector counts (final-os now faults later, in init — tracked) | Geometry-walking disk_load loop; counts sized to each kernel (final 53) |
| No host-side tests for kernel logic | `util` + SFS filesystem unit-tested on the host with mocked ATA/screen | `tests/host/` C suites compiled and run by pytest |

## Playground (free)

`streamlit_app.py` (repo root) is a chapter explorer with **real QEMU boot
screenshots** (ch03 hello-string, ch05 C kernel). Deploy free on
Streamlit Community Cloud: main file `streamlit_app.py`, root
`requirements.txt` provides Streamlit. final-os has no screenshot — it
currently faults in early init (see AUDIT) and none was faked.

## Deployment

There's no server to deploy — this is bootable disk images. Reproducible
build/boot environment is provided as a Docker image (`docker build .`),
and CI builds every chapter + boots smokes on each PR. A free
**Streamlit playground** (chapter explorer + real QEMU boot screenshots)
is configured for Streamlit Community Cloud at the repo root — see
[docs/deployment.md](docs/deployment.md).

## Security (OWASP)

Checklist: [docs/owasp-checklist.md](docs/owasp-checklist.md). Kernel code
runs bare-metal (this *is* the trusted computing base — the relevant
hardening is build correctness: `-Werror`, fortify-friendly flags where
applicable, no silent UB in utility code). Reporting: [SECURITY.md](SECURITY.md).

## Docs
[AUDIT.md](AUDIT.md) · [BENCHMARKS.md](BENCHMARKS.md) · [docs/deployment.md](docs/deployment.md) · [docs/owasp-checklist.md](docs/owasp-checklist.md) · [CONTRIBUTING.md](CONTRIBUTING.md) · [SECURITY.md](SECURITY.md) · [CHANGELOG.md](CHANGELOG.md) · per-chapter `INSTRUCTIONS.md`

License: GNU GPL-3.0-or-later (see [LICENSE](LICENSE)).
