#include "jpeg.hpp"

#include <algorithm>
#include <array>
#include <csetjmp>
#include <cstdio>

extern "C" {
#include <jpeglib.h>
#include <jerror.h>
#include <jmemsys.h>
}

namespace {

struct DecodeWorkspace {
    alignas(32) std::array<unsigned char, 160 * 1024> arena{};
    std::size_t used{};
    jpeg_decompress_struct decoder{};
    jpeg_error_mgr errors{};
    std::jmp_buf recovery;
    std::array<std::array<unsigned char, 1280 * 3>, 2> rows{};
};

DecodeWorkspace workspace;

[[noreturn]] void jpegFailure(j_common_ptr) {
    std::longjmp(workspace.recovery, 1);
}

void jpegWarning(j_common_ptr decoder, int level) {
    if (level < 0)
        jpegFailure(decoder);
}

void* allocate(std::size_t bytes) {
    const auto offset = (workspace.used + 31) & ~std::size_t{31};
    if (bytes > workspace.arena.size() - offset)
        return nullptr;
    workspace.used = offset + bytes;
    return workspace.arena.data() + offset;
}

constexpr std::array<unsigned char, 16> bayer{
    0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5
};

std::uint16_t packPixel(const unsigned char* rgb, int x, int y) {
    const unsigned bias = bayer[(y % 4) * 4 + x % 4] * 16 + 8;
    const unsigned red = (rgb[0] * 15 + bias) / 255;
    const unsigned green = (rgb[1] * 15 + bias) / 255;
    const unsigned blue = (rgb[2] * 15 + bias) / 255;
    return 0xf000 | (blue << 8) | (green << 4) | red;
}

// A pixel on the output grid, expressed as a source coordinate in Q8.
int sourcePosition(int pixel, int sourceLength, int outputLength) {
    const int position = ((2 * pixel + 1) * sourceLength * 128 / outputLength) - 128;
    return std::clamp(position, 0, (sourceLength - 1) * 256);
}

unsigned interpolate(unsigned first, unsigned second, unsigned fraction) {
    return ((256 - fraction) * first + fraction * second + 128) >> 8;
}

}

// libjpeg's static system allocator is replaced by one fixed arena. All pools are
// discarded together after each image, including error paths and progressive JPEGs.
extern "C" {

void* jpeg_get_small(j_common_ptr, size_t bytes) { return allocate(bytes); }
void jpeg_free_small(j_common_ptr, void*, size_t) {}
void* jpeg_get_large(j_common_ptr, size_t bytes) { return allocate(bytes); }
void jpeg_free_large(j_common_ptr, void*, size_t) {}
long jpeg_mem_init(j_common_ptr) { return static_cast<long>(workspace.arena.size()); }
void jpeg_mem_term(j_common_ptr) {}

size_t jpeg_mem_available(j_common_ptr, size_t, size_t preferred, size_t) {
    return std::min(preferred, workspace.arena.size() - workspace.used);
}

void jpeg_open_backing_store(j_common_ptr decoder, backing_store_ptr, long) {
    ERREXIT(decoder, JERR_NO_BACKING_STORE);
}

}

DecodeResult decodeJpeg(const unsigned char* compressed, std::size_t size, GalleryPixels frame) {
    auto& decoder = workspace.decoder;
    decoder = {};
    workspace.used = 0;
    decoder.err = jpeg_std_error(&workspace.errors);
    workspace.errors.error_exit = jpegFailure;
    workspace.errors.emit_message = jpegWarning;
    if (setjmp(workspace.recovery) != 0) {
        const auto error = workspace.errors.msg_code;
        jpeg_destroy_decompress(&decoder);
        return error == JERR_OUT_OF_MEMORY || error == JERR_NO_BACKING_STORE
            ? DecodeResult::TooLarge : DecodeResult::Unreadable;
    }

    jpeg_create_decompress(&decoder);
    jpeg_mem_src(&decoder, compressed, size);
    jpeg_read_header(&decoder, TRUE);
    const auto width = static_cast<int>(decoder.image_width);
    const auto height = static_cast<int>(decoder.image_height);
    if (std::min(width, height) <= 0) {
        jpeg_destroy_decompress(&decoder);
        return DecodeResult::Unreadable;
    }
    if (std::min(width, height) > 720 || std::max(width, height) > 1280) {
        jpeg_destroy_decompress(&decoder);
        return DecodeResult::TooLarge;
    }

    const int displayWidth = std::clamp(width * GalleryFrame::Height / height, 1, GalleryFrame::Width);
    const int displayHeight = std::clamp(height * GalleryFrame::Width / width, 1, GalleryFrame::Height);
    const int widthScale = (displayWidth * 8 + width - 1) / width;
    const int heightScale = (displayHeight * 8 + height - 1) / height;
    decoder.scale_num = std::clamp(std::max(widthScale, heightScale), 1, 8);
    decoder.scale_denom = 8;
    decoder.out_color_space = JCS_RGB;
    decoder.do_fancy_upsampling = TRUE;
    decoder.dct_method = JDCT_ISLOW;
    jpeg_start_decompress(&decoder);
    if (decoder.output_width > workspace.rows[0].size() / 3 || decoder.output_components != 3) {
        jpeg_destroy_decompress(&decoder);
        return DecodeResult::Unreadable;
    }

    const int offsetX = (GalleryFrame::Width - displayWidth) / 2;
    const int offsetY = (GalleryFrame::Height - displayHeight) / 2;
    std::fill(frame.begin(), frame.end(), 0xf000);
    int y = 0;
    while (decoder.output_scanline < decoder.output_height) {
        const int sourceY = decoder.output_scanline;
        JSAMPROW row = workspace.rows[sourceY % 2].data();
        jpeg_read_scanlines(&decoder, &row, 1);
        while (y < displayHeight) {
            const int sampleY = sourcePosition(y, decoder.output_height, displayHeight);
            const int topY = sampleY / 256;
            const int bottomY = std::min(topY + (sampleY % 256 != 0), int(decoder.output_height) - 1);
            if (bottomY > sourceY)
                break;
            const auto& top = workspace.rows[topY % 2];
            for (int x = 0; x < displayWidth; ++x) {
                const int sampleX = sourcePosition(x, decoder.output_width, displayWidth);
                const int left = sampleX / 256 * 3;
                const int right = std::min(left + 3, (int(decoder.output_width) - 1) * 3);
                unsigned char rgb[3];
                for (int channel = 0; channel < 3; ++channel) {
                    const auto above = interpolate(top[left + channel], top[right + channel], sampleX % 256);
                    const auto below = interpolate(row[left + channel], row[right + channel], sampleX % 256);
                    rgb[channel] = interpolate(above, below, sampleY % 256);
                }
                frame[GalleryFrame::pixelOffset(offsetX + x, offsetY + y)] =
                    packPixel(rgb, x, y);
            }
            ++y;
        }
    }
    jpeg_finish_decompress(&decoder);
    jpeg_destroy_decompress(&decoder);
    return DecodeResult::Photo;
}
