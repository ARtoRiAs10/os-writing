# OWASP checklist — OS From Scratch (bare-metal kernel)

Checked 2026-12-14. This is reference/learning kernel code, not a product
security boundary; items are framed accordingly.

## A01 Broken Access Control — N/A (single-user bare metal; no accounts/IPC surface beyond the demo scheduler)
## A02 Cryptographic Failures — N/A (no crypto/secrets in repo ✅)
## A03 Injection — ✅ N/A mostly: no shell/eval/network parsing of external input; keyboard input is echoed to VGA only. Disk-image parsing (SFS/ATA) is the untrusted-input surface → bounds-checked reads, recommend fuzzing (⚠️ tracked).
## A04 Insecure Design
| Memory safety in kernel C | ⚠️ | `-Werror` clean, checked-length util/fs paths; no ASan in kernel (host tests cover util/fs logic on host) |
| Integer UB (INT_MIN negation) | ✅ fixed | unsigned-magnitude conversion + host regression test |
## A05 Security Misconfiguration
| Build correctness | ✅ | `-ffreestanding -fno-pie -fno-pic`, explicit `_start`, self-contained boot includes |
## A06 Vulnerable Components — ✅ no third-party runtime deps (toolchain only, Dependabot for Python/CI/test deps)
## A07 Auth Failures — N/A
## A08 Integrity Failures
| Silent corruption from short reads | ✅ | Host-tested fs paths; kernel ATA layer assumes attached disk (demo scope) |
## A09 Logging/Monitoring — N/A (VGA console output only)
## A10 SSRF — N/A (no network stack in final-os beyond boot-sector experiments in ch01-style demos)
