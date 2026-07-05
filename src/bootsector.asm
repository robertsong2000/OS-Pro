BITS 16
ORG 0x7C00

KERNEL_SEG equ 0x1000
KERNEL_OFF equ 0x0000
KERNEL_ENTRY equ 0x11000
KERNEL_SECTORS equ 96

start:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    sti
    mov [boot_drive], dl

    mov si, loading_msg
    call print_string

    in al, 0x92
    or al, 2
    out 0x92, al

    mov ah, 0x42
    mov dl, [boot_drive]
    mov si, disk_packet
    int 0x13
    jc disk_error

    cli
    lgdt [gdt_descriptor]
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    jmp 0x08:protected_mode

disk_error:
    mov si, disk_error_msg
    call print_string
.halt:
    hlt
    jmp .halt

print_string:
    lodsb
    test al, al
    jz .done
    mov ah, 0x0E
    mov bh, 0
    int 0x10
    jmp print_string
.done:
    ret

BITS 32
protected_mode:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x90000
    call KERNEL_ENTRY
.hang:
    hlt
    jmp .hang

BITS 16
align 4
disk_packet:
    db 0x10
    db 0
    dw KERNEL_SECTORS
    dw KERNEL_OFF
    dw KERNEL_SEG
    dq 1

gdt_start:
    dq 0
    dq 0x00CF9A000000FFFF
    dq 0x00CF92000000FFFF
gdt_end:

gdt_descriptor:
    dw gdt_end - gdt_start - 1
    dd gdt_start

boot_drive db 0
loading_msg db "Loading os_proto...", 13, 10, 0
disk_error_msg db "Disk read failed", 13, 10, 0

times 510 - ($ - $$) db 0
dw 0xAA55
