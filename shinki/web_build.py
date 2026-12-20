"""Build a local CoreKit Web producer with Emscripten and Rust."""
import os, shutil, subprocess, sys, tempfile
from pathlib import Path

root = Path(__file__).resolve().parents[1]
kit = Path(os.environ.get("SHINKI_COREKIT_ROOT", root.parent / "CoreKit")).resolve()
bridge = kit / "Source/SDK/shinki-emu-libretro"
out = root / "shinki/out/web"
out.mkdir(parents=True, exist_ok=True)
target = Path(os.environ.get("CARGO_TARGET_DIR", kit/"target")).resolve()
env = dict(os.environ, RUSTFLAGS="-C target-feature=+atomics,+bulk-memory,+mutable-globals",
           RUSTC_BOOTSTRAP="1")
subprocess.run(["cargo","build","--locked","--release","-Z","build-std=std,panic_abort",
                "-p","shinki-emu-libretro","--target","wasm32-unknown-emscripten",
                "--target-dir",target],cwd=kit,env=env,check=True)
with tempfile.TemporaryDirectory() as tmp:
    src = Path(tmp)/"src"
    shutil.copytree(root,src,ignore=shutil.ignore_patterns(".git","out","*.o","*.obj","*.a","*.lib","*.dll","*.pdb"))
    subprocess.run(["make","-j"+os.getenv("JOBS","4"),"-f","Makefile","-f","../shinki/adapter.mk",
                    "SHINKI_ENGINE_ONLY=1","platform=emscripten","TARGET_ARCH=wasm32",
                    "WITH_DYNAREC=0","TARGET=psp.a","CC=emcc","CXX=em++","AR=emar",
                    "PLATCFLAGS=-DSHINKI_WASM -DNO_MMAP -fexceptions -pthread -Wno-error=implicit-function-declaration -Wno-error=incompatible-pointer-types"],
                   cwd=src/"libretro",check=True)
    subprocess.run(["em++","-O2","-std=c++17","-I"+str(kit/"Source/FamilyApi/shinki-emu-abi/include"),
                    "-I"+str(bridge),"-I"+str(src/"libretro/libretro-common/include"),
                    bridge/"bridge.cpp",src/"shinki/producer.cpp",src/"libretro/psp.a",
                    target/"wasm32-unknown-emscripten/release/libshinki_emu_libretro.a",
                    bridge/"browser.cpp",src/"shinki/wasm_threads.cpp",
                    "-pthread","-sPTHREAD_POOL_SIZE=16","-sDEFAULT_PTHREAD_STACK_SIZE=8388608","-fexceptions","--no-entry",
                    "-sALLOW_MEMORY_GROWTH=1","-sINITIAL_MEMORY=536870912",
                    "-sSTACK_SIZE=4194304","-sMODULARIZE=1","-sEXPORT_ES6=1","-sEXPORT_NAME=createCore",
                    "-sEXPORTED_RUNTIME_METHODS=FS,HEAPU8","-sEXPORTED_FUNCTIONS=_malloc,_free",
                    "-sUSE_ZLIB=1","--embed-file",str(src/"assets")+"@/system/PPSSPP",
                    "-o",out/"core.mjs"],check=True)
    # Emscripten 6.0.6 can get a synchronous not-equal result from waitAsync.
    # Its generated mailbox handler must schedule the next check in that case.
    js = (out/"core.mjs").read_text("utf8")
    js = js.replace("wait.value.then(checkMailbox)", "if(wait.async)wait.value.then(checkMailbox);else queueMicrotask(checkMailbox)")
    (out/"core.mjs").write_text(js,"utf8")
    # Blob-loaded Manager glue is also the pthread worker module.
    js = js.replace('new URL("core.mjs", import.meta.url)', 'new URL(import.meta.url)')
    js = js.replace('new URL("core.mjs",import.meta.url)', 'new URL(import.meta.url)')
    js = js.replace("export default createCore;","")
    js += "\n"+(kit/"Source/SDK/shinki-emu-browser/bindings.js").read_text("utf8")
    js += "\n"+(bridge/"bindings.js").read_text("utf8")
    (out/"core.js").write_text(js,"utf8")
    shutil.copyfile(out/"core.wasm",out/"core_bg.wasm")
