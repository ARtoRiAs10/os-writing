# Changelog

## [1.0.0] — production-grade upgrade (branch `production-grade-upgrade`)
### Changed (breaking)
- **License: Apache-2.0 → GNU GPL-3.0-or-later.**
- ch05/ch06/ch07 boot sectors are now self-contained (`boot/include/*.asm`, `-i boot/`); the old `../../ch03…` cross-chapter includes (which broke fresh-clone builds) are gone.
### Fixed
- Kernel entry stubs export a real `_start`; kernels link with `-fno-pie -fno-pic` (no GOT relocations in flat binaries).
- `int_to_str(INT_MIN)` UB; `util.h` NULL-macro portability guard.
- ch07 implicit declarations; ATA unused-identity warning. All kernel C builds `-Werror` clean.
### Added
- Root `Makefile` (build/test/boot-final), host C unit tests (util + SFS with mocked hardware), QEMU headless boot smoke tests + BDD scenarios, CI (toolchain + build + boot), build-env Dockerfile, benchmarks.
