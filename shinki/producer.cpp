#ifndef SHINKI_VERSION
#define SHINKI_VERSION "0.1.0-local.native"
#endif
// SPDX-License-Identifier: GPL-2.0-or-later
// The standard libretro frontend owns scheduling and presentation.
#define WIN32_LEAN_AND_MEAN
#ifdef _WIN32
#include <windows.h>
#elif !defined(__EMSCRIPTEN__)
#include <dlfcn.h>
#endif
#include <shinki_emu.h>
static_assert(ShinkiEmuCORE_LAYOUT == 0x53484b4900040002ULL, "CoreKit v4 layout 2 required");

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <cstring>
#include "bridge.hpp"
#include "caption.hpp"
#include "hle_text.hpp"
#include "mirrored_text.hpp"

namespace {
psp_caption::Collector captions;
psp_caption::Strings strings;
bool fontDraw = false;
psp_caption::MirroredText mirrored;
bool useFallback = false;
}

void shinkiString(const unsigned char *data, unsigned size, ShinkiEncoding enc) {
    strings.observe(data, size, enc);
}

void shinkiFontGlyph(unsigned code, unsigned surface, int x, int y) {
    if (useFallback) mirrored.reset();
    useFallback = false;
    fontDraw = true;
    captions.glyph(code, surface, x, y);
}

namespace {
namespace fs = std::filesystem;
const retro_variable defaults[] = {
#if defined(__APPLE__) || defined(__EMSCRIPTEN__) || defined(__OHOS__)
    {"ppsspp_cpu_core", "Interpreter"},
#endif
    {"ppsspp_backend", "none"},
    {"ppsspp_software_rendering", "enabled"},
    {nullptr, nullptr},
};

fs::path module_directory() {
#if defined(__EMSCRIPTEN__)
    return "/";
#elif defined(_WIN32)
    HMODULE module = nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS |
                            GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                            reinterpret_cast<LPCWSTR>(&defaults), &module))
        return {};
    wchar_t buffer[32768];
    auto n = GetModuleFileNameW(module, buffer, 32768);
    if (!n || n == 32768) return {};
    return fs::path(buffer).parent_path();
#else
    Dl_info info{};
    if (!dladdr(static_cast<const void *>(&defaults), &info) || !info.dli_fname)
        return {};
    return fs::u8path(info.dli_fname).parent_path();
#endif
}

bool prepareSystem(RetroGame *game) {
    auto base = module_directory();
    if (base.empty()) return false;
    auto system = base / "system";
    if (!fs::exists(system)) system = base / "Resources" / "system";
#if defined(__APPLE__)
    if (!fs::exists(system)) system = base.parent_path().parent_path() / "cores" / "ppsspp" / "Resources" / "system";
#endif
    if (!fs::is_regular_file(system / "PPSSPP" / "compat.ini")) return false;
    game->system = system.u8string();
    return true;
}

bool media(const RetroMedia &image, RetroGame *game) {
    auto ext = fs::u8path(image.name).extension().u8string();
    std::transform(ext.begin(), ext.end(), ext.begin(),
        [](unsigned char c) { return char(std::tolower(c)); });
    char header[40];
    if (ext == ".iso") {
        if (image.length < 0x8800 || !image.read(0x8000, header, sizeof(header)) ||
            std::memcmp(header, "\x01" "CD001\x01", 7) ||
            std::memcmp(header + 8, "PSP GAME", 8)) return false;
    } else if (!image.read(0, header, sizeof(header)) ||
               !((ext == ".cso" && !std::memcmp(header, "CISO", 4)) ||
                 (ext == ".chd" && !std::memcmp(header, "MComprHD", 8)) ||
                 (ext == ".pbp" && !std::memcmp(header, "\0PBP", 4)))) {
        return false;
    }
    return !game || prepareSystem(game);
}

bool directory(RetroTree &tree, RetroGame *game) {
    RetroMedia boot;
    if (tree.find("PSP_GAME/SYSDIR/EBOOT.BIN", boot)) {
        uint8_t header[20];
        if (boot.directory || !boot.read(0, header, sizeof(header))) return false;
        if (std::memcmp(header, "~PSP", 4) &&
            (std::memcmp(header, "\x7f" "ELF", 4) || header[18] != 8 || header[19] != 0))
            return false;
        tree.launch.clear();
        return !game || prepareSystem(game);
    }
    RetroTree::Entries files;
    if (!tree.list("", files)) return false;
    const RetroMedia *selected = nullptr;
    for (const auto &file : files) {
        if (file.directory || !media(file, nullptr)) continue;
        if (selected) return false;
        selected = &file;
    }
    if (!selected) return false;
    tree.launch = selected->name;
    return !game || prepareSystem(game);
}

bool resolve(const std::string &root, RetroGame *game, bool prepare) {
    const auto selected = fs::u8path(root);
    const bool image = fs::is_regular_file(selected);
    const auto dir = image ? selected.parent_path() : selected;
    fs::path content;
    if (image) {
        auto ext = selected.extension().u8string();
        std::transform(ext.begin(), ext.end(), ext.begin(),
            [](unsigned char c) { return char(std::tolower(c)); });
        if (fs::is_symlink(selected)) return false;
        std::ifstream input(selected, std::ios::binary);
        if (ext == ".iso") {
            char volume[2048];
            if (!input.seekg(0x8000).read(volume, sizeof(volume)) ||
                std::memcmp(volume, "\x01" "CD001\x01", 7) ||
                std::memcmp(volume + 8, "PSP GAME", 8)) return false;
        } else {
            // The host verifies the decoded UMD or PBP section table.
            // Recheck the selected container without enumerating siblings.
            char header[40];
            if (!input.read(header, sizeof(header))) return false;
            if (!((ext == ".cso" && !std::memcmp(header, "CISO", 4)) ||
                  (ext == ".chd" && !std::memcmp(header, "MComprHD", 8)) ||
                  (ext == ".pbp" && !std::memcmp(header, "\0PBP", 4)))) return false;
        }
        content = selected;
    } else {
        if (!fs::is_directory(dir)) return false;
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
    }
    if (content.empty()) return false;
    if (!prepare) return true;
    if (!prepareSystem(game)) return false;
    const auto saves = dir / ".shinki" / "ppsspp";
    for (const auto &p : {dir / ".shinki", saves}) {
        if (fs::is_symlink(p)) return false;
        fs::create_directory(p);
    }
    game->content = content.u8string();
    game->save = saves.u8string();
    return true;
}
void installHook(void (*sink)(const char *)) {
    mirrored.reset();
    useFallback = sink != nullptr;
    fontDraw = false;
    strings.reset(sink != nullptr);
    captions.reset(sink != nullptr);
}

void flushHook() {
    auto text = strings.take();
    captions.flush();
    const bool drawn = fontDraw;
    fontDraw = false;
    if (!drawn && !text.empty()) {
        shinki_retro_redraw(text);
        return;
    }
    if (useFallback)
        mirrored.poll(static_cast<const unsigned char *>(retro_get_memory_data(RETRO_MEMORY_SYSTEM_RAM)),
                      retro_get_memory_size(RETRO_MEMORY_SYSTEM_RAM));
}
} // namespace

const RetroProducer producer = {"psp", "ppsspp", "PPSSPP", "Sony PSP",
    "psp-umd", resolve, installHook, flushHook, SHINKI_VERSION, defaults, false, media, false, directory};
