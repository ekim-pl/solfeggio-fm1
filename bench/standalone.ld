/* SPDX-License-Identifier: MPL-2.0 */
/* Flat run-ram image. No XIP, no loader slots, no retained boot data. */
MEMORY {
    CODE (rwx) : ORIGIN = 0x01C30000, LENGTH = 0x10000
    WORK (rw)  : ORIGIN = 0x01C40000, LENGTH = 0x28000
}
SECTIONS {
    .text : {
        KEEP(*(.text.crt0)) *(.text*) *(.rodata*) *(.data*) *(.sdata*)
        . = ALIGN(4);
    } > CODE
    .bss (NOLOAD) : {
        _work_begin = .; *(.bss*) *(.sbss*) *(COMMON) *(.pool*) *(.noinit*)
        . = ALIGN(4); _work_end = .;
    } > WORK
    _ustack_top = 0x01C74000;
    _sstack_top = 0x01C78000;
    /DISCARD/ : { *(.comment) *(.note*) }
}
