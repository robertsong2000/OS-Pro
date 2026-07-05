# os_proto

`os_proto` is a compact 32-bit x86 operating-system prototype for QEMU. It boots from a raw disk image, enters protected mode, initializes core kernel subsystems, and exposes a small interactive shell.

## Build

```sh
make
```

Outputs:

- `build/kernel.elf`: linked kernel ELF for inspection.
- `build/kernel.bin`: raw kernel payload loaded by the boot sector.
- `build/os.img`: bootable disk image for QEMU.

## Run

```sh
make run
```

Useful shell commands:

```text
help
ls
pwd
mkdir projects
cd projects
echo kernel-notes > readme.txt
cat readme.txt
cp readme.txt copy.txt
stat copy.txt
tree /
rm copy.txt
cat welcome.txt
touch demo.txt
write demo.txt hello
cat demo.txt
run spinner
ps
apps
exec hello
syscall
sched
sync
blk
gdt
mem
ticks
```

## Smoke Test

```sh
make smoke
```

The smoke test boots QEMU with serial stdio, sends shell commands, and checks output from the filesystem, process table, memory manager, timer interrupt, and shell.

## Current Kernel Boundary

Implemented and tested:

- `int 0x80` syscall trap path.
- GDT user selectors and TSS descriptor setup.
- ELF32 metadata validation for built-in user applications.
- User-process records and syscall-backed userland command execution.
- PIT-driven preemptive scheduling counters.
- RAM block-device abstraction and filesystem metadata sync.

Still prototype-level:

- User applications are kernel-hosted after ELF validation; full ring-3 instruction execution and return-to-shell context switching are not complete yet.
- The block device is a RAM disk backend; ATA/virtio can replace the interface later.
- The filesystem sync persists to the RAM block backend for validation, not to a host-persistent disk.

## Toolchain

Expected local tools:

- `clang`
- `nasm`
- `x86_64-elf-ld`
- `x86_64-elf-objcopy`
- `qemu-system-i386`
- `timeout`
