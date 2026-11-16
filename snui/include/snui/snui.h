// snUI - minimal immediate-mode overlay UI.
//
// Core API. This header has no dependency on any graphics or windowing API:
// feed it input events, describe your panels every frame, then hand the
// resulting draw data to a renderer backend (see snui_vulkan.h).
#pragma once

#include <cstddef>
#include <cstdint>
#include <initializer_list>
#include <memory>
#include <string>

namespace snui {

struct Vec2 {
    float x = 0, y = 0;
};

struct Rect {
    float x = 0, y = 0, w = 0, h = 0;
    bool contains(Vec2 p) const { return p.x >= x && p.y >= y && p.x < x + w && p.y < y + h; }
};

// 8-bit RGBA, stored so that the bytes in memory are R, G, B, A.
using Color = std::uint32_t;

constexpr Color rgba(int r, int g, int b, int a = 255) {
    return static_cast<Color>(r & 0xFF) | static_cast<Color>(g & 0xFF) << 8 |
           static_cast<Color>(b & 0xFF) << 16 | static_cast<Color>(a & 0xFF) << 24;
}
constexpr Color rgb(int r, int g, int b) { return rgba(r, g, b, 255); }

enum class Key : std::uint16_t {
    None = 0,
    A, B, C, D, E, F, G, H, I, J, K, L, M, N, O, P, Q, R, S, T, U, V, W, X, Y, Z,
    Num0, Num1, Num2, Num3, Num4, Num5, Num6, Num7, Num8, Num9,
    F1, F2, F3, F4, F5, F6, F7, F8, F9, F10, F11, F12,
    Escape, Tab, Space, Enter, Backspace, Insert, Delete, Home, End, PageUp, PageDown,
    Left, Right, Up, Down,
    LeftShift, RightShift, LeftCtrl, RightCtrl, LeftAlt, RightAlt, LeftSuper, RightSuper,
    Grave, Minus, Equal, LeftBracket, RightBracket, Backslash, Semicolon, Apostrophe,
    Comma, Period, Slash, CapsLock,
    Count
};

// Human readable name ("F1", "Right Shift", ...). "None" for Key::None.
const char* keyName(Key key);

enum WidgetFlags : unsigned {
    NoFlags = 0,
    // Draws a chevron at the right end of the row. Clicking it (or right-clicking
    // the row) opens the popup described by the following beginOptions() block.
    Options = 1 << 0,
};

// All sizes are in pixels at scale 1 and are multiplied by Config::scale.
struct Style {
    Color accent = rgb(56, 132, 255);
    Color titleBg = rgb(23, 24, 27);
    Color titleText = rgb(242, 244, 248);   // titles, switched-on toggles, pressed buttons
    Color rowBg = rgb(32, 33, 36);          // panel body
    Color rowHover = rgb(43, 45, 50);
    Color fieldBg = rgb(21, 22, 25);        // text fields and key caps
    Color border = rgb(54, 56, 62);         // panel outline, field outlines, slider track
    Color text = rgb(198, 202, 210);
    Color textDim = rgb(120, 125, 136);
    Color indicatorOff = rgb(92, 96, 106);
    Color backdrop = rgba(8, 9, 12, 120);   // dims the app while the overlay is open

    float panelWidth = 212;
    float rowHeight = 25;
    float titleHeight = 28;
    float textPadding = 8;
    float panelSpacing = 8;   // gap between auto-arranged panels and to the screen edge
    float animTime = 0.25f;   // seconds; open/close and collapse animations
};

struct Config {
    // TrueType font to use instead of the built-in one. Only read during
    // Context construction.
    const void* fontData = nullptr;
    std::size_t fontDataSize = 0;
    float fontSize = 15;
    // Scales the whole interface (font and all Style sizes).
    float scale = 1;
};

// ---- Renderer interface ---------------------------------------------------

struct Vertex {
    float x, y;
    float u, v;
    Color color;
};

struct DrawCmd {
    Rect clip;
    std::uint32_t firstIndex;
    std::uint32_t indexCount;
};

// Valid from endFrame() until the next beginFrame().
struct DrawData {
    const Vertex* vertices = nullptr;
    std::size_t vertexCount = 0;
    const std::uint32_t* indices = nullptr;
    std::size_t indexCount = 0;
    const DrawCmd* commands = nullptr;
    std::size_t commandCount = 0;
    Vec2 displaySize;
};

// Single channel (coverage) texture holding the glyphs and a white texel.
struct FontAtlas {
    const std::uint8_t* pixels = nullptr;
    int width = 0;
    int height = 0;
};

// ---- Context --------------------------------------------------------------

class Context {
public:
    explicit Context(const Config& config = {});
    ~Context();
    Context(const Context&) = delete;
    Context& operator=(const Context&) = delete;

    Style& style();

    // Overlay visibility. The toggle key flips it; defaults to Right Shift.
    void setToggleKey(Key key);
    Key toggleKey() const;
    void setOpen(bool open);
    bool isOpen() const;
    // True while the overlay is open or still animating out.
    bool isVisible() const;
    // True while a text field or keybind widget is consuming key presses.
    bool wantsKeyboard() const;

    // Input events. Call these from your window system callbacks (or use a
    // helper such as snui_glfw.h). Coordinates are in framebuffer pixels.
    void onMouseMove(float x, float y);
    void onMouseButton(int button, bool down);  // 0 = left, 1 = right, 2 = middle
    void onKey(Key key, bool down, bool repeat = false);
    void onChar(std::uint32_t codepoint);

    // Key state as seen through onKey(); works whether the overlay is open or
    // not, so keys picked with keybind() can be polled here.
    bool keyDown(Key key) const;
    bool keyPressed(Key key) const;  // true for the one frame the key went down

    // Frame. All panel/widget calls go between beginFrame() and endFrame().
    void beginFrame(float displayWidth, float displayHeight, float deltaSeconds);
    void endFrame();

    // Panels. Returns false when the body is hidden (overlay closed or panel
    // collapsed); only call endPanel() when it returned true.
    bool beginPanel(const char* title);
    void endPanel();

    // Widgets. Text after "##" in a label is not shown but still part of the
    // widget's identity, so two widgets in one panel can share a visible label.
    void label(const char* text, bool centered = false);
    bool button(const char* label, unsigned flags = NoFlags);                 // true when clicked
    bool toggle(const char* label, bool* value, unsigned flags = NoFlags);    // true when changed
    // `format` is a printf format for the value, e.g. "Speed %.1fx".
    bool slider(const char* label, float* value, float min, float max,
                const char* format = nullptr, unsigned flags = NoFlags);
    bool slider(const char* label, int* value, int min, int max,
                const char* format = nullptr, unsigned flags = NoFlags);
    // Click to step forwards through `items`, right-click to step backwards.
    bool cycle(const char* label, int* index, const char* const* items, int count);
    bool cycle(const char* label, int* index, std::initializer_list<const char*> items);
    // The label is shown as a placeholder while the field is empty.
    bool inputText(const char* label, char* buffer, std::size_t bufferSize);
    bool inputText(const char* label, std::string* text);
    // Click, then press a key. Escape cancels, Backspace/Delete clears.
    bool keybind(const char* label, Key* key);

    // The next `count` widgets share one row.
    void columns(int count);

    // Popup attached to the previous widget, which must have been created
    // with the Options flag. Only call endOptions() when it returned true.
    bool beginOptions();
    void endOptions();

    // Panel positions and collapsed state as text, e.g. to store in a config
    // file. loadLayout() may be called before the panels exist.
    std::string saveLayout() const;
    void loadLayout(const std::string& layout);
    // Re-runs the automatic column arrangement for every panel.
    void resetLayout();

    // For renderer backends.
    DrawData drawData() const;
    FontAtlas fontAtlas() const;

private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

}  // namespace snui
