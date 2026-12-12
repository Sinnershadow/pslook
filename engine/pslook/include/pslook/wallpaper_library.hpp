#pragma once
#include <cstddef>
#include <string>
#include <random>
#include <vector>
namespace pslook {
enum class RepeatMode { off, one, all };
struct WallpaperItem { std::string id; std::string path; std::string title; };
class WallpaperLibrary {
public:
 bool add(WallpaperItem item); bool remove(const std::string& id); bool select(const std::string& id); bool next(); bool previous();
 void set_repeat(RepeatMode mode) noexcept; void set_shuffle(bool enabled) noexcept;
 [[nodiscard]] bool shuffle() const noexcept; [[nodiscard]] RepeatMode repeat() const noexcept;
 [[nodiscard]] const WallpaperItem* current() const noexcept; [[nodiscard]] const std::vector<WallpaperItem>& items() const noexcept; [[nodiscard]] std::size_t current_index() const noexcept;
private: std::vector<WallpaperItem> items_; std::size_t current_{0}; RepeatMode repeat_{RepeatMode::all}; bool shuffle_{false}; std::mt19937 rng_{std::random_device{}()};
};
}
