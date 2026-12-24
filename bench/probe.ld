/* SPDX-License-Identifier: MPL-2.0 */
/* ROM calls the first byte as a C function. Keep the image in slot two
   and all scratch, including the delay lines, in the app RAM area. */
MEMORY {
    CODE (rwx) : ORIGIN = 0x01C28000, LENGTH = 0x8000
    WORK (rw)  : ORIGIN = 0x01C30000, LENGTH = 0x20000
}
SECTIONS {
    .text : {
        KEEP(*(.entry)) *(.text*) *(.rodata*) *(.data*) *(.sdata*)
        . = ALIGN(4);
    } > CODE
    .bss (NOLOAD) : {
        _work_begin = .; *(.bss*) *(.sbss*) *(COMMON) *(.pool*)
        . = ALIGN(4); _work_end = .;
    } > WORK
    /DISCARD/ : { *(.comment) *(.note*) }
}
