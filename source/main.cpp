#include "frame.hpp"
#include <cstring>

#define TESLA_INIT_IMPL
#include <tesla.hpp>

#include <array>
#include <cstdio>

#include "album.hpp"
#include "messages.hpp"

namespace {

Album album;
SetLanguage language = SetLanguage_ENUS;
using Renderer = tsl::gfx::Renderer;

constexpr tsl::Color background{1, 1, 2, 15};
constexpr tsl::Color primary{15, 15, 15, 15};
constexpr tsl::Color muted{11, 12, 13, 15};
constexpr tsl::Color line{3, 4, 5, 15};
constexpr tsl::Color shade{1, 1, 2, 13};

class GalleryPanel final : public tsl::elm::Element {
public:
    explicit GalleryPanel(const bool& navigationVisible) : navigationVisible_(navigationVisible) {}
    void layout(u16, u16, u16, u16) override {}

    void draw(Renderer* renderer) override {
        const auto revision = album.revision();
        const auto slot = renderer->galleryBufferSlot();
        const auto otherSlot = slot ^ 1;
        if (cachedNavigationVisible_ != navigationVisible_) {
            cachedNavigationVisible_ = navigationVisible_;
            bufferRevisions_.fill(0);
        }
        if (bufferRevisions_[slot] == revision)
            return;
        if (bufferRevisions_[otherSlot] == revision) {
            renderer->copyGalleryBuffer(otherSlot);
        } else {
            album.update(renderer->galleryPixels());
            drawSlide(renderer);
            if (navigationVisible_)
                drawNavigation(renderer);
        }
        bufferRevisions_[slot] = revision;
    }

private:
    const bool& navigationVisible_;
    bool cachedNavigationVisible_ = true;
    std::array<u64, 2> bufferRevisions_{};

    static void drawSlide(Renderer* renderer) {
        const auto slide = album.slide();
        if (slide == Slide::Photo)
            return;

        renderer->fillScreen(background);
        const auto& text = messagesFor(language);
        constexpr int messageLine = GalleryFrame::Height / 2 + 9;
        constexpr int messageSize = 31;
        switch (slide) {
        case Slide::Video: drawCentered(renderer, text.video, messageLine, messageSize, primary); break;
        case Slide::TooLarge: drawCentered(renderer, text.tooLarge, messageLine, messageSize, primary); break;
        case Slide::Empty: drawCentered(renderer, text.empty, messageLine, messageSize, primary); break;
        case Slide::Loading: drawCentered(renderer, text.loading, messageLine, 27, muted); break;
        case Slide::Unreadable: {
            const bool showCode = R_FAILED(album.error());
            drawCentered(renderer, text.unreadable, messageLine - (showCode ? 16 : 0), messageSize, primary);
            if (showCode) {
                char code[20];
                std::snprintf(code, sizeof(code), "0x%08X", static_cast<unsigned>(album.error()));
                drawCentered(renderer, code, messageLine + 24, 20, muted);
            }
            break;
        }
        case Slide::Photo: break;
        }
    }

    static void drawNavigation(Renderer* renderer) {
        constexpr int margin = 30;
        constexpr int separator = GalleryFrame::Height - 68;
        constexpr int baseline = GalleryFrame::Height - 30;
        constexpr int fontSize = 23;
        if (album.slide() == Slide::Photo)
            renderer->drawRect(0, separator, GalleryFrame::Width, GalleryFrame::Height - separator, shade);
        renderer->drawRect(margin, separator, GalleryFrame::Width - margin * 2, 1, line);

        const auto& text = messagesFor(language);
        char buttons[192];
        if (album.count() > 0) {
            std::snprintf(buttons, sizeof(buttons), "← →  %s", text.browse);
            renderer->drawString(buttons, false, margin, baseline, fontSize, muted);
            std::snprintf(buttons, sizeof(buttons), text.counter, album.position(), album.count());
            drawCentered(renderer, buttons, baseline, fontSize, primary);
        }
        std::snprintf(buttons, sizeof(buttons), "\uE0E3  %s    \uE0E1  %s", text.hide, text.close);
        const int rightWidth = renderer->drawString(buttons, false, 0, 0, fontSize, tsl::Color(0)).first;
        renderer->drawString(buttons, false, GalleryFrame::Width - margin - rightWidth, baseline, fontSize, muted);
    }

    static void drawCentered(Renderer* renderer, const char* text, int y, int size, tsl::Color color) {
        const auto width = renderer->drawString(text, false, 0, 0, size, tsl::Color(0)).first;
        const int x = (GalleryFrame::Width - static_cast<int>(width)) / 2;
        renderer->drawString(text, false, x, y, size, color);
    }
};

class GalleryGui final : public tsl::Gui {
public:
    tsl::elm::Element* createUI() override { return new GalleryPanel(navigationVisible_); }

    bool handleInput(u64 pressed, u64, const HidTouchState&, HidAnalogStickState,
                     HidAnalogStickState) override {
        if (pressed & HidNpadButton_B) {
            tsl::goBack();
            return true;
        }
        if (pressed & HidNpadButton_Y) {
            navigationVisible_ = !navigationVisible_;
            return true;
        }

        const bool older = pressed & (HidNpadButton_Left | HidNpadButton_StickLLeft);
        const bool newer = pressed & (HidNpadButton_Right | HidNpadButton_StickLRight);
        if (older != newer) {
            album.move(older ? -1 : 1);
            return true;
        }
        return false;
    }

private:
    bool navigationVisible_ = true;
};

class GalleryOverlay final : public tsl::Overlay {
public:
    void initServices() override {
        album.initialize();

        if (R_SUCCEEDED(setInitialize())) {
            u64 code = 0;
            if (R_SUCCEEDED(setGetSystemLanguage(&code)))
                setMakeLanguage(code, &language);
            setExit();
        }
    }

    void exitServices() override { album.close(); }
    void onShow() override { album.refresh(); }
    std::unique_ptr<tsl::Gui> loadInitialGui() override { return initially<GalleryGui>(); }
};

}

int main(int argc, char** argv) {
    return tsl::loop<GalleryOverlay>(argc, argv);
}
