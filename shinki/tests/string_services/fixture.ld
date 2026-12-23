ENTRY(_start)
SECTIONS {
 . = 0x08804000;
 .text : { *(.text*) }
 .rodata.sceModuleInfo : { *(.rodata.sceModuleInfo) }
 .rodata : { *(.rodata*) }
 .data : { *(.data*) }
 .bss : { *(.bss*) }
}
