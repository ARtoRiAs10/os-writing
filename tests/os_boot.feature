Feature: OS-from-scratch kernels boot
  As a learner building an OS chapter by chapter
  I want every stage to build clean and boot in QEMU
  So that I know each chapter actually works

  Scenario: Chapter 5 C kernel boots and displays text
    Given the ch05-kernel image is built
    When it boots in QEMU for a few seconds
    Then the VGA screen shows rendered text

  Scenario: Chapter 3 hello-string demo boots and displays text
    Given the ch03 hello_string image is built
    When it boots in QEMU for a few seconds
    Then the VGA screen shows rendered text
