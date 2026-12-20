# CoreKit libretro portability development validation

Windows x64 and Linux x64 ran Ever17 from an isolated ISO copy. Windows:
8 stable nonempty dialogue cues. Linux: 7 stable nonempty dialogue cues
and 1,910,346 accepted PCM frames at the host sink. Windows Manager
installed the core from a local package and received a local Luau
translation of the first dialogue. Linux ran the native ABI harness.
The scoped native build recipe also linked independently on Linux.

Android arm64/x86_64 and OpenHarmony arm64/x86_64 produced shared ELF
libraries with the ABI entry point and 16 KiB load alignment. Android
ADB authorization was unavailable and the owner deferred device testing.
No OpenHarmony device was present. Apple build host SSH timed out and an
Apple SDK was unavailable locally.

Web: Emscripten linked the threaded module. Node rendered a real
open-source Maze Thingie title screen and the PSP string fixture emitted
captions in the browser Worker. The browser real-game path remains blocked:
the PBP executable read is corrupt and kernel shutdown may fail with
thread::join ESRCH. The synchronous boot and alternate filesystem attempts
did not establish a working browser game session. No production Web support
is claimed.
