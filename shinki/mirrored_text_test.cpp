// SPDX-License-Identifier: GPL-2.0-or-later
#include <cassert>
#include <string>
static std::string cue;
static int events = 0;
void shinki_retro_redraw(const std::string &text) {
    cue = text;
    ++events;
}
#include "mirrored_text.hpp"

int main() {
    for (size_t offset : {64u, 256u, 1020u}) {
        psp_caption::MirroredText probe;
        std::vector<unsigned char> ram(4096);
        auto step = [&] {
            for (int i = 0; i < 6; ++i) probe.poll(ram.data(), ram.size());
        };
        events = 0;
        step();
        const char line[] = "\x82\xa0\x82\xa2\x82\xa4\x82\xa6";
        std::memcpy(&ram[offset], line, sizeof(line));
        step();
        assert(events == 0);
        std::memcpy(&ram[offset + 2048], line, sizeof(line));
        step();
        assert(events == 0);
        ram.assign(4096, 0);
        step();
        // Identical surrounding data is characteristic of a bulk copy.
        for (size_t pos : {offset, offset + 2048})
            std::memcpy(&ram[pos], line, sizeof(line));
        step();
        assert(events == 0);
        ram.assign(4096, 0);
        step();
        // Simultaneous matches are ambiguous.
        for (size_t pos : {64u, 1088u, 2112u}) {
            ram[pos - 4] = static_cast<unsigned char>(pos / 1024);
            std::memcpy(&ram[pos], line, sizeof(line));
        }
        step();
        assert(events == 0);
        ram.assign(4096, 0);
        step();
        ram[offset - 4] = 1;
        for (size_t pos : {offset, offset + 2048})
            std::memcpy(&ram[pos], line, sizeof(line));
        step();
        step();
        assert(events == 1 && cue == u8"あいうえ");
        ram[offset] = 0;
        step();
        step();
        assert(events == 2 && cue.empty());
        for (int i = 0; i < 120; ++i) step();
        ram[offset] = 0x82;
        step();
        assert(events == 3 && cue == u8"あいうえ");
        probe.reset();
        step();
        assert(events == 3);
    }
}
