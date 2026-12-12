#include "pslook/wallpaper_source.hpp"

#include <filesystem>
#include <fstream>
#include <system_error>

namespace pslook {

WallpaperProbe probe_wallpaper(const std::string& path) {
    std::error_code ec;
    const std::filesystem::file_status status = std::filesystem::status(path, ec);

    if (ec) {
        if (ec == std::errc::no_such_file_or_directory) {
            return {WallpaperState::missing, path};
        }
        return {WallpaperState::filesystem_error, path};
    }

    if (!std::filesystem::exists(status)) {
        return {WallpaperState::missing, path};
    }

    if (!std::filesystem::is_regular_file(status)) {
        return {WallpaperState::not_regular_file, path};
    }

    std::ifstream input(path, std::ios::binary);
    if (!input.is_open()) {
        return {WallpaperState::unreadable, path};
    }

    return {WallpaperState::ready, path};
}

WallpaperProbe probe_default_wallpaper() {
    return probe_wallpaper(kDefaultWallpaperPath);
}

} // namespace pslook
