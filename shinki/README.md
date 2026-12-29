# PPSSPP for ShinkiEMU

Based on hrydgard/ppsspp at 94db4328a5ca813413fe0a2ae89e18b140db00ad.
Use a Manager with PSP recognition and ABI v4 layout 2. See [NATIVE.md](NATIVE.md)
for the common build and release procedure.

Supply a PSP ISO, CSO, CHD or PBP directly, or select a directory with one
launchable item. Native paths retain the existing .shinki/ppsspp memory stick.
A directory grant also supports an extracted UMD containing
`PSP_GAME/SYSDIR/EBOOT.BIN`. The Manager checks for engine-specific
resources first. Directory listing, stat and random reads all use the
same grant, including nested `USRDIR` files.
For Android SAF use a CoreKit build with ProbeTreeV1
and the libretro file grant bridge. Keep HAVE_LIBRETRO_VFS enabled. PPSSPP
reads the selected image on demand through its FileLoader and stores memory
stick data under the Manager's per-game storage root. The desktop frontend selects the software backend at native resolution. No RetroArch process or game content is included.

The common bridge maps Q and E to the two shoulder buttons. F/H and T/G drive the left stick, J/L and I/K the right. These are digital emulations of the axes. Native analog input has not been verified.
