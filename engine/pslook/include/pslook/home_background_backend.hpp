#pragma once

#include <cstddef>
#include <cstdint>

namespace pslook {

// Platform adapter contract only. No PS5 implementation is included yet.
// A future adapter must use a supported Home-background rendering interface
// and place decoded frames behind the Home icons (not in an overlay).
class HomeBackgroundBackend {
public:
    virtual ~HomeBackgroundBackend() = default;

    [[nodiscard]] virtual bool initialize() = 0;

    // Receives one decoded RGBA frame. The backend owns presentation timing.
    [[nodiscard]] virtual bool present_rgba_frame(
        const std::uint8_t* pixels,
        std::size_t width,
        std::size_t height,
        std::size_t stride_bytes) = 0;

    virtual void shutdown() noexcept = 0;
};

} // namespace pslook
