// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <windows.h>
#include <algorithm>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

namespace psp_caption {
// Look for two independent, simultaneously updated copies of a short cue.
// Never treat a single resident script or a static text table as dialogue.
class MirroredText {
    using Byte = unsigned char;
    static constexpr Byte zeros[8] = {};
    static constexpr size_t limit = 512;
    std::vector<Byte> before;
    size_t capacity = 0;
    size_t left = 0, right = 0;
    unsigned tick = 0, misses = 0;
    std::string last;

    static std::string decode(const Byte *p, size_t n) {
        wchar_t w[limit];
        int count = MultiByteToWideChar(932, MB_ERR_INVALID_CHARS,
            reinterpret_cast<const char *>(p), int(n), w, limit);
        int kana = 0;
        for (int i = 0; i < count; ++i) {
            const auto c = w[i];
            if (c >= 0x3041 && c <= 0x30ff) ++kana;
            else if (!(c >= 0x4e00 && c <= 0x9fff) &&
                     !(c >= 0x3000 && c <= 0x303f) &&
                     !(c >= 0xff01 && c <= 0xff60) &&
                     !(c >= 32 && c < 127) && c != 10 && c != 13) return {};
        }
        if (kana < 2) return {};
        char out[limit * 3];
        int len = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, w, count,
                                      out, sizeof(out), nullptr, nullptr);
        return std::string(out, len);
    }

    static size_t length(const Byte *p, size_t size) {
        const auto *end = static_cast<const Byte *>(std::memchr(p, 0, std::min(size, limit)));
        return end ? size_t(end - p) : 0;
    }

    bool discover(const Byte *ram, size_t size) {
        std::unordered_map<std::string, size_t> seen;
        size_t matches = 0;
        for (size_t block = 0; block < size; block += 256) {
            size_t bytes = std::min(size - block, size_t(256));
            if (!std::memcmp(&before[block], ram + block, bytes)) continue;
            for (size_t i = block; i < block + bytes && size - i >= 9; i += 4) {
                // A newly populated, aligned string field. Require blank
                // storage before the write and padding after the terminator.
                if (i < 4 || ram[i] < 0x81 || ram[i] > 0x9f ||
                    ram[i-1] >= 0x20 || std::memcmp(&before[i], zeros, 8)) continue;
                size_t n = length(ram + i, size - i);
                if (n < 8 || size - i < n + 8 ||
                    std::memcmp(ram + i + n, zeros, 8)) continue;
                int kana = 0;
                for (size_t k = 0; k + 1 < n && kana < 2; ++k)
                    if ((ram[i+k] == 0x82 && ram[i+k+1] >= 0x9f) ||
                        (ram[i+k] == 0x83 && ram[i+k+1] >= 0x40)) ++kana;
                if (kana < 2 || decode(ram+i, n).empty()) continue;
                if (seen.size() >= 1024) return false;
                auto pair = seen.emplace(std::string(reinterpret_cast<const char *>(ram+i), n), i);
                if (pair.second || i - pair.first->second < limit) continue;
                // Two copies with identical surrounding data could be a
                // duplicated archive. Require one independent write context.
                const size_t other = pair.first->second;
                if (other < 32 || !std::memcmp(ram + i - 32, ram + other - 32, 32))
                    continue;
                if (++matches > 1) return false;
                left = pair.first->second;
                right = i;
            }
        }
        return matches == 1;
    }

public:
    void reset() { *this = MirroredText{}; }

    void poll(const Byte *ram, size_t size) {
        if (++tick % 6 || !ram || !size || size > 64 * 1024 * 1024) return;
        if (capacity != size) {
            if (!last.empty()) shinki_retro_redraw({});
            reset();
            capacity = size;
            before.assign(ram, ram + size);
            return;
        }
        if (left == right) {
            if (!discover(ram, size)) {
                left = right = 0;
                std::memcpy(before.data(), ram, size);
                return;
            }
            // Tracking only needs the two offsets, never retain a RAM copy.
            std::vector<Byte>().swap(before);
        }
        size_t n = length(ram + left, size - left);
        std::string text;
        if (n && n < size - right && !std::memcmp(ram + left, ram + right, n + 1))
            text = decode(ram + left, n);
        if (text.empty()) {
            // A fade or a long pause between pages does not invalidate the
            // two fields. Discard them on session/context reset instead.
            if (misses < 2) ++misses;
            if (misses == 2 && !last.empty()) {
                last.clear();
                shinki_retro_redraw({});
            }
            return;
        }
        misses = 0;
        if (text != last) {
            last = text;
            shinki_retro_redraw(text);
        }
    }
};
}
