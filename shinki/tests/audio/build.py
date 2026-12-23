"""Build a firmware-free PSP homebrew PBP with LLVM and no game data."""
from pathlib import Path
import struct
import subprocess
import tempfile
import sys

src = Path(__file__).resolve().parent
with tempfile.TemporaryDirectory() as tmp:
    subprocess.run(["clang", "-target", "mipsel-freestanding", "-march=mips2",
                    "-mno-abicalls", "-fno-pic", "-O1", "-fno-stack-protector", "-c",
                    src/"tone.c", src/"imports.s"], cwd=tmp, check=True)
    subprocess.run(["ld.lld", "-N", "-m", "elf32ltsmip", "-T", src.parent/"string_services/fixture.ld",
                    "tone.o", "imports.o", "-o", "tone.elf"], cwd=tmp, check=True)
    elf = (Path(tmp)/"tone.elf").read_bytes()
    Path(sys.argv[1]).write_bytes(struct.pack("<4s9I", b"\0PBP", 0x10000, *([40]*7), 40+len(elf)) + elf)
