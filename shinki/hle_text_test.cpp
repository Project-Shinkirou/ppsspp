// SPDX-License-Identifier: GPL-2.0-or-later
#include "hle_text.hpp"
#include <cassert>

int main() {
    psp_caption::Strings strings;
    using E = ShinkiEncoding;
    auto feed = [&](const auto &raw, E encoding) {
        strings.observe(reinterpret_cast<const unsigned char *>(raw), sizeof(raw), encoding);
    };
    feed("Ignored when disabled", E::UTF8);
    assert(strings.take().empty());
    strings.reset(true);
    feed(u8"こんにちは", E::UTF8);
    feed(u"こんにちは", E::UTF16);
    assert(strings.take() == u8"こんにちは");
    feed("\x82\xa0\x82\xa2\x82\xa4", E::SJIS);
    assert(strings.take() == u8"あいう");
    feed("\x82\xa0\x82\xa2\x82\xa4", E::Auto);
    assert(strings.take() == u8"あいう");
    feed("Text copied", E::Auto);
    feed("Text copied twice", E::Auto);
    assert(strings.take() == "Text copied twice");
    feed("First unrelated input", E::Auto);
    feed("Second unrelated input", E::Auto);
    assert(strings.take().empty());
    feed("Ordinary dialogue", E::UTF8);
    feed("Unrelated library text", E::Auto);
    assert(strings.take() == "Ordinary dialogue");
    feed("ms0:/PSP/SAVEDATA/test file", E::Auto);
    feed("https://test.invalid/path", E::UTF8);
    feed("\xff\xff\xff", E::UTF8);
    const char raw[] = "No terminator";
    strings.observe(reinterpret_cast<const unsigned char *>(raw), sizeof(raw)-1, E::Auto);
    assert(strings.take().empty());
}
