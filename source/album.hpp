#pragma once

#include <array>
#include <memory>
#include <switch.h>

#include "frame.hpp"

enum class Slide { Empty, Loading, Photo, Video, TooLarge, Unreadable };

class Album {
public:
    static constexpr int MaxEntries = 1000;

    void initialize();
    void close();
    void refresh();
    void move(int direction);
    void update(GalleryPixels frame);

    Slide slide() const { return slide_; }
    Result error() const { return error_; }
    int position() const { return index_ + 1; }
    int count() const { return count_; }
    u64 revision() const { return revision_; }

private:
    static constexpr size_t MaxFileSize = 704 * 1024;

    Result addStorage(CapsAlbumStorage storage, u64 fileCount, int capacity);
    Slide load(const CapsAlbumEntry& entry);

    // Album enumeration and JPEG loading never need their buffers at the same time.
    union alignas(4096) Scratch {
        std::array<u8, MaxFileSize> compressed{};
        std::array<CapsAlbumEntry, MaxFileSize / sizeof(CapsAlbumEntry)> listing;
    } scratch_;
    std::size_t compressedSize_{};
    std::unique_ptr<CapsAlbumEntry[]> entries_;
    int count_{};
    int index_{};
    bool pending_{};
    u64 revision_{};
    Slide slide_{};
    Result serviceError_{};
    Result error_{};
};
