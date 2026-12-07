#pragma once

#include <cstddef>
#include <cstdint>
#include <span>

struct GalleryFrame {
    static constexpr int Width = 832;
    static constexpr int Height = 468;
    static constexpr int BlockHeight = 128;
    static constexpr int AlignedHeight = (Height + BlockHeight - 1) / BlockHeight * BlockHeight;
    static_assert(Width % 32 == 0);

    static constexpr int PixelCount = Width * AlignedHeight;

    static constexpr std::size_t pixelOffset(int x, int y) {
        // Tegra block-linear RGBA4444, 32 pixels per GOB row and sixteen GOBs per block.
        const int block = (y / BlockHeight) * (Width / 32) + x / 32;
        const int gob = (y % BlockHeight) / 8;
        const int sector = (x % 32 / 16) * 128 + (y % 8 / 2) * 32 + (x % 16 / 8) * 16;
        return block * 4096 + gob * 256 + sector + (y % 2) * 8 + x % 8;
    }
};

using GalleryPixels = std::span<std::uint16_t, GalleryFrame::PixelCount>;
