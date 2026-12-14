"""OS From Scratch — Streamlit playground (free Streamlit Cloud demo).

Chapter explorer with REAL boot screenshots captured from QEMU
(headless screendumps of ch03 hello_string and the ch05 C kernel).
The kernels themselves build/run locally via `make` (see README).
"""
import os

import streamlit as st

CHAPTERS = [
    ("ch02 · Boot process", "boot_sector_raw.bin", "The BIOS loads 512 bytes at 0x7C00, checks 0xAA55, jumps in. The demo is a deliberate infinite loop — the CPU equivalent of \"Hello, I exist\"."),
    ("ch03 · Boot sector", "hello_string.bin", "BIOS teletype printing, a reusable print_string routine, stack demos and branch logic — all in 512 bytes."),
    ("ch04 · Protected mode", "pm_demo.bin", "Build a GDT, flip CR0.PE, and enter 32-bit protected mode (no BIOS allowed past this point)."),
    ("ch05 · C kernel", "os-image", "A freestanding C kernel loaded by the boot sector at 0x1000 — the first chapter that runs compiled C on bare metal."),
    ("ch06 · Drivers + filesystem", "os-image", "VGA screen, keyboard, PIT timer, ATA disk driver and the SFS filesystem."),
    ("ch07 · Processes", "os-image", "Process table, round-robin scheduling and context switching via a timer tick."),
    ("final-os", "os-image", "Everything integrated: IDT/PIC, timer, keyboard, ATA, SFS, scheduler and an interactive shell. (Build-verified in CI; headless boot currently faults in early init — see AUDIT.md.)"),
]

st.set_page_config(page_title="OS From Scratch", layout="wide")
st.title("📟 OS From Scratch — Playground")
st.caption("Chapter explorer with real QEMU boot screenshots. Kernels build with `make` (see repo).")

tab_chapters, tab_shots = st.tabs(["Chapters", "Boot screenshots"])
with tab_chapters:
    for name, image, desc in CHAPTERS:
        with st.expander(name):
            st.write(desc)
            st.code(f"make -C os-from-scratch/{name.split(' ·')[0]} run  # QEMU: {image}", language="bash")
with tab_shots:
    st.subheader("Real boots (QEMU screendumps)")
    c1, c2 = st.columns(2)
    with c1:
        st.image("assets/hello-string.png", caption="ch03 hello_string — BIOS demo output (Hello / CBA / Branch B)", width="stretch")
    with c2:
        st.image("assets/ch05-kernel.png", caption="ch05 C kernel — 'My Simple OS Kernel', protected mode reached", width="stretch")
    st.caption("final-os currently builds clean but faults during early init (tracked in AUDIT.md) — no screenshot faked for it.")
