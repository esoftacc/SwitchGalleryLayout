#pragma once

#include "frame.hpp"

enum class DecodeResult { Photo, TooLarge, Unreadable };

DecodeResult decodeJpeg(const unsigned char* compressed, std::size_t size, GalleryPixels frame);
