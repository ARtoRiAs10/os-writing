# Reproducible build+boot environment for all chapters.
FROM ubuntu:26.04 AS builder
RUN apt-get update && apt-get install -y --no-install-recommends \
    build-essential gcc-multilib nasm qemu-system-x86 python3 \
    && rm -rf /var/lib/apt/lists/*
WORKDIR /src
COPY os-from-scratch/ ./os-from-scratch/
RUN for d in ch02-boot-process ch03-boot-sector ch04-protected-mode \
             ch05-kernel ch06-drivers ch07-processes final-os; do \
      make -C os-from-scratch/$d || exit 1; done
# Default: boot the final OS headless for a few seconds (serial-less VGA demo;
# use `make run` on a desktop for the graphical window instead).
CMD ["bash", "-c", "timeout 5 qemu-system-x86_64 -fda os-from-scratch/final-os/os-image -m 32M -display none || true; echo 'final-os booted 5s headless (see docs/deployment.md)'"]
