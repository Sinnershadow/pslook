#include "pslook/wallpaper_source.hpp"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

namespace {

int failures = 0;

void expect(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "FAIL: " << message << '\n';
        ++failures;
    }
}

} // namespace

int main() {
    using pslook::WallpaperState;

    expect(std::string(pslook::kDefaultWallpaperPath) == "/data/wallpaper/1.mp4",
           "default path must be /data/wallpaper/1.mp4");

    const std::filesystem::path temp =
        std::filesystem::temp_directory_path() / "pslook-wallpaper-source-test";
    std::error_code ec;
    std::filesystem::remove_all(temp, ec);
    std::filesystem::create_directories(temp, ec);

    const auto missing = pslook::probe_wallpaper((temp / "missing.mp4").string());
    expect(missing.state == WallpaperState::missing, "missing media is reported");

    const auto directory = pslook::probe_wallpaper(temp.string());
    expect(directory.state == WallpaperState::not_regular_file,
           "directory is not accepted as a video file");

    const std::filesystem::path video = temp / "1.mp4";
    {
        std::ofstream output(video, std::ios::binary);
        output << "test";
    }

    const auto present = pslook::probe_wallpaper(video.string());
    expect(present.ready(), "readable regular file is accepted");
    expect(present.path == video.string(), "probe preserves the selected path");

    std::filesystem::remove_all(temp, ec);

    if (failures != 0) {
        std::cerr << failures << " test(s) failed\n";
        return 1;
    }

    std::cout << "PSLook core tests passed\n";
    return 0;
}
