from pathlib import Path
import sys, os
root = Path(__file__).resolve().parents[1]
kit = Path(os.environ.get("SHINKI_COREKIT_ROOT", root.parent / "CoreKit"))
sys.path.insert(0, str(kit / "Source/SDK/shinki-emu-libretro"))
from native import Build, run

def windows(build, src, library):
    # Match the upstream MSVC makefile. Use the MSYS shell for cl/link rules.
    import shutil
    shell = os.environ.get("SHINKI_MSYS", r"C:\msys64\usr\bin\bash.exe")
    env = dict(os.environ, MSYS2_PATH_TYPE="inherit", KIT_SOURCE=str(kit/"Source"),
               SHINKI_REV=build.commit[:12], SHINKI_VS=os.environ["VSINSTALLDIR"], SHINKI_VC=os.environ["VCTOOLSINSTALLDIR"])
    driver = src/"shinki/producer.cpp"
    driver.write_bytes(driver.read_bytes().replace(b"0.1.0-local.native", build.version.encode()))
    script = """set -eo pipefail
export PATH="/usr/bin:$PATH"
vc=$(cygpath -u "$SHINKI_VC")
export PATH="$vc/bin/Hostx64/x64:$PATH"
vs=$(cygpath -m "$SHINKI_VS")
make_bin=$(cygpath -u "$SHINKI_MAKE")
kit=$(cygpath -u "$KIT_SOURCE")
args=(-f Makefile -f ../shinki/adapter.mk platform=windows_msvc2019_desktop_x64
      VSInstallPathw="$vs" KIT="$kit" GIT_VERSION="$SHINKI_REV" TARGET=shinki_emu_ppsspp.dll)
# MSYS can fail to fork under memory pressure. Retry only that host failure.
if ! "$make_bin" "${args[@]}" -j2 2>make.err; then
    cat make.err >&2
    grep -Eq 'child_copy:|dofork:|fork: Resource temporarily unavailable' make.err || exit 1
    "$make_bin" "${args[@]}" -j1
fi
"""
    run([shell, "-c", script], cwd=src/"libretro", env=env)
    shutil.copyfile(src/"libretro/shinki_emu_ppsspp.dll", library)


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
        args += ["GLES=1","CPUFLAGS=", "AS="+build.cc+" "+" ".join(build.flags)]
        if build.ohos:
            args += ["PLATFORM_EXT=ohos"]
        libraries += ["-lGLESv3" if build.ohos else "-lGLESv2", "-lEGL"]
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
    library = build.build(windows if build.windows else engine, "libretro/libretro-common/include", "ppsspp")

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
