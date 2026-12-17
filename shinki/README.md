# PPSSPP software output on ShinkiEMU

The adapter adds a CoreKit producer to the normal libretro build. Keep this checkout next to CoreKit. Initialize the libretro and engine submodules following the upstream build instructions. In the MSYS2 shell from libretro/ run

```sh
make -f Makefile -f ../shinki/adapter.mk platform=windows_msvc2019_desktop_x64 TARGET=shinki_emu_ppsspp.dll -j4
```

Run `python shinki/pack.py` from the checkout root to produce `shinki/out/ppsspp-windows.zip`. For a loose build, stage the DLL with a system/PPSSPP directory containing the matching upstream assets, including compat.ini. Supply one content file in a user-selected game directory. Memory stick data uses .shinki/ppsspp under that directory. The desktop frontend selects the software backend at native resolution. No RetroArch process or game content is included.

The common bridge maps Q and E to the two shoulder buttons. F/H and T/G drive the left stick, J/L and I/K the right. These are digital emulations of the axes. Native analog input has not been verified.

For Web, the upstream Emscripten make target selects pthreads, SIMD and a static archive without FFmpeg. PPSSPP treats Emscripten as x86 in ppsspp_config.h. On Emscripten 6.0.6 a direct compile of libretro.cpp failed in x86intrin.h. An isolated compile of that translation unit succeeded when the x86 overrides were disabled. This is not evidence of full linkage, browser execution, movie support or target speed.
