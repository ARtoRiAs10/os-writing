# Contributing

```bash
sudo apt install -y nasm gcc-multilib qemu-system-x86
make build    # every chapter, -Werror clean
make test     # host C unit tests + QEMU boot smokes (pytest)
```

Rules: chapters stay self-contained (no cross-chapter includes — copy the
boot includes like final-os does); kernel C compiles `-Wall -Wextra -Werror
-fno-pie -fno-pic -ffreestanding`; new kernel logic that can run on the host
gets a host unit test under `tests/host/`; verify boot changes with the
screendump smoke tests, not just a successful link.
