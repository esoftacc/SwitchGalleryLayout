# Switch Gallery

[Русская версия](README.md)

Switch Gallery is a fullscreen viewer for Nintendo Switch Album screenshots. Open it from Tesla Menu or Ultrahand Overlay while a game or app is running.

The gallery opens on your newest screenshot and combines up to 1,000 recent Album entries from system memory and microSD into one timeline. Screenshots keep their original aspect ratio. Video entries are shown as placeholders. The interface follows the console language where a translation is available.

## Install

1. Make sure Atmosphère and either Tesla Menu or Ultrahand Overlay are working on your Switch.
2. Download `SwitchGallery-v0.4.1.zip` from the [v0.4.1 release](https://github.com/esoftacc/SwitchGalleryLayout/releases/tag/v0.4.1) and extract it to the root of your microSD card. The overlay belongs at `/switch/.overlays/SwitchGallery.ovl`.
3. Open the overlay menu and select **Switch Gallery**.

## Controls

| Button | Action |
| --- | --- |
| Left on the D-pad or left stick | Go to the previous, older entry. |
| Right on the D-pad or left stick | Go to the next, newer entry. |
| Y | Show or hide the controls and position counter. |
| B | Close the gallery. |

The viewer supports JPEG screenshots up to 704 KiB and 1280 × 720 pixels, including portrait images up to 720 × 1280 pixels.

## Build

Install devkitPro with devkitA64 r30 and libnx 4.12.0, plus Make, CMake, `curl`, `tar`, `patch` and `shasum`. Packaging also requires `zip`. Set `DEVKITPRO` if devkitPro is installed somewhere other than `/opt/devkitpro`.

```sh
make          # Builds SwitchGallery.ovl
make package  # Creates build/SwitchGallery-v0.4.1.zip
```

The Makefile pins libtesla and libjpeg-turbo and applies the fullscreen patch. The release includes a source archive with both pinned dependency archives preloaded.

## License

Copyright (C) 2026 esoftacc. Switch Gallery is licensed under GNU GPL version 2 or, at your option, any later version. See [LICENSE](LICENSE). The release ZIP includes the dependency license notices.

This software is based in part on the work of the Independent JPEG Group.
