AS := nasm
CC := clang
LINKER ?= x86_64-elf-ld
QEMU := qemu-system-i386

BUILD := build
SRC := src

CFLAGS := -target i386-elf -std=c11 -ffreestanding -fno-builtin -fno-stack-protector -fno-pic -m32 -mno-sse -mno-mmx -mno-80387 -O2 -Wall -Wextra -I$(SRC)/include
LDFLAGS := -m elf_i386 -T $(SRC)/linker.ld -nostdlib

C_SRCS := $(wildcard $(SRC)/*.c)
ASM_SRCS := $(SRC)/boot.asm $(SRC)/isr.asm
OBJS := $(patsubst $(SRC)/%.c,$(BUILD)/%.o,$(C_SRCS)) $(patsubst $(SRC)/%.asm,$(BUILD)/%.o,$(ASM_SRCS))

.PHONY: all check-tools run smoke clean

all: check-tools $(BUILD)/os.img

check-tools:
	@command -v $(AS) >/dev/null || { echo "missing $(AS)"; exit 1; }
	@command -v $(CC) >/dev/null || { echo "missing $(CC)"; exit 1; }
	@command -v $(LINKER) >/dev/null || { echo "missing ELF linker $(LINKER). Install lld or set LINKER=i686-elf-ld."; exit 1; }
	@command -v x86_64-elf-objcopy >/dev/null || { echo "missing x86_64-elf-objcopy"; exit 1; }
	@command -v $(QEMU) >/dev/null || { echo "missing $(QEMU)"; exit 1; }
	@command -v timeout >/dev/null || { echo "missing timeout"; exit 1; }

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/%.o: $(SRC)/%.asm | $(BUILD)
	$(AS) -f elf32 $< -o $@

$(BUILD)/%.o: $(SRC)/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/kernel.elf: $(OBJS)
	$(LINKER) $(LDFLAGS) -o $@ $(OBJS)

$(BUILD)/kernel.bin: $(BUILD)/kernel.elf
	x86_64-elf-objcopy -O binary $< $@

$(BUILD)/bootsector.bin: $(SRC)/bootsector.asm | $(BUILD)
	$(AS) -f bin $< -o $@

$(BUILD)/os.img: $(BUILD)/bootsector.bin $(BUILD)/kernel.bin
	cp $(BUILD)/bootsector.bin $@
	dd if=$(BUILD)/kernel.bin of=$@ bs=512 seek=1 conv=notrunc status=none
	truncate -s 4M $@

run: all
	$(QEMU) -drive file=$(BUILD)/os.img,format=raw,index=0,media=disk -serial stdio

smoke: all
	sh tools/smoke.sh $(BUILD)/smoke.out $(BUILD)/os.img

clean:
	rm -rf $(BUILD)
