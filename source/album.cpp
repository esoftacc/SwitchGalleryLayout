#include "album.hpp"
#include "jpeg.hpp"

#include <algorithm>
#include <new>
#include <tuple>

namespace {

constexpr u8 mediaTypes = CapsAlbumFileContentsFlag_ScreenShot | CapsAlbumFileContentsFlag_Movie;

bool isPhoto(u8 type) {
    return type == CapsAlbumFileContents_ScreenShot || type == CapsAlbumFileContents_ExtraScreenShot;
}

bool isVideo(u8 type) {
    return type == CapsAlbumFileContents_Movie || type == CapsAlbumFileContents_ExtraMovie;
}

auto captureOrder(const CapsAlbumFileId& id) {
    const auto& d = id.datetime;
    return std::tie(d.year, d.month, d.day, d.hour, d.minute, d.second, d.id,
                    id.application_id, id.storage);
}

bool newerCapture(const CapsAlbumEntry& a, const CapsAlbumEntry& b) {
    return captureOrder(a.file_id) > captureOrder(b.file_id);
}

}

void Album::initialize() {
    serviceError_ = capsaInitialize();
}

void Album::close() {
    entries_.reset();
    if (R_SUCCEEDED(serviceError_))
        capsaExit();
}

Result Album::addStorage(CapsAlbumStorage storage, u64 fileCount, int capacity) {
    if (fileCount == 0)
        return 0;

    auto& listing = scratch_.listing;
    const u64 listCapacity = std::min<u64>(fileCount, listing.size());
    u64 written = 0;
    const Result result = capsaGetAlbumFileListEx0(storage, mediaTypes, &written, listing.data(), listCapacity);
    if (R_FAILED(result))
        return result;

    // The heap keeps the oldest retained capture at its front for replacement.
    auto* const first = entries_.get();
    for (const auto& entry : std::span(listing.data(), std::min(written, listCapacity))) {
        if (!isPhoto(entry.file_id.content) && !isVideo(entry.file_id.content))
            continue;

        if (count_ < capacity) {
            first[count_++] = entry;
        } else if (newerCapture(entry, first[0])) {
            std::pop_heap(first, first + count_, newerCapture);
            first[count_ - 1] = entry;
        } else {
            continue;
        }
        std::push_heap(first, first + count_, newerCapture);
    }
    return 0;
}

void Album::refresh() {
    entries_.reset();
    ++revision_;
    count_ = 0;
    pending_ = false;
    slide_ = Slide::Empty;
    error_ = serviceError_;
    if (R_FAILED(serviceError_)) {
        slide_ = Slide::Unreadable;
        return;
    }

    u64 nandCount = 0;
    u64 sdCount = 0;
    Result nandResult = capsaGetAlbumFileCountEx0(CapsAlbumStorage_Nand, mediaTypes, &nandCount);
    Result sdResult = capsaGetAlbumFileCountEx0(CapsAlbumStorage_Sd, mediaTypes, &sdCount);
    const int nandCapacity = R_SUCCEEDED(nandResult) ? std::min<u64>(nandCount, MaxEntries) : 0;
    const int sdCapacity = R_SUCCEEDED(sdResult) ? std::min<u64>(sdCount, MaxEntries) : 0;
    const int capacity = std::min(nandCapacity + sdCapacity, MaxEntries);
    if (capacity > 0) {
        entries_.reset(new (std::nothrow) CapsAlbumEntry[capacity]);
        if (!entries_) {
            error_ = MAKERESULT(Module_Libnx, LibnxError_OutOfMemory);
            slide_ = Slide::Unreadable;
            return;
        }

        std::construct_at(&scratch_.listing);
        if (R_SUCCEEDED(nandResult))
            nandResult = addStorage(CapsAlbumStorage_Nand, nandCount, capacity);
        if (R_SUCCEEDED(sdResult))
            sdResult = addStorage(CapsAlbumStorage_Sd, sdCount, capacity);
        std::construct_at(&scratch_.compressed);
    }

    if (R_FAILED(nandResult) && R_FAILED(sdResult)) {
        error_ = nandResult;
        slide_ = Slide::Unreadable;
    }
    if (count_ == 0) {
        entries_.reset();
        return;
    }

    std::sort(entries_.get(), entries_.get() + count_,
        [](const CapsAlbumEntry& a, const CapsAlbumEntry& b) { return newerCapture(b, a); });

    // Open on the latest screenshot, retaining videos in chronological navigation.
    index_ = count_ - 1;
    for (int candidate = index_; candidate >= 0; --candidate) {
        if (isPhoto(entries_[candidate].file_id.content)) {
            index_ = candidate;
            break;
        }
    }
    slide_ = Slide::Loading;
    pending_ = true;
}

Slide Album::load(const CapsAlbumEntry& entry) {
    if (isVideo(entry.file_id.content))
        return Slide::Video;
    if (entry.size > MaxFileSize)
        return Slide::TooLarge;
    if (entry.size == 0)
        return Slide::Unreadable;

    u64 size = 0;
    auto& compressed = scratch_.compressed;
    error_ = capsaLoadAlbumFile(&entry.file_id, &size, compressed.data(), compressed.size());
    if (R_FAILED(error_))
        return Slide::Unreadable;
    if (size > compressed.size())
        return Slide::TooLarge;

    compressedSize_ = size;
    return Slide::Photo;
}

void Album::update(GalleryPixels frame) {
    if (pending_) {
        pending_ = false;
        error_ = 0;
        slide_ = load(entries_[index_]);
    }
    if (slide_ != Slide::Photo)
        return;

    switch (decodeJpeg(scratch_.compressed.data(), compressedSize_, frame)) {
    case DecodeResult::Photo: break;
    case DecodeResult::TooLarge: slide_ = Slide::TooLarge; break;
    case DecodeResult::Unreadable: slide_ = Slide::Unreadable; break;
    }
}

void Album::move(int direction) {
    const int next = index_ + direction;
    if (next >= 0 && next < count_) {
        index_ = next;
        pending_ = true;
        ++revision_;
    }
}
