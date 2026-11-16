#pragma once

#include "snui/snui.h"

#include <algorithm>
#include <bitset>
#include <cmath>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace snui {

    // ---- Font -----------------------------------------------------------------

    struct Glyph {
        float x0 = 0, y0 = 0, x1 = 0, y1 = 0; // quad relative to the pen position
        float u0 = 0, v0 = 0, u1 = 0, v1 = 0;
        float advance = 0;
    };

    struct Font {
        std::vector<std::uint8_t> pixels;
        int                       width = 0, height = 0;
        float                     ascent = 0, descent = 0; // descent is negative
        Vec2                      whiteUV;

        bool         bake(const unsigned char* data, float pixelSize);
        const Glyph& glyph(std::uint32_t codepoint) const;
        float        textWidth(const char* begin, const char* end) const;

    private:
        std::vector<Glyph>                       latin_; // codepoints 0..255
        std::unordered_map<std::uint32_t, Glyph> extra_;
    };

    // Decodes one UTF-8 codepoint and advances `p`. Invalid bytes yield U+FFFD.
    std::uint32_t nextCodepoint(const char*& p, const char* end);

    // ---- Draw list ------------------------------------------------------------

    inline constexpr Rect kNoClip{-65536.0f, -65536.0f, 131072.0f, 131072.0f};

    Rect intersect(Rect a, Rect b);

    struct DrawList {
        std::vector<Vertex>        vertices;
        std::vector<std::uint32_t> indices;
        std::vector<DrawCmd>       commands;
        const Font*                font = nullptr;

        void clear();
        void pushClip(Rect clip);
        void popClip();
        void rect(Rect r, Color color);
        // Outline of `r`, drawn inside it.
        void frame(Rect r, Color color, float thickness);
        void triangle(Vec2 a, Vec2 b, Vec2 c, Color color);
        // `pos` is the left end of the baseline.
        void text(Vec2 pos, const char* begin, const char* end, Color color);

    private:
        void              setClip(Rect clip);
        void              reserve(std::size_t vertexCount, std::size_t indexCount);
        std::vector<Rect> clipStack_;
    };

    // ---- Helpers --------------------------------------------------------------

    inline float clamp01(float t) {
        return t < 0 ? 0 : (t > 1 ? 1 : t);
    }
    inline float easeOutCubic(float t) {
        float u = 1 - clamp01(t);
        return 1 - u * u * u;
    }
    inline float easeInOut(float t) {
        t = clamp01(t);
        return t * t * (3 - 2 * t);
    }

    // Internal widget flag: the row background does not react to hovering.
    inline constexpr unsigned kNoHover = 1u << 16;

    Color         lerpColor(Color a, Color b, float t);
    Color         withAlpha(Color c, float alphaScale);
    std::uint32_t hashString(const char* begin, const char* end, std::uint32_t seed);

    // ---- Windows --------------------------------------------------------------

    struct Window {
        std::uint32_t id = 0;
        std::string   title;
        Vec2          pos;
        float         width         = 0;
        float         contentHeight = 0;
        Rect          rect; // on-screen rectangle as drawn last frame, used for hit testing
        int           z         = 0;
        bool          popup     = false;
        bool          placed    = false; // has a position (auto-arranged, dragged or loaded)
        bool          measured  = false; // contentHeight is valid
        bool          seen      = false; // submitted this frame
        bool          wasSeen   = false; // submitted last frame
        bool          collapsed = false;
        float         collapseT = 1; // 1 = fully expanded
        float         showT     = 0; // popups: appear animation
        std::uint32_t owner     = 0; // popups: id of the widget they belong to

        // Layout cursor, valid between begin and end.
        float cursorY = 0;
        int   columns = 1;
        int   column  = 0;

        DrawList draw;
    };

    struct Item {
        std::uint32_t id = 0;
        Rect          rect;
        const char*   labelEnd     = nullptr; // end of the visible part of the label
        bool          hovered      = false;
        bool          held         = false;
        bool          pressed      = false; // left button went down on it this frame
        bool          clicked      = false; // left click completed on it
        bool          rightClicked = false;
        bool          inOptions    = false; // cursor is over the options chevron
        float         hoverT       = 0;
        Window*       window       = nullptr;
    };

    struct SavedPlacement {
        Vec2 pos;
        bool collapsed = false;
    };

    struct Context::Impl {
        Style style;
        float scale = 1;
        Font  font;

        // Input
        Vec2                                              mouse{-1e5f, -1e5f};
        bool                                              mouseDown[3]{};
        bool                                              mousePressed[3]{};
        bool                                              mouseReleased[3]{};
        std::bitset<static_cast<std::size_t>(Key::Count)> keysDown;
        std::vector<Key>                                  keysPressed; // including repeats
        std::vector<Key>                                  keysPressedOnce; // excluding repeats
        std::vector<std::uint32_t>                        chars;

        // Overlay state
        Key    toggleKey = Key::RightShift;
        bool   open      = false;
        float  openT     = 0;
        Vec2   display;
        float  dt      = 0;
        double time    = 0;
        bool   inFrame = false;

        // Windows
        std::vector<std::unique_ptr<Window>>            windows;
        std::vector<Window*>                            stack;
        Window*                                         hoveredWindow = nullptr;
        Window*                                         dragWindow    = nullptr;
        Vec2                                            dragOffset;
        int                                             zCounter = 0;
        std::vector<float>                              columnBottoms; // auto-arrangement state
        std::unordered_map<std::string, SavedPlacement> savedLayout;

        // Widgets
        std::uint32_t activeId           = 0; // widget holding the left mouse button
        bool          activeInOptions    = false; // ...and the press landed on its options chevron
        std::uint32_t focusId            = 0; // text field with keyboard focus
        std::uint32_t listenId           = 0; // keybind widget waiting for a key
        bool          focusSeen          = false;
        bool          listenSeen         = false;
        std::uint32_t popupId            = 0; // widget whose options popup is open
        std::uint32_t popupClosedByPress = 0; // popup dismissed by the current mouse press
        std::unordered_map<std::uint32_t, float> anims;

        // Previous widget, for beginOptions()
        std::uint32_t lastId = 0;
        Rect          lastRect;
        std::string   lastLabel;
        Window*       lastWindow = nullptr;

        // Output
        std::vector<Vertex>        vertices;
        std::vector<std::uint32_t> indices;
        std::vector<DrawCmd>       commands;

        float px(float v) const { return std::round(v * scale); }
        float hairline() const { return std::max(1.0f, px(1)); }
        float optionsWidth() const { return px(18); }
        float animTime() const { return style.animTime > 0.001f ? style.animTime : 0.001f; }
        float animate(std::uint32_t id, float target, float duration);

        void    setOpen(bool value);
        Window* findWindow(std::uint32_t id);
        Window& createWindow(std::uint32_t id, const char* title, const char* titleEnd, bool popup);
        void    arrangeNewWindows();
        void    beginWindow(Window& w);
        void    finishWindow(Window& w);
        void    clampToDisplay(Window& w);

        Rect nextRect();
        Item item(const char* label, unsigned flags);
        void rowText(
            Window&     w,
            Rect        r,
            const char* begin,
            const char* end,
            Color       color,
            bool        centered,
            float       rightInset = 0
        );
        // Label on the left, `value` right-aligned; the label gives way when both do not fit.
        void rowPair(
            Window&            w,
            Rect               r,
            const char*        label,
            const char*        labelEnd,
            const std::string& value,
            Color              labelColor,
            Color              valueColor
        );
        // Triangle centred on `center`: pointing down at angle 0, right at -pi/2.
        void  chevron(Window& w, Vec2 center, float angle, Color color);
        Rect  fieldRect(Rect r) const;
        float baseline(Rect r) const;
        bool  sliderImpl(const char* label, float* t, const char* text, unsigned flags);
    };

} // namespace snui
