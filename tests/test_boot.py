"""Boot smoke tests: build images, boot in QEMU headless, screenshot-check."""

import os
import socket
import time

import pytest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def _screendump_nonblack(qemu, image, ppm_path):
    mon = ppm_path.with_suffix(".sock")
    try:
        mon.unlink()
    except FileNotFoundError:
        pass
    import subprocess

    proc = subprocess.Popen(
        [
            qemu,
            "-fda",
            str(image),
            "-m",
            "32M",
            "-display",
            "none",
            "-monitor",
            f"unix:{mon},server,nowait",
        ],
        stdout=subprocess.DEVNULL,
        stderr=subprocess.DEVNULL,
    )
    try:
        for _ in range(40):
            if mon.exists():
                break
            time.sleep(0.25)
        time.sleep(2.5)
        sock = socket.socket(socket.AF_UNIX)
        sock.connect(str(mon))
        sock.recv(4096)
        sock.sendall(f"screendump {ppm_path}\n".encode())
        time.sleep(1.0)
        sock.close()
    finally:
        proc.terminate()
        try:
            proc.wait(timeout=5)
        except Exception:
            proc.kill()
    data = open(ppm_path, "rb").read()
    head, w_h, maxv, pixels = data.split(b"\n", 3)
    assert head == b"P6"
    nonblack = sum(1 for i in range(0, len(pixels) - 2, 3) if pixels[i : i + 3] != b"\x00\x00\x00")
    return nonblack


@pytest.mark.parametrize(
    "chapter,image",
    [
        ("final-os", "os-image"),
        ("ch05-kernel", "os-image"),
        ("ch02-boot-process", "boot_sector_raw.bin"),
    ],
)
def test_kernel_boots_and_displays_text(built_images, qemu, chapter, image, tmp_path):
    path = os.path.join(ROOT, "os-from-scratch", chapter, image)
    assert os.path.exists(path)
    nonblack = _screendump_nonblack(qemu, path, tmp_path / f"{chapter}.ppm")
    assert nonblack > 100, f"{chapter}: screen (near) blank — kernel did not display text"
