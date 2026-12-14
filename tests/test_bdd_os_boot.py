"""BDD steps for tests/os_boot.feature."""

import os

import pytest
from pytest_bdd import given, scenario, then, when

from tests.test_boot import _screendump_nonblack

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


@pytest.fixture
def ctx():
    return {}


@scenario("os_boot.feature", "Chapter 5 C kernel boots and displays text")
def test_bdd_final_boot():
    pass


@scenario("os_boot.feature", "Chapter 3 hello-string demo boots and displays text")
def test_bdd_ch02_boot():
    pass


@given("the ch05-kernel image is built")
def _final(ctx, built_images):
    ctx["img"] = os.path.join(ROOT, "os-from-scratch", "ch05-kernel", "os-image")


@given("the ch03 hello_string image is built")
def _ch02(ctx, built_images):
    ctx["img"] = os.path.join(ROOT, "os-from-scratch", "ch03-boot-sector", "hello_string.bin")


@when("it boots in QEMU for a few seconds")
def _boot(ctx, qemu, tmp_path):
    ctx["nonblack"], _w, _h = _screendump_nonblack(qemu, ctx["img"], tmp_path / "shot.ppm")


@then("the VGA screen shows rendered text")
def _text(ctx):
    assert ctx["nonblack"] > 100
