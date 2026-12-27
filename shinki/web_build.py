"""Build a local CoreKit Web producer with Emscripten."""
import os, shutil, subprocess, tempfile
from web_glue import assemble
from pathlib import Path

root = Path(__file__).resolve().parents[1]
kit = Path(os.environ.get("SHINKI_COREKIT_ROOT", root.parent / "CoreKit")).resolve()
bridge = kit / "Source/SDK/shinki-emu-libretro"
out = root / "shinki/out/web"
out.mkdir(parents=True, exist_ok=True)
with tempfile.TemporaryDirectory() as tmp:
    src = Path(tmp)/"src"
    shutil.copytree(root,src,ignore=shutil.ignore_patterns(".git","target","out","*.o","*.obj","*.a","*.lib","*.dll","*.pdb"))
    subprocess.run(["make","-j"+os.getenv("JOBS","2"),"-f","Makefile","-f","../shinki/adapter.mk",
                    "GIT_VERSION="+subprocess.check_output(["git","rev-parse","--short","HEAD"],cwd=root,text=True).strip(),"SHINKI_ENGINE_ONLY=1","platform=emscripten","TARGET_ARCH=wasm32",
                    "WITH_DYNAREC=0","TARGET=psp.a","CC=emcc","CXX=em++","AR=emar",
                    "PLATCFLAGS=-DSHINKI_WASM -DNO_MMAP -fexceptions -pthread -Wno-error=implicit-function-declaration -Wno-error=incompatible-pointer-types"],
                   cwd=src/"libretro",check=True)
    subprocess.run(["em++",'-DSHINKI_VERSION="'+os.environ["SHINKI_CORE_VERSION"]+'"',"-O2","-std=c++17","-I"+str(kit/"Source/FamilyApi/shinki-emu-abi/include"),
                    "-I"+str(bridge),"-I"+str(src/"libretro/libretro-common/include"),
                    bridge/"bridge.cpp",src/"shinki/producer.cpp",src/"libretro/psp.a",
                    bridge/"browser.cpp",src/"shinki/wasm_threads.cpp",
                    "-pthread","-sPTHREAD_POOL_SIZE=16","-sDEFAULT_PTHREAD_STACK_SIZE=8388608","-fexceptions","--no-entry",
                    "-sALLOW_MEMORY_GROWTH=1","-sINITIAL_MEMORY=536870912",
                    "-sSTACK_SIZE=4194304","-sMODULARIZE=1","-sEXPORT_ES6=1","-sEXPORT_NAME=createCore",
                    "-sEXPORTED_RUNTIME_METHODS=FS,HEAPU8,UTF8ToString,wasmMemory","-sEXPORTED_FUNCTIONS=_malloc,_free",
                    "-sUSE_ZLIB=1","--embed-file",str(src/"assets")+"@/system/PPSSPP",
                    "-o",out/"core.mjs"],check=True)
    js = assemble((out/"core.mjs").read_text("utf8"), kit/"Source/SDK")
    (out/"core.js").write_text(js, "utf8")
    shutil.copyfile(out/"core.wasm", out/"core_bg.wasm")
