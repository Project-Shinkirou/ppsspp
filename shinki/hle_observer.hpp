// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

enum class ShinkiEncoding { UTF8, UTF16, SJIS, Auto };
void shinkiString(const unsigned char *data, unsigned available, ShinkiEncoding encoding);

#ifdef SHINKI_STRING_CAPTURE
#include "Core/MemMap.h"
inline void shinkiObserve(u32 address, ShinkiEncoding encoding) {
    const u32 size = Memory::ClampValidSizeAt(address, 1024);
    if (size)
        shinkiString(Memory::GetPointerUnchecked(address), size, encoding);
}
#endif
