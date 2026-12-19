ENTRY(__puma_payload_start)
SECTIONS {
	. = 0x000a0000;
	__puma_payload_start = .;
	.text : { *(.text .text.*) }
	.rodata : { *(.rodata .rodata.* .rdata) }
	.data : { *(.data .data.* .sdata .sdata.*) }
	.bss : { *(.bss .bss.* .sbss .sbss.* COMMON) }
	/DISCARD/ : { *(.reginfo .pdr .mdebug* .comment .note*) }
}
