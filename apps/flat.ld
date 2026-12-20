SECTIONS {
    . = 0;
    .app : { *(.text) *(.rodata*) }
    /DISCARD/ : { *(.note*) *(.comment) }
}
