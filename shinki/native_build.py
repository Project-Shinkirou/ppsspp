from pathlib import Path
import sys, os
root = Path(__file__).resolve().parents[1]
kit = Path(os.environ.get("SHINKI_COREKIT_ROOT", root.parent / "CoreKit"))
sys.path.insert(0, str(kit / "Source/SDK/shinki-emu-libretro"))
from native import Build, run

def engine(build, src, args):
    platform = "unix"
    libraries = ["-lz"]
    if build.apple:
        # The upstream arm64 substring test precedes the iOS platform test.
        # CC/CXX and TARGET_ARCH already select the device architecture.
        platform = "ios" if build.ios else "osx"
        args += ["IOSSDK="+build.sdk,"CPUFLAGS=-DMOBILE_DEVICE" if build.ios else "CPUFLAGS=",
                 "MINVERSION=", "AS=clang "+" ".join(build.flags),
                 "FFMPEG_CFLAGS_LAST=-w"]
        libraries += ["-framework","CoreVideo", "-framework","QuartzCore", "-framework","OpenGLES" if build.ios else "OpenGL",
                      "-framework","CoreFoundation","-framework","CoreServices" if not build.ios else "UIKit"]
    elif build.android or build.ohos:
        platform = "android" if build.android else "unix"
        args += ["GLES=1","CPUFLAGS="]
        if build.ohos:
            args += ["PLATFORM_EXT=ohos"]
        libraries += ["-lGLESv2","-lEGL"]
    else:
        libraries += ["-lGL"]
    run([*args, "-k", "-f","Makefile","-f","../shinki/adapter.mk","SHINKI_ENGINE_ONLY=1",
         "platform="+platform,"TARGET_ARCH="+build.arch], cwd=src/"libretro")
    objects=[src/"libretro/retro.a"]
    if build.android:
        obj=src/"uncompr.o"
        run([build.cc,*build.flags,"-c",src/"ext/zlib/uncompr.c","-o",obj])
        objects.append(obj)
    if build.arch=="x86_64":
        obj=src/"huf.o"
        run([build.cc,*build.flags,"-c",src/"ext/zstd/lib/decompress/huf_decompress_amd64.S","-o",obj])
        objects.append(obj)
    codec = Path(os.environ["OUT_DIR"]) / "codec"
    run(["cargo", "build", "--locked", "--release", "--target", build.target,
         "--target-dir", codec, "--manifest-path", root/"shinki/codec/Cargo.toml"])
    objects.append(codec/build.target/"release/libshinki_psp_codec.a")
    return objects,libraries

if __name__ == "__main__":
    build = Build(sys.argv[1], root, "ppsspp")
    library = build.build(engine, "libretro/libretro-common/include", "ppsspp")

    def tracked_assets():
        import subprocess
        files = {n: (root/n).read_bytes() for n in ("LICENSE.TXT", "shinki/README.md", "ext/ffmpeg/COPYING.LGPLv2.1")}
        for path in subprocess.check_output(["git","ls-files","-z","assets"], cwd=root).decode().split("\0"):
            if path and (root/path).is_file() and not (root/path).is_symlink():
                files["system/PPSSPP/"+path.removeprefix("assets/")] = (root/path).read_bytes()
        for path in (root/"shinki/codec/notices").glob("*"):
            files["codec/"+path.name] = path.read_bytes()
        return files
    build.report(library, tracked_assets())
