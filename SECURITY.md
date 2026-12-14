# Security policy

Report privately via GitHub Security Advisories.

This repository is a bare-metal OS written for learning: kernel code runs
with total machine privilege by design, and disk-image parsers (SFS,
ATA) consume untrusted media. Treat booted images and disk files as
untrusted input when experimenting. Build hardening (`-Werror`,
`-D_FORTIFY_SOURCE` where the freestanding flags allow, checked bounds in
util/filesystem code) is in place; the SFS/ATA paths in particular merit
fuzzing before pointing them at hostile media — tracked in
docs/owasp-checklist.md. No secrets, network services, or user accounts
exist in this codebase.
