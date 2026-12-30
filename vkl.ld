/* API 1 plugins are loaded at 0x200000 by VotkaOS, API 2 plugins at 0x700000; the first bytes are the header */
ENTRY(vkl_main)
SECTIONS {
    . = DEFINED(vkl_api2_mark) ? 0x700000 : 0x200000;
    vkl_base = .;
    .vkhdr  : { KEEP(*(.vkhdr)) }
    .text   : { *(.text*) }
    .rodata : { *(.rodata*) *(.rdata*) }
    .data   : { *(.data*) }
    .vkend  : { KEEP(*(.vkmark)) vkl_file_end = .; }
    .bss    : { *(.bss*) *(COMMON) }
    vkl_mem_end = .;
    /DISCARD/ : { *(.note*) *(.comment) *(.eh_frame*) *(.drectve) }
}
