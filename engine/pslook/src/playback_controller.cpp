#include "pslook/playback_controller.hpp"
namespace pslook {
PlaybackController::PlaybackController(PlaybackBackend& b) noexcept:backend_(b){}
bool PlaybackController::load(const WallpaperItem& i){if(i.path.empty()){error_="Wallpaper path is empty";state_=PlaybackState::error;return false;}backend_.stop();if(!backend_.open(i)){error_="Backend could not open wallpaper";state_=PlaybackState::error;has_item_=false;return false;}loaded_=i;has_item_=true;error_.clear();state_=PlaybackState::ready;return true;}
bool PlaybackController::play(){if(!has_item_){error_="No wallpaper loaded";state_=PlaybackState::error;return false;}if(!backend_.start()){error_="Backend failed to start";state_=PlaybackState::error;return false;}error_.clear();state_=PlaybackState::playing;return true;}
bool PlaybackController::pause(){if(state_!=PlaybackState::playing)return false;backend_.pause();state_=PlaybackState::paused;return true;}
bool PlaybackController::stop(){if(!has_item_)return false;backend_.stop();state_=PlaybackState::stopped;return true;}
bool PlaybackController::restart(){if(!has_item_)return false;backend_.stop();if(!backend_.start()){error_="Backend failed to restart";state_=PlaybackState::error;return false;}error_.clear();state_=PlaybackState::playing;return true;}
PlaybackState PlaybackController::state()const noexcept{return state_;}const std::string& PlaybackController::last_error()const noexcept{return error_;}const WallpaperItem* PlaybackController::loaded_item()const noexcept{return has_item_?&loaded_:nullptr;}
}
