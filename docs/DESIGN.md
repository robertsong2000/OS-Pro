# OS Prototype Design

## Architecture

The prototype is a 32-bit x86 kernel loaded by a 512-byte boot sector from a raw disk image. The boot sector uses BIOS disk services, switches to protected mode, and jumps into the freestanding kernel.

Startup sequence:

1. `bootsector.asm` loads `kernel.bin` from disk LBA 1 into low memory.
2. The boot sector enables A20, installs a temporary GDT, switches to protected mode, and jumps to `_start`.
3. Assembly kernel entry creates a stack and calls `kernel_main`.
4. Kernel initializes VGA and serial consoles.
5. GDT is loaded for flat 32-bit protected-mode segments.
6. IDT is populated with exception and IRQ stubs.
7. PIC is remapped and the PIT timer is programmed.
8. Paging maps the first 16 MiB and enables a simple kernel heap.
9. Keyboard IRQ input and serial input are routed into a line editor.
10. In-memory filesystem and cooperative process table are seeded.
11. Shell loop processes commands.

## Subsystems

### Console

`console.c` writes to VGA text memory and COM1 serial. Serial mirrors output for automated QEMU smoke tests.

### Interrupts

`idt.c`, `isr.asm`, and `irq.c` configure exceptions and hardware IRQ dispatch. Timer IRQ increments a global tick counter. Keyboard IRQ decodes set-1 scancodes into characters and feeds the shell input buffer.

### Memory

`memory.c` creates page tables for identity-mapped low memory and a bump-style heap. `mem` reports heap allocations and free space from the configured heap window.

### Process Management

`process.c` models kernel and user tasks with PID, mode, name, state, runtime ticks, ELF entry metadata, and exit code. The PIT interrupt advances runnable tasks and marks a reschedule request, giving the kernel a preemptive timer source while the current prototype keeps context switching cooperative.

### Syscalls And Userland

`syscall.c` installs `int 0x80` and opens that IDT gate for user privilege. `userland.c` contains built-in ELF32 images, validates them through `elf.c`, creates user-mode process records, and executes their observable behavior through the syscall ABI.

### GDT/TSS/User Mode

`gdt.c` installs kernel code/data, user code/data, and a TSS descriptor. The TSS stores `esp0` for future ring-3-to-ring-0 transitions. The `gdt` shell command reports the active selectors and TSS kernel stack.

### Filesystem

`fs.c` is a fixed-size directory filesystem with in-memory nodes, parent links, file data, and path resolution for absolute and relative paths. It supports listing, creating, reading, overwriting, removing, copying, stat, tree traversal, current-directory navigation, and syncing metadata to a RAM block-device backend.

### Block Device

`block.c` provides a sector-addressed RAM disk. The current backend is volatile, but the interface is intentionally shaped like a disk driver boundary so ATA or virtio can replace it later.

### Shell

`shell.c` implements a line-oriented command parser. Commands are intentionally simple and map directly to subsystem operations, making each kernel capability easy to validate.

## Build

The Makefile assembles NASM boot/ISR stubs, compiles freestanding C with `clang -target i386-elf`, links with `x86_64-elf-ld -m elf_i386`, converts the kernel ELF into a raw binary, and combines it with the boot sector into `build/os.img`.

## Risks

- macOS system linkers generally do not emit i386 ELF. The project expects an ELF-capable linker (`ld.lld`, `i686-elf-ld`, or GNU `ld` with i386 support). The implementation keeps the dependency explicit in `make check-tools`.
- QEMU GUI availability varies; the smoke test uses `-nographic` and serial to avoid GUI dependence.
