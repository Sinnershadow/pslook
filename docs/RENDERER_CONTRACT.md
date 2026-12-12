# Native Home background renderer contract

The intended visual result is a moving wallpaper **behind the PS5 Home icons**. A fullscreen video app or a floating overlay does not satisfy this requirement.

The portable core defines `HomeBackgroundBackend` as a narrow boundary that accepts decoded RGBA frames. A real PS5 adapter is not included yet.

Before implementing an adapter, the project must establish a supported and compatible interface that can:
- present a background layer beneath Home icon/tile content,
- preserve normal Home navigation and focus behavior,
- start and stop safely across Home/game lifecycle transitions,
- avoid replacing the Home UI with a fullscreen player.

An ELF loader starts an ELF; it does not itself provide this rendering interface. The backend must not claim success by drawing an ordinary foreground overlay or by launching a fullscreen player.

The media decoder/audio backend is also not implemented. The current portable core only checks whether the fixed MP4 path exists and is readable.
