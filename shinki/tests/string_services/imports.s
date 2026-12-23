.section .rodata.sceModuleInfo,"a"
.short 0,1
.ascii "TextCheck"
.space 19
.word _gp,0,0,imports,importsEnd
.section .rodata,"a"
.align 2
imports:
.word ccc,0x40010001,0x000a0005,cccNids,cccFuncs
.word lib,0x40010001,0x00030005,libNids,libFuncs
.word thread,0x40010001,0x00010005,delayNid,delay
.word disp,0x40010001,0x00020005,dispNids,mode
importsEnd:
dispNids: .word 0x0E20F177,0x289D82FE
cccNids: .word 0xB7D3C112,0x4BDEB2A8,0xD9392CCB,0x00D1378F,0x41B724A5,0xB4D1CBBF,0x6F82EE03,0xF1B73D12,0xA62E6E80,0xBEB47224
libNids: .word 0x52DF196C,0xEC6F1CF2,0x476FD94A
delayNid: .word 0xCEADEB47
ccc: .asciz "sceCcc"
lib: .asciz "SysclibForKernel"
disp: .asciz "sceDisplay"
thread: .asciz "ThreadManForUser"
.text
.align 2
.global ccc8,ccc16,cccSJ,convert8,convert16,syslen,syscopy,syscat,delay
cccFuncs:
ccc8: .word 0x03e00008,0
ccc16: .word 0x03e00008,0
cccSJ: .word 0x03e00008,0
convert8: .word 0x03e00008,0
convert16: .word 0x03e00008,0
.global tables,toSJ8,toSJ16,fromSJ8,fromSJ16
tables: .word 0x03e00008,0
toSJ8: .word 0x03e00008,0
toSJ16: .word 0x03e00008,0
fromSJ8: .word 0x03e00008,0
fromSJ16: .word 0x03e00008,0
libFuncs:
syslen: .word 0x03e00008,0
syscopy: .word 0x03e00008,0
syscat: .word 0x03e00008,0
delay: .word 0x03e00008,0

.global mode,frame
mode: .word 0x03e00008,0
frame: .word 0x03e00008,0
