#pragma once
#include "pslook/wallpaper_library.hpp"
#include <string>
namespace pslook {
enum class PlaybackState { empty, ready, playing, paused, stopped, error };
class PlaybackBackend { public: virtual ~PlaybackBackend()=default; virtual bool open(const WallpaperItem&)=0; virtual bool start()=0; virtual void pause()=0; virtual void stop()=0; };
class PlaybackController {
public: explicit PlaybackController(PlaybackBackend&) noexcept; bool load(const WallpaperItem&); bool play(); bool pause(); bool stop(); bool restart();
 [[nodiscard]] PlaybackState state() const noexcept; [[nodiscard]] const std::string& last_error() const noexcept; [[nodiscard]] const WallpaperItem* loaded_item() const noexcept;
private: PlaybackBackend& backend_; WallpaperItem loaded_{}; bool has_item_{false}; PlaybackState state_{PlaybackState::empty}; std::string error_;
};
}
