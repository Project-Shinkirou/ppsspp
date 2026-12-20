# PPSSPP software output on ShinkiEMU

Windows x64 package 2.0.1-shinki-2 uses upstream snapshot 679e3400feaf937c77f2c831a3267e81f3a117c4 after the 2.0.1 release and CoreKit acd48972f2def8bcfbc79061572acce147c0953e. Use an ABI v4 Manager with PSP recognition. Manager 0.5.0 is incompatible. Use one game per folder. A disc directory must contain PSP_GAME/SYSDIR/EBOOT.BIN. Keep the entire directory when moving saves.

The adapter adds a CoreKit producer to the normal libretro build. Keep this checkout next to CoreKit. Initialize the libretro and engine submodules following the upstream build instructions. In the MSYS2 shell from libretro/ run

```sh
make -f Makefile -f ../shinki/adapter.mk platform=windows_msvc2019_desktop_x64 TARGET=shinki_emu_ppsspp.dll -j4
```

Run `python shinki/pack.py` from the checkout root to produce `shinki/out/ppsspp-windows.zip`. For a loose build, stage the DLL with a system/PPSSPP directory containing the matching upstream assets, including compat.ini. Supply one content file in a user-selected game directory. Memory stick data uses .shinki/ppsspp under that directory. The desktop frontend selects the software backend at native resolution. No RetroArch process or game content is included.

The common bridge maps Q and E to the two shoulder buttons. F/H and T/G drive the left stick, J/L and I/K the right. These are digital emulations of the axes. Native analog input has not been verified.

For Web, the upstream Emscripten make target selects pthreads, SIMD and a static archive without FFmpeg. PPSSPP treats Emscripten as x86 in ppsspp_config.h. On Emscripten 6.0.6 a direct compile of libretro.cpp failed in x86intrin.h. An isolated compile of that translation unit succeeded when the x86 overrides were disabled. This is not evidence of full linkage, browser execution, movie support or target speed.
After packaging the Windows DLL, run python shinki/release.py to create the Windows archive and validate the fork identity, descriptor, licenses and file hashes using CoreKit acd48972f2def8bcfbc79061572acce147c0953e.


## Windows caption development branch

Use CoreKit acd48972f2def8bcfbc79061572acce147c0953e for this branch. Recompile the bridge and producer together. Caption v2 sends a replaceable draft followed by a stable JSON view for host translation. Hosts advertising v1 alone receive UTF-8 captions. Translation is overlay-only.

The Windows collector observes foreground glyph drawing through the regular and clipped PSP sceFont APIs. Within each frame it orders glyphs by baseline and horizontal position on the most populated surface. After the first font draw this channel takes priority for the session. Games using bitmap fonts, private renderers or prebuilt texture atlases may produce no readable dialogue. A glyph cache can expose only its population order. Menus may also appear.

The API-level approach was informed by [LunaTranslator's PPSSPP HLE hooks](https://github.com/HIllya51/LunaTranslator/blob/1cafa7beee2548a8ad82ff26151bab092378fc88/src/NativeImpl/LunaHook/LunaHook/emulators/ppsspp.cpp). This adapter uses an independent source-level observer, without process injection or game-specific JIT profiles.

### Experimental fallback for custom fonts

Until the first system glyph draw, the adapter samples the emulator's own guest RAM every six ticks. It looks for an unambiguous pair of recently filled, aligned, NUL-terminated CP932 fields containing the same Japanese text in different surroundings. After discovery it releases the temporary comparison buffer and checks only the two live fields. Loading a state or resetting clears the learned offsets. Nothing is written to guest memory.

This heuristic can miss short text, single-buffer engines, non-Japanese strings and mixed renderers. It may pick up menus or unrelated mirrored strings and adds CPU and memory overhead during discovery. Captions can reach the configured translation provider. Use a local provider for private games. Test with mirrored_text_test.cpp, compiled as C++17 on Windows.

### PSP string services on Windows

The Shinki build observes the three sceCcc string length routines and six conversions between UTF-8, UTF-16LE and Shift JIS. It keeps the title's native libccc.prx when detected and enables the built-in converter when the module is missing. Calls within a native module bypass the HLE observer. SysclibForKernel strlen reads the input, while strcpy and strcat observe the destination after a successful copy.

The observer reads at most 1024 bytes per string with a budget of 128 calls per emulated frame. It rejects unterminated strings, likely paths and ambiguous batches, prefers actual font draws, and leaves the mirrored-text fallback available. Library strings can include menus and preloaded text. Captions go to the configured translation provider. The standalone hle_text_test.cpp exercises decoding and filtering on Windows.


## Cross-platform development

Use the matching CoreKit libretro-platforms development branch. The bridge
uses the host audio service and shared Rust PCM converter and encoding
services. For Linux, Android, OpenHarmony and Apple SDK targets, run
python shinki/native_build.py <Rust target> with the appropriate SDK.
Windows continues to use the native Windows recipe. The local development
package is not a reviewed release identity.
Web builds use python shinki/web_build.py with Emscripten 6.0.6 and Rust
source installed. Shared WebAssembly memory requires cross-origin isolation.
Current browser-host integration and long-running session closure are experimental.
