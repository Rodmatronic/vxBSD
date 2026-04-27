ENTRY(_start)

SECTIONS
{
    . = 0x15000;

    .text : ALIGN(16) {
        *(.start)
        *(.init)
        *(.text .text.* .gnu.linkonce.t.*)
        *(.fini)
    }

    .rodata : ALIGN(16) {
        *(.rodata .rodata.* .gnu.linkonce.r.*)
    }

    .eh_frame : ALIGN(4) {
        *(.eh_frame)
        *(.eh_frame.*)
    }

    .gcc_except_table : ALIGN(4) {
        *(.gcc_except_table)
        *(.gcc_except_table.*)
    }

    .tdata : ALIGN(16) {
        *(.tdata .tdata.*)
    }

    .tbss : ALIGN(16) {
        *(.tbss .tbss.*)
    }

    .init_array : ALIGN(4) {
        __init_array_start = .;
        KEEP(*(.init_array))
        KEEP(*(.init_array.*))
        __init_array_end = .;
    }

    .fini_array : ALIGN(4) {
        __fini_array_start = .;
        KEEP(*(.fini_array))
        KEEP(*(.fini_array.*))
        __fini_array_end = .;
    }
    .data.rel.ro : ALIGN(16) {
        *(.data.rel.ro .data.rel.ro.*)
    }

    .got : ALIGN(4) {
        *(.got)
        *(.got.*)
        *(.got.plt)
    }

    .data : ALIGN(16) {
        *(.data .data.* .gnu.linkonce.d.*)
    }

    .bss : ALIGN(16) {
        *(.bss .bss.*)
        *(COMMON)
    }

    /DISCARD/ : {
        *(.comment)
    }
}
