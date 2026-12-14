# Deployment — OS From Scratch

There is no server to deploy: the artifacts are **bootable disk images**.

## Build (native)
```bash
sudo apt install -y nasm gcc-multilib qemu-system-x86
make build    # all 7 stages -> os-image per chapter
make -C os-from-scratch/final-os run   # graphical QEMU window
```

## Build (Docker, reproducible)
```bash
docker build -t os-writing-build .
docker run --rm os-writing-build    # builds all, boots final-os 5s headless
```
Extract an image artifact from the image if you want to boot it elsewhere:
`docker cp $(docker create os-writing-build):/src/os-from-scratch/final-os/os-image .`

## Verification
CI installs the same toolchain, builds every chapter with `-Werror`, and
runs headless QEMU boot smokes asserting rendered VGA text
(`make test`). Bare-metal targets can't be "deployed" to Vercel/PaaS —
QEMU locally or on any Linux VM is the runtime.

## Streamlit playground (free showcase)
`streamlit_app.py` at the repo root shows the chapters with real QEMU
boot screenshots (ch03 hello-string: "Hello, OS World!", ch05: the C
kernel banner). Deploy free on Streamlit Community Cloud: main file
`streamlit_app.py` (root `requirements.txt` provides Streamlit). final-os
intentionally has no screenshot: it builds clean but currently faults
during early init (see AUDIT.md).
