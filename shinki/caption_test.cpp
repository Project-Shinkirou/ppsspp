// SPDX-License-Identifier: GPL-2.0-or-later
#include "caption.hpp"
#include <cassert>
static std::string cue;
void shinki_retro_redraw(const std::string &text) { cue = text; }

int main() {
    psp_caption::Collector c;
    c.reset(true);
    c.glyph('C', 1, 0, 64);
    c.glyph('B', 1, 64, 0);
    c.glyph('A', 1, 0, 0);
    c.glyph('B', 1, 64, 0);
    c.glyph('X', 2, 0, 0);
    c.flush();
    assert(cue == "AB\nC");
    c.glyph('C', 1, 64, 64);
    c.flush();
    assert(cue == "AB\nCC");
    c.glyph('C', 1, 64, 64);
    c.flush();
    assert(cue == "AB\nCC");
    for (int i = 0; i < 10; ++i) c.flush();
    c.glyph(0x65e5, 1, 128, 64);
    c.glyph(0xd800, 1, 192, 64);
    c.flush();
    assert(cue == u8"日");
    c.reset(false);
    c.glyph('Z', 1, 0, 0);
    c.flush();
    assert(cue == u8"日");
}
