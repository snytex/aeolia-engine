#include "embedded_font.h"
#include "internal.h"

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <sstream>
#include <stdexcept>

namespace snui {

    namespace {

        constexpr std::uint32_t kPanelSeed = 0x9E3779B9u;
        // Fraction of the open animation spent staggering panels from left to right.
        constexpr float kOpenStagger = 0.6f;

        float stepToward(float value, float target, float step) {
            if (value < target)
                return std::min(target, value + step);
            return std::max(target, value - step);
        }

    } // namespace

    const char* keyName(Key key) {
        static const char* const names[] = {
            "None",
            "A",
            "B",
            "C",
            "D",
            "E",
            "F",
            "G",
            "H",
            "I",
            "J",
            "K",
            "L",
            "M",
            "N",
            "O",
            "P",
            "Q",
            "R",
            "S",
            "T",
            "U",
            "V",
            "W",
            "X",
            "Y",
            "Z",
            "0",
            "1",
            "2",
            "3",
            "4",
            "5",
            "6",
            "7",
            "8",
            "9",
            "F1",
            "F2",
            "F3",
            "F4",
            "F5",
            "F6",
            "F7",
            "F8",
            "F9",
            "F10",
            "F11",
            "F12",
            "Escape",
            "Tab",
            "Space",
            "Enter",
            "Backspace",
            "Insert",
            "Delete",
            "Home",
            "End",
            "Page Up",
            "Page Down",
            "Left",
            "Right",
            "Up",
            "Down",
            "Left Shift",
            "Right Shift",
            "Left Ctrl",
            "Right Ctrl",
            "Left Alt",
            "Right Alt",
            "Left Super",
            "Right Super",
            "`",
            "-",
            "=",
            "[",
            "]",
            "\\",
            ";",
            "'",
            ",",
            ".",
            "/",
            "Caps Lock",
        };
        static_assert(sizeof(names) / sizeof(names[0]) == static_cast<std::size_t>(Key::Count));
        auto index = static_cast<std::size_t>(key);
        return index < static_cast<std::size_t>(Key::Count) ? names[index] : "None";
    }

    // ---- Impl -----------------------------------------------------------------

    float Context::Impl::animate(std::uint32_t id, float target, float duration) {
        auto [it, inserted] = anims.try_emplace(id, target);
        if (!inserted)
            it->second = stepToward(it->second, target, dt / std::max(duration, 0.001f));
        return it->second;
    }

    void Context::Impl::setOpen(bool value) {
        open = value;
        if (!open) {
            activeId = focusId = listenId = popupId = 0;
            dragWindow                              = nullptr;
        }
    }

    Window* Context::Impl::findWindow(std::uint32_t id) {
        for (auto& w : windows)
            if (w->id == id)
                return w.get();
        return nullptr;
    }

    Window& Context::Impl::createWindow(std::uint32_t id, const char* title, const char* titleEnd, bool popup) {
        auto w = std::make_unique<Window>();
        w->id  = id;
        w->title.assign(title, titleEnd);
        w->popup = popup;
        w->z     = ++zCounter;
        if (!popup) {
            auto saved = savedLayout.find(std::string(title));
            if (saved != savedLayout.end()) {
                w->pos       = saved->second.pos;
                w->collapsed = saved->second.collapsed;
                w->collapseT = w->collapsed ? 0.0f : 1.0f;
                w->placed    = true;
            }
        }
        windows.push_back(std::move(w));
        return *windows.back();
    }

    // Gives every measured but not yet positioned panel a spot: columns are filled
    // left to right, then panels go below whichever column is shortest.
    void Context::Impl::arrangeNewWindows() {
        float spacing = px(style.panelSpacing);
        float step    = px(style.panelWidth) + spacing;
        auto  count   = static_cast<std::size_t>(std::max(1.0f, std::floor((display.x - spacing) / step)));
        if (columnBottoms.size() != count)
            columnBottoms.resize(count, spacing);

        for (auto& w : windows) {
            if (w->popup || w->placed || !w->measured)
                continue;
            std::size_t best = 0;
            for (std::size_t i = 0; i < count; ++i) {
                if (columnBottoms[i] <= spacing) {
                    best = i;
                    break;
                }
                if (columnBottoms[i] < columnBottoms[best])
                    best = i;
            }
            w->pos    = {spacing + static_cast<float>(best) * step, columnBottoms[best]};
            w->placed = true;
            columnBottoms[best] += px(style.titleHeight) + w->contentHeight + spacing;
        }
    }

    void Context::Impl::clampToDisplay(Window& w) {
        float maxX = std::max(0.0f, display.x - w.width);
        float maxY = std::max(0.0f, display.y - px(style.titleHeight));
        w.pos.x    = std::clamp(std::round(w.pos.x), 0.0f, maxX);
        w.pos.y    = std::clamp(std::round(w.pos.y), 0.0f, maxY);
    }

    void Context::Impl::beginWindow(Window& w) {
        w.seen    = true;
        w.width   = px(style.panelWidth);
        w.cursorY = w.pos.y + px(style.titleHeight);
        w.columns = 1;
        w.column  = 0;
        w.draw.clear();
        w.draw.font = &font;
        stack.push_back(&w);
    }

    // Clips the body to its (possibly animating) height and draws the title bar.
    void Context::Impl::finishWindow(Window& w) {
        float titleH = px(style.titleHeight);
        if (w.column > 0)
            w.cursorY += px(style.rowHeight);
        if (!w.draw.commands.empty() || !w.measured) {
            w.contentHeight = w.cursorY - (w.pos.y + titleH);
            w.measured      = true;
        }

        w.collapseT   = stepToward(w.collapseT, w.collapsed ? 0.0f : 1.0f, dt / animTime());
        float visible = std::round(w.contentHeight * easeInOut(w.collapseT));
        Rect  body{w.pos.x, w.pos.y + titleH, w.width, visible};
        for (DrawCmd& cmd : w.draw.commands)
            cmd.clip = intersect(cmd.clip, body);

        w.rect = {w.pos.x, w.pos.y, w.width, titleH + visible};

        float expanded = easeInOut(w.collapseT);
        float lineH    = std::max(1.0f, px(2));
        Rect  bar{w.pos.x, w.pos.y, w.width, titleH - lineH};
        w.draw.pushClip(kNoClip);
        w.draw.rect(bar, style.titleBg);
        // Accent line under the title; it fades out while the panel is collapsed.
        w.draw.rect({w.pos.x, w.pos.y + bar.h, w.width, lineH}, lerpColor(style.border, style.accent, expanded));
        float titleRight = w.pos.x + w.width - px(style.textPadding);
        if (!w.popup) {
            // Points down while expanded and turns to the right as the panel collapses.
            float half = std::round(titleH * 0.5f);
            chevron(
                w,
                {w.pos.x + w.width - half, w.pos.y + std::round(bar.h * 0.5f)},
                (expanded - 1) * 1.5707963f,
                lerpColor(style.textDim, style.text, expanded)
            );
            titleRight = w.pos.x + w.width - titleH;
        }
        const char* begin = w.title.c_str();
        const char* end   = begin + w.title.size();
        Vec2        pos{w.pos.x + px(style.textPadding), baseline(bar)};
        w.draw.pushClip({pos.x, w.pos.y, std::max(0.0f, titleRight - pos.x), titleH});
        // Drawn twice, half a pixel apart, for a slightly bolder title.
        w.draw.text(pos, begin, end, style.titleText);
        w.draw.text({pos.x + 0.5f * std::max(1.0f, scale), pos.y}, begin, end, style.titleText);
        w.draw.popClip();
        w.draw.frame(w.rect, w.popup ? lerpColor(style.border, style.accent, 0.55f) : style.border, hairline());
        w.draw.popClip();
    }

    // ---- Context --------------------------------------------------------------

    Context::Context(const Config& config) : impl_(std::make_unique<Impl>()) {
        Impl& m          = *impl_;
        m.scale          = config.scale > 0 ? config.scale : 1.0f;
        const auto* data = static_cast<const unsigned char*>(config.fontData);
        if (!data || config.fontDataSize == 0)
            data = detail::kEmbeddedFont;
        if (!m.font.bake(data, std::round(config.fontSize * m.scale)))
            throw std::runtime_error("snui: failed to load font");
    }

    Context::~Context() = default;

    Style& Context::style() {
        return impl_->style;
    }

    void Context::setToggleKey(Key key) {
        impl_->toggleKey = key;
    }
    Key Context::toggleKey() const {
        return impl_->toggleKey;
    }
    void Context::setOpen(bool open) {
        impl_->setOpen(open);
    }
    bool Context::isOpen() const {
        return impl_->open;
    }
    bool Context::isVisible() const {
        return impl_->open || impl_->openT > 0;
    }
    bool Context::wantsKeyboard() const {
        return impl_->focusId != 0 || impl_->listenId != 0;
    }

    void Context::onMouseMove(float x, float y) {
        impl_->mouse = {x, y};
    }

    void Context::onMouseButton(int button, bool down) {
        if (button < 0 || button > 2)
            return;
        Impl& m = *impl_;
        if (down && !m.mouseDown[button])
            m.mousePressed[button] = true;
        if (!down && m.mouseDown[button])
            m.mouseReleased[button] = true;
        m.mouseDown[button] = down;
    }

    void Context::onKey(Key key, bool down, bool repeat) {
        Impl& m = *impl_;
        if (key == Key::None || key >= Key::Count)
            return;
        auto index = static_cast<std::size_t>(key);
        if (!down) {
            m.keysDown.reset(index);
            return;
        }
        m.keysDown.set(index);
        if (!repeat) {
            if (key == m.toggleKey && !wantsKeyboard()) {
                m.setOpen(!m.open);
                return;
            }
            m.keysPressedOnce.push_back(key);
        }
        m.keysPressed.push_back(key);
    }

    void Context::onChar(std::uint32_t codepoint) {
        if (codepoint >= 32 && codepoint != 127)
            impl_->chars.push_back(codepoint);
    }

    bool Context::keyDown(Key key) const {
        return key < Key::Count && impl_->keysDown.test(static_cast<std::size_t>(key));
    }

    bool Context::keyPressed(Key key) const {
        const auto& keys = impl_->keysPressedOnce;
        return key != Key::None && std::find(keys.begin(), keys.end(), key) != keys.end();
    }

    void Context::beginFrame(float displayWidth, float displayHeight, float deltaSeconds) {
        Impl& m = *impl_;
        assert(!m.inFrame && "beginFrame() called twice without endFrame()");
        m.inFrame = true;
        m.display = {displayWidth, displayHeight};
        m.dt      = std::clamp(deltaSeconds, 0.0f, 0.1f);
        m.time += m.dt;
        m.openT = stepToward(m.openT, m.open ? 1.0f : 0.0f, m.dt / m.animTime());

        m.vertices.clear();
        m.indices.clear();
        m.commands.clear();
        m.stack.clear();

        m.arrangeNewWindows();

        // Topmost window under the cursor, from the rectangles drawn last frame.
        m.hoveredWindow = nullptr;
        if (m.open) {
            for (auto& w : m.windows) {
                if (!w->seen || !w->placed || !w->rect.contains(m.mouse))
                    continue;
                if (w->popup && m.popupId != w->owner)
                    continue;
                Window* best = m.hoveredWindow;
                if (!best || (w->popup && !best->popup) || (w->popup == best->popup && w->z > best->z))
                    m.hoveredWindow = w.get();
            }
        }

        bool anyPress = m.mousePressed[0] || m.mousePressed[1];
        if (anyPress && m.popupId && !(m.hoveredWindow && m.hoveredWindow->popup)) {
            m.popupClosedByPress = m.popupId;
            m.popupId            = 0;
        }
        if (anyPress && m.hoveredWindow && !m.hoveredWindow->popup)
            m.hoveredWindow->z = ++m.zCounter;

        if (m.dragWindow) {
            if (!m.mouseDown[0] || !m.open) {
                m.dragWindow = nullptr;
            } else {
                m.dragWindow->pos = {m.mouse.x - m.dragOffset.x, m.mouse.y - m.dragOffset.y};
                m.clampToDisplay(*m.dragWindow);
            }
        }

        for (auto& w : m.windows) {
            w->wasSeen = w->seen;
            w->seen    = false;
        }
        m.focusSeen = m.listenSeen = false;
        m.lastId                   = 0;
        m.lastWindow               = nullptr;
    }

    void Context::endFrame() {
        Impl& m = *impl_;
        assert(m.inFrame && "endFrame() without beginFrame()");
        assert(m.stack.empty() && "missing endPanel()/endOptions()");

        if (m.popupId && keyPressed(Key::Escape))
            m.popupId = 0;
        if (!m.focusSeen)
            m.focusId = 0;
        if (!m.listenSeen)
            m.listenId = 0;
        if (!m.mouseDown[0])
            m.activeId = 0;
        if (!m.mouseDown[0] && !m.mouseDown[1])
            m.popupClosedByPress = 0;

        // ---- Assemble the draw data, back to front.
        float openEase = easeOutCubic(m.openT);
        Color backdrop = withAlpha(m.style.backdrop, openEase);
        if ((backdrop >> 24) != 0) {
            float u = m.font.whiteUV.x, v = m.font.whiteUV.y;
            m.vertices.push_back({0, 0, u, v, backdrop});
            m.vertices.push_back({m.display.x, 0, u, v, backdrop});
            m.vertices.push_back({m.display.x, m.display.y, u, v, backdrop});
            m.vertices.push_back({0, m.display.y, u, v, backdrop});
            for (std::uint32_t i : {0u, 1u, 2u, 0u, 2u, 3u})
                m.indices.push_back(i);
            m.commands.push_back({kNoClip, 0, 6});
        }

        std::vector<Window*> order;
        for (auto& w : m.windows)
            if (w->seen && w->placed)
                order.push_back(w.get());
        std::sort(order.begin(), order.end(), [](const Window* a, const Window* b) {
            return a->popup != b->popup ? b->popup : a->z < b->z;
        });

        for (Window* w : order) {
            float alpha;
            Vec2  offset;
            if (w->popup) {
                float e = easeOutCubic(w->showT);
                alpha   = openEase * e;
                offset  = {-std::round((1 - e) * m.px(10)), 0};
            } else {
                // Panels drop in one after another, left to right.
                float frac = clamp01(w->pos.x / std::max(1.0f, m.display.x));
                float e    = easeOutCubic(m.openT * (1 + kOpenStagger) - kOpenStagger * frac);
                alpha      = e;
                offset     = {0, -std::round((1 - e) * m.px(28))};
            }
            if (alpha <= 0)
                continue;

            auto vertexBase = static_cast<std::uint32_t>(m.vertices.size());
            auto indexBase  = static_cast<std::uint32_t>(m.indices.size());
            for (Vertex v : w->draw.vertices) {
                v.x += offset.x;
                v.y += offset.y;
                v.color = withAlpha(v.color, alpha);
                m.vertices.push_back(v);
            }
            for (std::uint32_t i : w->draw.indices)
                m.indices.push_back(vertexBase + i);
            for (DrawCmd cmd : w->draw.commands) {
                if (cmd.indexCount == 0)
                    continue;
                cmd.clip.x += offset.x;
                cmd.clip.y += offset.y;
                cmd.firstIndex += indexBase;
                m.commands.push_back(cmd);
            }
        }

        for (int i = 0; i < 3; ++i)
            m.mousePressed[i] = m.mouseReleased[i] = false;
        m.keysPressed.clear();
        m.keysPressedOnce.clear();
        m.chars.clear();
        m.inFrame = false;
    }

    bool Context::beginPanel(const char* title) {
        Impl& m = *impl_;
        assert(m.inFrame && "beginPanel() outside of a frame");
        if (!m.open && m.openT <= 0)
            return false;

        const char* fullEnd  = title + std::strlen(title);
        const char* shownEnd = std::strstr(title, "##");
        if (!shownEnd)
            shownEnd = fullEnd;
        std::uint32_t id = hashString(title, fullEnd, kPanelSeed);

        Window* w = m.findWindow(id);
        if (!w)
            w = &m.createWindow(id, title, shownEnd, false);
        m.beginWindow(*w);

        if (m.open && w->placed) {
            float titleH     = m.px(m.style.titleHeight);
            bool  overTitle  = m.hoveredWindow == w && Rect{w->pos.x, w->pos.y, w->width, titleH}.contains(m.mouse);
            bool  overButton = overTitle && m.mouse.x >= w->pos.x + w->width - titleH;
            if (overTitle && m.mousePressed[1])
                w->collapsed = !w->collapsed;
            if (overTitle && m.mousePressed[0] && m.activeId == 0) {
                if (overButton) {
                    m.activeId = id;
                } else {
                    m.dragWindow = w;
                    m.dragOffset = {m.mouse.x - w->pos.x, m.mouse.y - w->pos.y};
                }
            }
            if (m.activeId == id && m.mouseReleased[0]) {
                if (overButton)
                    w->collapsed = !w->collapsed;
                m.activeId = 0;
            }
        }

        // Fully collapsed: nothing to submit, but keep measuring unplaced panels.
        if (w->placed && w->collapsed && w->collapseT <= 0) {
            m.finishWindow(*w);
            m.stack.pop_back();
            return false;
        }
        return true;
    }

    void Context::endPanel() {
        Impl& m = *impl_;
        assert(!m.stack.empty() && !m.stack.back()->popup && "endPanel() without beginPanel()");
        m.finishWindow(*m.stack.back());
        m.stack.pop_back();
        m.lastId = 0;
    }

    bool Context::beginOptions() {
        Impl& m = *impl_;
        if (m.lastId == 0 || m.stack.empty() || !m.lastWindow)
            return false;

        std::uint32_t owner      = m.lastId;
        const char    popupTag[] = "popup";
        std::uint32_t id         = hashString(popupTag, popupTag + 5, owner);
        Window*       w          = m.findWindow(id);
        bool          isOpen     = m.popupId == owner;
        if (!isOpen && (!w || w->showT <= 0))
            return false;
        if (!w) {
            w        = &m.createWindow(id, "", "", true);
            w->owner = owner;
        }
        w->title = m.lastLabel;
        w->showT = stepToward(w->showT, isOpen ? 1.0f : 0.0f, m.dt / (m.animTime() * 0.6f));
        if (!isOpen && w->showT <= 0)
            return false;

        // Beside the parent panel, level with the row it belongs to.
        Window* parent  = m.lastWindow;
        float   spacing = m.px(m.style.panelSpacing);
        float   width   = m.px(m.style.panelWidth);
        float   height  = m.px(m.style.titleHeight) + w->contentHeight;
        float   x       = parent->pos.x + parent->width + spacing;
        if (x + width > m.display.x)
            x = parent->pos.x - spacing - width;
        float y   = std::min(m.lastRect.y, m.display.y - spacing - height);
        w->pos    = {std::max(0.0f, x), std::max(0.0f, y)};
        w->placed = w->measured; // stays hidden for the one frame its height is unknown

        m.beginWindow(*w);
        return true;
    }

    void Context::endOptions() {
        Impl& m = *impl_;
        assert(!m.stack.empty() && m.stack.back()->popup && "endOptions() without beginOptions()");
        m.finishWindow(*m.stack.back());
        m.stack.pop_back();
        m.lastId = 0;
    }

    void Context::columns(int count) {
        Impl& m = *impl_;
        assert(!m.stack.empty() && "columns() outside of a panel");
        Window& w = *m.stack.back();
        if (w.column > 0)
            w.cursorY += m.px(m.style.rowHeight);
        w.columns = std::max(1, count);
        w.column  = 0;
    }

    std::string Context::saveLayout() const {
        std::ostringstream out;
        for (const auto& w : impl_->windows) {
            if (w->popup || !w->placed)
                continue;
            out << w->title << '\t' << static_cast<int>(w->pos.x) << '\t' << static_cast<int>(w->pos.y) << '\t'
                << (w->collapsed ? 1 : 0) << '\n';
        }
        return out.str();
    }

    void Context::loadLayout(const std::string& layout) {
        Impl&              m = *impl_;
        std::istringstream in(layout);
        std::string        line;
        while (std::getline(in, line)) {
            std::size_t tab = line.find('\t');
            if (tab == std::string::npos)
                continue;
            int x = 0, y = 0, collapsed = 0;
            if (std::sscanf(line.c_str() + tab, "\t%d\t%d\t%d", &x, &y, &collapsed) != 3)
                continue;
            std::string    title = line.substr(0, tab);
            SavedPlacement saved{{static_cast<float>(x), static_cast<float>(y)}, collapsed != 0};
            m.savedLayout[title] = saved;
            for (auto& w : m.windows) {
                if (w->popup || w->title != title)
                    continue;
                w->pos       = saved.pos;
                w->collapsed = saved.collapsed;
                w->placed    = true;
            }
        }
    }

    void Context::resetLayout() {
        Impl& m = *impl_;
        m.savedLayout.clear();
        m.columnBottoms.clear();
        for (auto& w : m.windows)
            if (!w->popup)
                w->placed = false;
    }

    DrawData Context::drawData() const {
        const Impl& m = *impl_;
        DrawData    d;
        d.vertices     = m.vertices.data();
        d.vertexCount  = m.vertices.size();
        d.indices      = m.indices.data();
        d.indexCount   = m.indices.size();
        d.commands     = m.commands.data();
        d.commandCount = m.commands.size();
        d.displaySize  = m.display;
        return d;
    }

    FontAtlas Context::fontAtlas() const {
        return {impl_->font.pixels.data(), impl_->font.width, impl_->font.height};
    }

} // namespace snui
