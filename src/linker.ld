ENTRY(_start)

SECTIONS
{
  . = 0x10000;

  .multiboot ALIGN(4K) : {
    KEEP(*(.multiboot))
  }

  .text ALIGN(4K) : {
    *(.text.boot)
    *(.text*)
  }

  .rodata ALIGN(4K) : {
    *(.rodata*)
  }

  .data ALIGN(4K) : {
    *(.data*)
  }

  .bss ALIGN(4K) : {
    *(COMMON)
    *(.bss*)
  }
}
