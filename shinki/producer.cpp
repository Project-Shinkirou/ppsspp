// SPDX-License-Identifier: GPL-2.0-or-later
// The standard libretro frontend owns scheduling and presentation.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <algorithm>
#include <cctype>
#include <filesystem>
#include "bridge.hpp"
#include "Core/ELF/ParamSFO.h"
#include "Core/System.h"
#include <cstring>

namespace {
namespace fs = std::filesystem;
const retro_variable defaults[] = {
    {"ppsspp_backend", "none"},
    {"ppsspp_software_rendering", "enabled"},
    {nullptr, nullptr},
};

fs::path module_directory() {
    HMODULE module = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(&defaults), &module))
        return {};
    wchar_t buffer[32768];
    auto n = GetModuleFileNameW(module, buffer, 32768);
    if (!n || n == 32768) return {};
    return fs::path(buffer).parent_path();
}

bool resolve(const std::string &root, RetroGame *game, bool prepare) {
    const auto dir = fs::u8path(root);
    if (!fs::is_directory(dir)) return false;
    fs::path content;
    // The desktop ISO importer returns the directory containing PSP_GAME.
    const auto disc = dir / "PSP_GAME";
    const auto sys = disc / "SYSDIR";
    const auto boot = sys / "EBOOT.BIN";
    if (!fs::is_symlink(disc) && !fs::is_symlink(sys) &&
        !fs::is_symlink(boot) && fs::is_regular_file(boot))
        content = dir;
    for (const auto &entry : fs::directory_iterator(dir)) {
        if (!entry.is_regular_file() || entry.is_symlink()) continue;
        auto ext = entry.path().extension().u8string();
        std::transform(ext.begin(), ext.end(), ext.begin(),
            [](unsigned char c) { return char(std::tolower(c)); });
        if (ext != ".iso" && ext != ".cso" && ext != ".pbp" && ext != ".chd"
            && ext != ".elf" && ext != ".prx") continue;
        if (!content.empty()) return false;
        content = entry.path();
    }
    if (content.empty()) return false;
    if (!prepare) return true;
    auto base = module_directory();
    if (base.empty()) return false;
    const auto system = base / "system";
    if (!fs::is_regular_file(system / "PPSSPP" / "compat.ini")) return false;
    const auto saves = dir / ".shinki" / "ppsspp";
    for (const auto &p : {dir / ".shinki", saves}) {
        if (fs::is_symlink(p)) return false;
        fs::create_directory(p);
    }
    game->content = content.u8string();
    game->system = system.u8string();
    game->save = saves.u8string();
    return true;
}
// ULJM05437 (Japanese Premium Edition). Only read the displayed CP932
// buffer when it agrees with the VM's current line. The script archive and
// the backlog contain future or stale dialogue and must never be exported.
bool enabled = false;
std::string previous;

void installHook(void (*sink)(const char *)) {
    enabled = sink != nullptr;
    previous.clear();
}

std::string dialogue(const unsigned char *ram, size_t size) {
    constexpr size_t currentLine = 0x1175264, rendered = 0x11b121c;
    constexpr int limit = 512;
    if (!ram || size < rendered + limit) return {};
    const auto *src = reinterpret_cast<const char *>(ram + rendered);
    const auto *end = static_cast<const char *>(std::memchr(src, 0, limit));
    if (!end || end == src || std::memcmp(src, ram + currentLine, end - src + 1))
        return {};
    wchar_t chars[limit];
    const int count = MultiByteToWideChar(932, MB_ERR_INVALID_CHARS, src,
                                          int(end - src), chars, limit);
    if (!count) return {};
    for (int i = 0; i < count; ++i) {
        if (chars[i] == 13) chars[i] = 10;
        if (chars[i] < 32 && chars[i] != 10) return {};
    }
    char bytes[limit * 3];
    const int n = WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, chars,
                                       count, bytes, sizeof(bytes), nullptr, nullptr);
    return std::string(bytes, n);
}

void flushHook() {
    if (!enabled) return;
    std::string text;
    if (g_paramSFO.GetDiscID() == "ULJM05437") {
        const auto *ram = static_cast<const unsigned char *>(
            retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM));
        text = dialogue(ram, retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM));
    }
    if (text != previous) {
        shinki_retro_redraw(text);
        previous = std::move(text);
    }
}
} // namespace

const RetroProducer producer = {"psp", "ppsspp", "PPSSPP", "Sony PSP",
    "psp-umd", resolve, installHook, flushHook, "2.0.1-shinki-1", defaults, false};
