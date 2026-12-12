.section .rodata
.balign 16
.global pslook_shellui_elf_start
.type pslook_shellui_elf_start, @object
pslook_shellui_elf_start:
.incbin "pslook_shellui.elf"
.global pslook_shellui_elf_end
.type pslook_shellui_elf_end, @object
pslook_shellui_elf_end:
.previous
