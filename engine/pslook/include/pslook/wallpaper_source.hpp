#pragma once

#include <string>

namespace pslook {

inline constexpr char kDefaultWallpaperPath[] = "/data/wallpaper/1.mp4";

enum class WallpaperState {
    ready,
    missing,
    not_regular_file,
    unreadable,
    filesystem_error
};

struct WallpaperProbe {
    WallpaperState state;
    std::string path;

    [[nodiscard]] bool ready() const noexcept {
        return state == WallpaperState::ready;
    }
};

// Checks a supplied path. Kept separate so the host test suite can use a
// temporary file without changing the production path contract.
[[nodiscard]] WallpaperProbe probe_wallpaper(const std::string& path);

// Production entry point: always checks /data/wallpaper/1.mp4.
[[nodiscard]] WallpaperProbe probe_default_wallpaper();

} // namespace pslook
