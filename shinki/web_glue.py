import json

def assemble(js, sdk):
    def change(source, old, new):
        if source.count(old) != 1:
            raise ValueError("Unexpected Emscripten or CoreKit glue: " + old)
        return source.replace(old, new)

    js = change(js, "wait.value.then(checkMailbox)",
                "if(wait.async)wait.value.then(checkMailbox);else queueMicrotask(checkMailbox)")
    js = change(js, "export default createCore;", "")
    # Manager releases the import URL before init. Keep a private worker module
    # scoped to the owning Worker, including Emscripten's pthread bootstrap.
    worker = 'new URL("core.mjs",import.meta.url)'
    js = change(js, worker, "pthreadURL")
    js += "\nconst pthreadURL=URL.createObjectURL(new Blob([" + json.dumps(js) + "],{type:'text/javascript'}));\n"
    host = (sdk/"shinki-emu-browser/bindings.js").read_text("utf8")
    # CoreKit exports the imported memory and copies shared frames for ImageData.
    # A pthread can grow memory before the JS runtime refreshes HEAPU8.
    host = change(host, "m.HEAPU8.buffer, p >>> 0,", "m.wasmMemory.buffer, p >>> 0,")
    audio = (sdk/"shinki-emu-libretro/bindings.js").read_text("utf8")
    audio = change(audio, "runtime.HEAPU8.buffer,p,", "runtime.wasmMemory.buffer,p>>>0,")
    return js + host + "\n" + audio
