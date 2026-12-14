Feature: OS-from-scratch kernels boot
  As a learner building an OS chapter by chapter
  I want every stage to build clean and boot in QEMU
  So that I know each chapter actually works

  Scenario: Final OS boots and displays text
    Given the final-os image is built
    When it boots in QEMU for a few seconds
    Then the VGA screen shows rendered text

  Scenario: Chapter 2 raw boot sector boots
    Given the ch02 boot sector is built
    When it boots in QEMU for a few seconds
    Then the VGA screen shows rendered text
