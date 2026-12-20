// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <windows.h>
#include <map>
#include <string>
#include <utility>
#include "bridge.hpp"

namespace psp_caption {
// Called on the libretro emulation thread. Only actual foreground draws
// enter this collector. Width queries, font metrics and shadows do not.
class Collector {
    using Position = std::pair<int, int>;
    using Surface = std::map<Position, wchar_t>;
    std::map<unsigned, Surface> surfaces;
    unsigned count = 0;
    unsigned idle = 0;
    bool enabled = false;
    std::wstring draft;
    Position tail{};
    unsigned target = 0;

    void present() {
        char bytes[4096 * 3];
        const int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS,
            draft.data(), int(draft.size()), bytes, sizeof(bytes), nullptr, nullptr);
        if (n) shinki_retro_redraw(std::string(bytes, n));
    }

public:
    void reset(bool active) {
        surfaces.clear();
        count = idle = 0;
        draft.clear();
        tail = {};
        target = 0;
        enabled = active;
    }

    void glyph(unsigned code, unsigned surface, int x, int y) {
        if (!enabled || count >= 4096 || code < 32 || code > 0xfffd ||
            (code >= 0xd800 && code <= 0xdfff) || (code >= 127 && code < 160))
            return;
        ++count;
        surfaces[surface][{y, x}] = wchar_t(code);
    }

    void flush() {
        if (!enabled) return;
        if (!count) {
            if (idle < 10) ++idle;
            return;
        }
        // Pick the largest text surface instead of mixing unrelated layers.
        auto best = surfaces.begin();
        for (auto it = surfaces.begin(); it != surfaces.end(); ++it)
            if (it->second.size() > best->second.size()) best = it;
        const auto first = best->second.begin()->first;
        const auto last = best->second.rbegin()->first;
        const auto surface = best->first;
        std::wstring frame;
        int row = 0;
        for (const auto &item : best->second) {
            if (!frame.empty() && row != item.first.first) frame += L'\n';
            row = item.first.first;
            frame += item.second;
        }
        surfaces.clear();
        count = 0;
        // Use coordinates, not glyph equality, to distinguish a repeated
        // character from a redraw of the previous cell.
        if (!draft.empty() && idle < 10 && target == surface &&
            first > tail && frame.size() == 1 && draft.size() < 4095) {
            if (first.first != tail.first) draft += L'\n';
            draft += frame;
        } else if (target == surface && first == tail && frame.size() == 1 &&
                   !draft.empty() && idle < 10 && draft.back() == frame.front()) {
            idle = 0;
            return;
        } else {
            draft = frame.substr(0, 4096);
        }
        tail = last;
        target = surface;
        idle = 0;
        if (draft.find_first_not_of(L" \n\u3000") == std::wstring::npos) {
            shinki_retro_redraw({});
            return;
        }
        present();
    }
};
}
