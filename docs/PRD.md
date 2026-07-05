# OS Prototype PRD

## Goal

Build a small Linux-like teaching operating-system prototype that boots in QEMU, prints a kernel banner, initializes core subsystems, and exposes an interactive shell for validating file, process, interrupt, and memory-management capabilities.

This is not a Linux distribution or POSIX-compatible kernel. It is a compact freestanding x86 kernel that demonstrates the same capability categories through inspectable components.

## Success Criteria

- Boots with `qemu-system-i386 -drive file=build/os.img,format=raw,index=0,media=disk`.
- Initializes VGA text output, GDT, IDT, PIC, PIT timer, keyboard IRQ, paging, heap, in-memory filesystem, and a cooperative process table.
- Presents an interactive shell prompt.
- Supports commands for:
  - `help`: show commands.
  - `ls`, `cat`, `touch`, `write`, `pwd`, `cd`, `mkdir`, `rm`, `echo`, `cp`, `stat`, `tree`: validate directory filesystem behavior.
  - `ps`, `run`, `kill`: validate process-management behavior.
  - `apps`, `exec`: validate ELF metadata loading and userland process creation.
  - `syscall`: validate the `int 0x80` syscall trap path.
  - `sched`: validate PIT-driven preemptive scheduling counters.
  - `sync`, `blk`: validate filesystem-to-block-backend persistence plumbing.
  - `gdt`: validate user segment and TSS setup.
  - `mem`: validate memory-management counters.
  - `ticks`: validate timer interrupt progress.
  - `clear`, `reboot`: basic console/control commands.
- Builds a bootable raw disk image from source with a single `make` command.
- Has a serial smoke-test mode that can run in CI or from the terminal.

## Non-goals

- No hardware disk driver.
- No ELF userspace loader.
- No preemptive multitasking or ring-3 isolation.
- No Linux ABI compatibility.
- No persistent filesystem.

## Users

- A developer validating that a prototype kernel contains the major operating-system building blocks.
- A learner inspecting small, direct code paths instead of a full production kernel.

## Constraints

- Must run on QEMU i386.
- Must use freestanding C and assembly.
- Must avoid external runtime dependencies beyond common local build tools: `clang`, `nasm`, and `qemu-system-i386`.
- Shell functionality must be observable through VGA and serial output.

## Verification Plan

- `make`: compile and link the kernel.
- `make smoke`: boot QEMU headlessly, feed shell commands over serial, and check expected output.
- Manual: `make run` opens an interactive QEMU session.
