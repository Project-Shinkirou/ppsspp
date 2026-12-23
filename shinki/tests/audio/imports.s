.section .rodata.sceModuleInfo,"a"
.short 0,1
.ascii "ToneCheck"
.space 19
.word _gp,0,0,imports,importsEnd
.section .rodata,"a"
.align 2
imports:
.word thread,0x40010001,0x00010005,delayNid,delay
.word disp,0x40010001,0x00020005,dispNids,mode
.word audio,0x40010001,0x00020005,audioNids,reserve
importsEnd:
audioNids: .word 0x5EC81C55,0x136CAF51
dispNids: .word 0x0E20F177,0x289D82FE
delayNid: .word 0xCEADEB47
audio: .asciz "sceAudio"
disp: .asciz "sceDisplay"
thread: .asciz "ThreadManForUser"
.text
.align 2
.global mode,frame,delay,reserve,output
mode: .word 0x03e00008,0
frame: .word 0x03e00008,0
delay: .word 0x03e00008,0
reserve: .word 0x03e00008,0
output: .word 0x03e00008,0
