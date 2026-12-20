# PSP string service test

Build in this directory with Zig 0.14.1 and LLVM lld. The test program uses PSP imports, requires no firmware files and runs until stopped. The small identity conversion table is only intended for the ASCII conversion inputs.

```sh
zig cc -target mipsel-freestanding -march=mips2 -mno-abicalls -fno-pic -O1 -fno-stack-protector -c guest.c -o guest.o
zig cc -target mipsel-freestanding -march=mips2 -mno-abicalls -fno-pic -c imports.s -o imports.o
ld.lld -N -m elf32ltsmip -T fixture.ld guest.o imports.o -o check.elf
```

Place check.elf alone in a game folder. With the Windows core and a caption v2 observer, collect at least 390 ticks. The display remains blank. Expect 12 distinct nonempty commits per loop in guest.c order. The third is あいうえ in CP932, and the last is the entire concatenated string. No physical input is necessary. Headless builds with caption callbacks disabled cannot record this test.
