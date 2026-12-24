// SPDX-License-Identifier: GPL-3.0-only
#pragma once
#include <cstddef>
#include <cstdint>
#include "shinki_emu.h"

#if defined(__EMSCRIPTEN__) || defined(_WIN32)
#include "encoding.hpp"
#else
extern "C" {
size_t shinki_retro_decode(bool cp932, const uint8_t *, size_t, char16_t *, size_t);
size_t shinki_retro_utf8(const char16_t *, size_t, char *, size_t);
}
#endif
