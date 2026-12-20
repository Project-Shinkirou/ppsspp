// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <windows.h>
#include <cstring>
#include <string>
#include "hle_observer.hpp"

namespace psp_caption {
class Strings {
    std::string candidate;
    unsigned calls = 0, priority = 0;
    bool enabled = false, ambiguous = false;

    static std::string decode(const unsigned char *p, unsigned size, ShinkiEncoding enc) {
        wchar_t text[512];
        int n = 0;
        if (enc == ShinkiEncoding::UTF16) {
            while (unsigned(n * 2 + 1) < size && n < 512) {
                text[n] = wchar_t(p[n*2] | (unsigned(p[n*2+1]) << 8));
                if (!text[n]) break;
                ++n;
            }
            if (unsigned(n * 2 + 1) >= size || n == 512) return {};
        } else {
            const auto *end = static_cast<const unsigned char *>(std::memchr(p, 0, size));
            if (!end || end == p) return {};
            auto convert = [&](UINT cp) {
                return MultiByteToWideChar(cp, MB_ERR_INVALID_CHARS,
                    reinterpret_cast<const char *>(p), int(end-p), text, 512);
            };
            if (enc != ShinkiEncoding::SJIS) n = convert(CP_UTF8);
            if (!n && enc != ShinkiEncoding::UTF8) n = convert(932);
        }
        if (n < 3) return {};
        unsigned cjk = 0, letters = 0;
        bool space = false;
        for (int i = 0; i < n; ++i) {
            wchar_t c = text[i];
            if ((c < 32 && c != 10 && c != 13) || c == 127 || c == '/' ||
                c == 92 || c == '@' || c == '%' || c == '=' || c == 0xfffd) return {};
            if ((c >= 0x3041 && c <= 0x30ff) || (c >= 0x4e00 && c <= 0x9fff) ||
                (c >= 0xac00 && c <= 0xd7a3)) ++cjk;
            if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) ++letters;
            if (c == ' ') space = true;
        }
        if (cjk < 2 && !(letters >= 6 && space)) return {};
        char out[1536];
        int len = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text, n,
                                      out, sizeof(out), nullptr, nullptr);
        return std::string(out, len);
    }

public:
    void reset(bool active) { *this = Strings{}; enabled = active; }

    void observe(const unsigned char *data, unsigned size, ShinkiEncoding enc) {
        if (!enabled || !data || !size || size > 1024 || calls >= 128) return;
        ++calls;
        auto line = decode(data, size, enc);
        if (line.empty()) return;
        const unsigned rank = enc == ShinkiEncoding::Auto ? 1 : 2;
        if (rank < priority) return;
        if (rank > priority) {
            candidate = std::move(line);
            priority = rank;
            ambiguous = false;
        } else if (line.compare(0, candidate.size(), candidate) == 0) {
            candidate = std::move(line);
        } else if (candidate.compare(0, line.size(), line) != 0) {
            ambiguous = true;
        }
    }

    std::string take() {
        std::string result;
        if (!ambiguous) result.swap(candidate);
        candidate.clear();
        calls = priority = 0;
        ambiguous = false;
        return result;
    }
};
}
