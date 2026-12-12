#include "pslook/wallpaper_library.hpp"
#include <algorithm>
#include <utility>
#include <random>
namespace pslook {
bool WallpaperLibrary::add(WallpaperItem item) { if(item.id.empty()||item.path.empty()) return false; if(std::any_of(items_.begin(),items_.end(),[&](const auto& x){return x.id==item.id;})) return false; items_.push_back(std::move(item)); return true; }
bool WallpaperLibrary::remove(const std::string& id) { auto it=std::find_if(items_.begin(),items_.end(),[&](const auto& x){return x.id==id;}); if(it==items_.end()) return false; auto i=static_cast<std::size_t>(std::distance(items_.begin(),it)); items_.erase(it); if(items_.empty()) current_=0; else if(i<current_) --current_; else if(current_>=items_.size()) current_=items_.size()-1; return true; }
bool WallpaperLibrary::select(const std::string& id) { auto it=std::find_if(items_.begin(),items_.end(),[&](const auto& x){return x.id==id;}); if(it==items_.end()) return false; current_=static_cast<std::size_t>(std::distance(items_.begin(),it)); return true; }
bool WallpaperLibrary::next() { if(items_.empty()) return false; if(shuffle_&&items_.size()>1){std::uniform_int_distribution<std::size_t> pick(0,items_.size()-2);auto n=pick(rng_);if(n>=current_)++n;current_=n;return true;} if(current_+1<items_.size()){++current_;return true;} if(repeat_==RepeatMode::all){current_=0;return true;} return repeat_==RepeatMode::one; }
bool WallpaperLibrary::previous() { if(items_.empty()) return false; if(current_>0){--current_;return true;} if(repeat_==RepeatMode::all){current_=items_.size()-1;return true;} return repeat_==RepeatMode::one; }
void WallpaperLibrary::set_repeat(RepeatMode m) noexcept {repeat_=m;} void WallpaperLibrary::set_shuffle(bool v) noexcept {shuffle_=v;} bool WallpaperLibrary::shuffle() const noexcept{return shuffle_;} RepeatMode WallpaperLibrary::repeat() const noexcept{return repeat_;} const WallpaperItem* WallpaperLibrary::current() const noexcept{return items_.empty()?nullptr:&items_[current_];} const std::vector<WallpaperItem>& WallpaperLibrary::items() const noexcept{return items_;} std::size_t WallpaperLibrary::current_index() const noexcept{return current_;}
}
