import os
import shutil
import subprocess

import pytest

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FINAL = os.path.join(ROOT, "os-from-scratch", "final-os")
CHAPTERS = [
    "ch02-boot-process",
    "ch03-boot-sector",
    "ch04-protected-mode",
    "ch05-kernel",
    "ch06-drivers",
    "ch07-processes",
    "final-os",
]


@pytest.fixture(scope="session")
def built_images():
    """Build every chapter; assert all succeed."""
    images = {}
    for ch in CHAPTERS:
        d = os.path.join(ROOT, "os-from-scratch", ch)
        subprocess.run(["make", "clean"], cwd=d, capture_output=True)
        proc = subprocess.run(["make"], cwd=d, capture_output=True, text=True, timeout=300)
        assert proc.returncode == 0, f"{ch} failed:\n{proc.stdout}\n{proc.stderr}"
        assert "warning:" not in proc.stderr, f"{ch} warnings:\n{proc.stderr}"
        images[ch] = proc.stdout
    return images


@pytest.fixture(scope="session")
def qemu():
    path = shutil.which("qemu-system-x86_64")
    if not path:
        pytest.skip("qemu-system-x86_64 not installed")
    return path
