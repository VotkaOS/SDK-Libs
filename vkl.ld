/* plugins are loaded at 0x200000 by VotkaOS; the first bytes are the header */
ENTRY(vkl_main)
SECTIONS {
    . = 0x200000;
    .vkhdr  : { KEEP(*(.vkhdr)) }
    .text   : { *(.text*) }
    .rodata : { *(.rodata*) }
    .data   : { *(.data*) }
    .bss    : { *(.bss*) *(COMMON) }
    /DISCARD/ : { *(.note*) *(.comment) *(.eh_frame*) }
}
