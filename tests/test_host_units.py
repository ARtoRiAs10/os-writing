"""Host-side C unit tests: compile kernel util.c / fs.c with hardware mocks."""

import os
import subprocess

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FINAL = os.path.join(ROOT, "os-from-scratch", "final-os")


def _gcc(out, *srcs, includes):
    cmd = ["gcc", "-Wall", "-Wextra", "-Werror"]
    for inc in includes:
        cmd += ["-I", inc]
    cmd += ["-o", str(out), *srcs]
    proc = subprocess.run(cmd, capture_output=True, text=True, timeout=120)
    assert proc.returncode == 0, proc.stderr


def test_util_functions(tmp_path):
    out = tmp_path / "test_util"
    _gcc(
        out,
        os.path.join(ROOT, "tests", "host", "test_util.c"),
        os.path.join(FINAL, "kernel", "util.c"),
        includes=[os.path.join(FINAL, "kernel")],
    )
    proc = subprocess.run([str(out)], capture_output=True, text=True, timeout=30)
    assert proc.returncode == 0 and "UTIL TESTS PASSED" in proc.stdout


def test_fs_format_create_write_read_delete(tmp_path):
    out = tmp_path / "test_fs"
    _gcc(
        out,
        os.path.join(ROOT, "tests", "host", "test_fs.c"),
        os.path.join(ROOT, "tests", "host", "mock_hw.c"),
        os.path.join(FINAL, "filesystem", "fs.c"),
        includes=[
            os.path.join(FINAL, "filesystem"),
            os.path.join(FINAL, "drivers", "screen"),
            os.path.join(FINAL, "drivers", "disk"),
            os.path.join(FINAL, "kernel"),
        ],
    )
    proc = subprocess.run([str(out)], capture_output=True, text=True, timeout=30)
    assert proc.returncode == 0 and "FS TESTS PASSED" in proc.stdout
