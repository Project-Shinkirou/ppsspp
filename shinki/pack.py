"""Assemble a local PPSSPP core with matching upstream system assets."""
import subprocess
import os,sys
from pathlib import Path

root = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(Path(os.environ.get("SHINKI_COREKIT_ROOT",root.parent/"CoreKit"))/"Source/SDK/shinki-emu-libretro"))
from package import package

files = {"LICENSE.TXT": (root / "LICENSE.TXT").read_bytes()}
for notice in ("ext/ffmpeg/COPYING.LGPLv2.1", "ext/ffmpeg/README.md", "shinki/README.md"):
    files[notice] = (root / notice).read_bytes()
for raw in subprocess.check_output(["git", "ls-files", "-z", "assets"], cwd=root).split(b"\0"):
    if not raw:
        continue
    path = root / raw.decode("utf8")
    if path.is_file() and not path.is_symlink():
        files["system/PPSSPP/" + path.relative_to(root / "assets").as_posix()] = path.read_bytes()
package(root, root/"libretro/shinki_emu_ppsspp.dll", root/"shinki/out/ppsspp-windows.zip",
        plugin="ppsspp", family="psp", name="PPSSPP", version="2.0.2-shinki-dev", files=files)
