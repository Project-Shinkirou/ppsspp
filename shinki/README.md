# PPSSPP for ShinkiEMU

Based on hrydgard/ppsspp at bd0dbffd769487cb201f87c186fc42838a8e013c.
Use a Manager with PSP recognition and ABI v4 layout 2. See [NATIVE.md](NATIVE.md)
for the common build and release procedure.

Supply one content file in a user-selected game directory. Memory stick data uses .shinki/ppsspp under that directory. The desktop frontend selects the software backend at native resolution. No RetroArch process or game content is included.

The common bridge maps Q and E to the two shoulder buttons. F/H and T/G drive the left stick, J/L and I/K the right. These are digital emulations of the axes. Native analog input has not been verified.
