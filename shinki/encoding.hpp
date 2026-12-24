// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
EM_JS(int, shinki_retro_decode, (bool sjis, const unsigned char *src, int size, char16_t *dst, int limit), {
    try {
        const text = new TextDecoder(sjis ? "shift_jis" : "utf-8", { fatal:true, ignoreBOM:true }).decode(HEAPU8.slice(src,src+size));
        if (text.length > limit) return 0;
        for (let i=0; i<text.length; ++i) HEAPU16[(dst>>1)+i]=text.charCodeAt(i);
        return text.length;
    } catch { return 0; }
});
EM_JS(int, shinki_retro_utf8, (const char16_t *src, int size, char *dst, int limit), {
    try {
        const text = new TextDecoder("utf-16le", { fatal:true, ignoreBOM:true }).decode(HEAPU8.slice(src,src+2*size));
        const bytes = new TextEncoder().encode(text);
        if (bytes.length > limit) return 0;
        HEAPU8.set(bytes,dst);
        return bytes.length;
    } catch { return 0; }
});
#else
#include <windows.h>
inline int shinki_retro_decode(bool sjis, const unsigned char *src, int size, char16_t *dst, int limit) {
    return MultiByteToWideChar(sjis ? 932 : CP_UTF8, MB_ERR_INVALID_CHARS,
        reinterpret_cast<const char *>(src), size, reinterpret_cast<wchar_t *>(dst), limit);
}
inline int shinki_retro_utf8(const char16_t *src, int size, char *dst, int limit) {
    return WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
        reinterpret_cast<const wchar_t *>(src), size, dst, limit, nullptr, nullptr);
}
#endif
