#include "internal.h"

#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>

namespace snui {

    namespace {

        constexpr float kHoverTime  = 0.08f;
        constexpr float kToggleTime = 0.12f;

        const char* visibleEnd(const char* label) {
            const char* end = std::strstr(label, "##");
            return end ? end : label + std::strlen(label);
        }

        void appendUtf8(std::string& out, std::uint32_t cp) {
            if (cp < 0x80) {
                out += static_cast<char>(cp);
            } else if (cp < 0x800) {
                out += static_cast<char>(0xC0 | (cp >> 6));
                out += static_cast<char>(0x80 | (cp & 0x3F));
            } else if (cp < 0x10000) {
                out += static_cast<char>(0xE0 | (cp >> 12));
                out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                out += static_cast<char>(0x80 | (cp & 0x3F));
            } else {
                out += static_cast<char>(0xF0 | (cp >> 18));
                out += static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
                out += static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
                out += static_cast<char>(0x80 | (cp & 0x3F));
            }
        }

        void popCodepoint(std::string& s) {
            while (!s.empty()) {
                auto c = static_cast<unsigned char>(s.back());
                s.pop_back();
                if ((c & 0xC0) != 0x80)
                    break;
            }
        }

    } // namespace

    // ---- Layout and shared widget behaviour ------------------------------------

    Rect Context::Impl::nextRect() {
        assert(!stack.empty() && "widget outside of a panel");
        Window& w    = *stack.back();
        float   rowH = px(style.rowHeight);
        if (w.columns <= 1) {
            Rect r{w.pos.x, w.cursorY, w.width, rowH};
            w.cursorY += rowH;
            return r;
        }
        // Cell edges are rounded individually so neighbours never leave a seam.
        auto edge = [&](int i) {
            return w.pos.x + std::round(w.width * static_cast<float>(i) / static_cast<float>(w.columns));
        };
        Rect r{edge(w.column), w.cursorY, edge(w.column + 1) - edge(w.column), rowH};
        if (++w.column == w.columns) {
            w.columns = 1;
            w.column  = 0;
            w.cursorY += rowH;
        }
        return r;
    }

    float Context::Impl::baseline(Rect r) const {
        return std::round(r.y + (r.h - (font.ascent - font.descent)) * 0.5f + font.ascent);
    }

    Rect Context::Impl::fieldRect(Rect r) const {
        float insetX = px(4), insetY = px(3);
        return {r.x + insetX, r.y + insetY, r.w - 2 * insetX, r.h - 2 * insetY};
    }

    void Context::Impl::rowText(
        Window&     w,
        Rect        r,
        const char* begin,
        const char* end,
        Color       color,
        bool        centered,
        float       rightInset
    ) {
        float pad       = px(style.textPadding);
        float available = r.w - 2 * pad - rightInset;
        float textW     = font.textWidth(begin, end);
        bool  overflow  = textW > available;
        float x         = r.x + pad;
        if (centered && !overflow)
            x = r.x + (r.w - rightInset - textW) * 0.5f;
        if (overflow)
            w.draw.pushClip({r.x + pad, r.y, std::max(0.0f, available), r.h});
        w.draw.text({std::round(x), baseline(r)}, begin, end, color);
        if (overflow)
            w.draw.popClip();
    }

    void Context::Impl::rowPair(
        Window&            w,
        Rect               r,
        const char*        label,
        const char*        labelEnd,
        const std::string& value,
        Color              labelColor,
        Color              valueColor
    ) {
        float pad = px(style.textPadding);
        if (label == labelEnd) {
            rowText(w, r, value.c_str(), value.c_str() + value.size(), valueColor, false);
            return;
        }
        const char* begin  = value.c_str();
        const char* end    = begin + value.size();
        float       valueW = std::min(font.textWidth(begin, end), r.w - 2 * pad);
        w.draw.text({std::round(r.x + r.w - pad - valueW), baseline(r)}, begin, end, valueColor);
        rowText(w, r, label, labelEnd, labelColor, false, valueW + pad);
    }

    void Context::Impl::chevron(Window& w, Vec2 center, float angle, Color color) {
        float c = std::cos(angle), s = std::sin(angle);
        float halfW = px(4), halfH = px(2);
        auto  point = [&](float x, float y) { return Vec2{center.x + x * c - y * s, center.y + x * s + y * c}; };
        w.draw.triangle(point(-halfW, -halfH), point(halfW, -halfH), point(0, halfH), color);
    }

    // Allocates the next cell, runs hover/click logic and draws the row background.
    Item Context::Impl::item(const char* label, unsigned flags) {
        Window& w = *stack.back();
        Item    it;
        it.window   = &w;
        it.rect     = nextRect();
        it.labelEnd = visibleEnd(label);
        it.id       = hashString(label, label + std::strlen(label), w.id);

        bool  hasOptions  = (flags & Options) != 0;
        float optionsW    = optionsWidth();
        bool  interactive = open && w.placed && hoveredWindow == &w && !dragWindow;
        it.hovered =
            interactive && it.rect.contains(mouse) && w.rect.contains(mouse) && (activeId == 0 || activeId == it.id);
        it.inOptions = hasOptions && mouse.x >= it.rect.x + it.rect.w - optionsW;

        bool released = false;
        if (it.hovered && mousePressed[0]) {
            activeId        = it.id;
            activeInOptions = it.inOptions;
            it.pressed      = !it.inOptions;
        }
        if (activeId == it.id) {
            it.held = mouseDown[0] && !activeInOptions;
            if (mouseReleased[0]) {
                released = it.hovered;
                activeId = 0;
            }
        }
        bool rightPressed = it.hovered && mousePressed[1];
        it.clicked        = released && !(hasOptions && (it.inOptions || activeInOptions));
        it.rightClicked   = rightPressed && !hasOptions;

        bool optionsClicked = hasOptions && ((released && it.inOptions && activeInOptions) || rightPressed);
        if (optionsClicked && popupClosedByPress != it.id)
            popupId = popupId == it.id ? 0 : it.id;

        it.hoverT = animate(it.id, (it.hovered || activeId == it.id) ? 1.0f : 0.0f, kHoverTime);
        if (flags & kNoHover) {
            w.draw.rect(it.rect, style.rowBg);
        } else {
            w.draw.rect(it.rect, lerpColor(style.rowBg, style.rowHover, it.hoverT));
            // Accent marker on the left edge of the row under the cursor.
            w.draw.rect({it.rect.x, it.rect.y, px(2), it.rect.h}, withAlpha(style.accent, it.hoverT));
        }

        if (hasOptions) {
            Color color = popupId == it.id
                ? style.accent
                : lerpColor(style.indicatorOff, style.text, it.hovered && it.inOptions ? 1.0f : 0.0f);
            chevron(
                w,
                {it.rect.x + it.rect.w - std::round(optionsW * 0.5f), it.rect.y + it.rect.h * 0.5f},
                -1.5707963f,
                color
            );
        }

        lastId   = it.id;
        lastRect = it.rect;
        lastLabel.assign(label, it.labelEnd);
        lastWindow = &w;
        return it;
    }

    // ---- Widgets --------------------------------------------------------------

    void Context::label(const char* text, bool centered) {
        Impl&   m = *impl_;
        Window& w = *m.stack.back();
        Rect    r = m.nextRect();
        w.draw.rect(r, m.style.rowBg);
        m.rowText(w, r, text, visibleEnd(text), m.style.text, centered);
        m.lastId = 0;
    }

    bool Context::button(const char* label, unsigned flags) {
        Impl& m    = *impl_;
        Item  it   = m.item(label, flags | kNoHover);
        Rect  chip = m.fieldRect(it.rect);
        if (flags & Options)
            chip.w -= m.optionsWidth() - m.px(4);
        float held = m.animate(it.id + 1, it.held ? 1.0f : 0.0f, kHoverTime);
        Color fill = lerpColor(m.style.rowHover, m.style.accent, 0.3f * it.hoverT);
        it.window->draw.rect(chip, lerpColor(fill, m.style.accent, held));
        it.window->draw.frame(chip, lerpColor(m.style.border, m.style.accent, std::max(it.hoverT, held)), m.hairline());
        m.rowText(*it.window, chip, label, it.labelEnd, lerpColor(m.style.text, m.style.titleText, held), true);
        return it.clicked;
    }

    bool Context::toggle(const char* label, bool* value, unsigned flags) {
        Impl& m  = *impl_;
        Item  it = m.item(label, flags);
        if (it.clicked)
            *value = !*value;

        float on = easeInOut(m.animate(it.id + 1, *value ? 1.0f : 0.0f, kToggleTime));
        Rect  r  = it.rect;
        // Square in front of the label: hollow while off, filled with the accent while on.
        float pad = m.px(m.style.textPadding), size = m.px(9);
        Rect  box{r.x + pad, r.y + std::round((r.h - size) * 0.5f), size, size};
        it.window->draw.frame(box, lerpColor(m.style.indicatorOff, m.style.accent, on), m.hairline());
        it.window->draw.rect(box, withAlpha(m.style.accent, on));

        float indent     = size + m.px(7);
        float rightInset = (flags & Options) ? std::max(0.0f, m.optionsWidth() - pad) : 0.0f;
        m.rowText(
            *it.window,
            {r.x + indent, r.y, r.w - indent, r.h},
            label,
            it.labelEnd,
            lerpColor(m.style.text, m.style.titleText, on),
            false,
            rightInset
        );
        return it.clicked;
    }

    bool Context::Impl::sliderImpl(const char* label, float* t, const char* text, unsigned flags) {
        Item it = item(label, flags);
        Rect r  = it.rect;
        if (flags & Options)
            r.w -= optionsWidth() - px(style.textPadding);

        // The text sits above a thin track that runs along the bottom of the row.
        float pad = px(style.textPadding), trackH = std::max(1.0f, px(2)), below = px(4);
        Rect  track{r.x + pad, r.y + r.h - below - trackH, r.w - 2 * pad, trackH};

        bool changed = false;
        if (it.held && track.w > 0) {
            float newT = clamp01((mouse.x - track.x) / track.w);
            changed    = newT != *t;
            *t         = newT;
        }

        Window& w    = *it.window;
        float   fill = std::round(track.w * clamp01(*t));
        float   grab = std::max(it.hoverT, animate(it.id + 1, it.held ? 1.0f : 0.0f, kHoverTime));
        w.draw.rect(track, style.border);
        w.draw.rect({track.x, track.y, fill, track.h}, style.accent);
        // Handle, only while the row is hovered or being dragged.
        float handleW = std::max(2.0f, px(2)), handleH = trackH + 2 * px(2);
        float handleX = std::clamp(track.x + fill - handleW * 0.5f, track.x, track.x + track.w - handleW);
        w.draw.rect({std::round(handleX), track.y - px(2), handleW, handleH}, withAlpha(style.titleText, grab));
        rowText(
            w,
            {r.x, r.y, r.w, r.h - below - trackH + px(1)},
            text,
            text + std::strlen(text),
            lerpColor(style.text, style.titleText, grab),
            false
        );
        return changed;
    }

#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-nonliteral"
#endif

    bool Context::slider(const char* label, float* value, float min, float max, const char* format, unsigned flags) {
        char text[128];
        if (format)
            std::snprintf(text, sizeof text, format, static_cast<double>(*value));
        else
            std::snprintf(
                text,
                sizeof text,
                "%.*s: %.2f",
                static_cast<int>(visibleEnd(label) - label),
                label,
                static_cast<double>(*value)
            );

        float range = max - min;
        float t     = range != 0 ? (*value - min) / range : 0.0f;
        if (!impl_->sliderImpl(label, &t, text, flags))
            return false;
        float next    = min + t * range;
        bool  changed = next != *value;
        *value        = next;
        return changed;
    }

    bool Context::slider(const char* label, int* value, int min, int max, const char* format, unsigned flags) {
        char text[128];
        if (format)
            std::snprintf(text, sizeof text, format, *value);
        else
            std::snprintf(text, sizeof text, "%.*s: %d", static_cast<int>(visibleEnd(label) - label), label, *value);

        auto  range = static_cast<float>(max - min);
        float t     = range != 0 ? static_cast<float>(*value - min) / range : 0.0f;
        if (!impl_->sliderImpl(label, &t, text, flags))
            return false;
        int  next    = min + static_cast<int>(std::lround(t * range));
        bool changed = next != *value;
        *value       = next;
        return changed;
    }

#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

    bool Context::cycle(const char* label, int* index, const char* const* items, int count) {
        Impl& m       = *impl_;
        Item  it      = m.item(label, NoFlags);
        bool  changed = false;
        if (count > 0) {
            if (*index < 0 || *index >= count)
                *index = 0;
            if (it.clicked)
                *index = (*index + 1) % count;
            if (it.rightClicked)
                *index = (*index + count - 1) % count;
            changed = it.clicked || it.rightClicked;
        }

        m.rowPair(
            *it.window,
            it.rect,
            label,
            it.labelEnd,
            count > 0 ? items[*index] : "",
            m.style.text,
            m.style.accent
        );
        return changed;
    }

    bool Context::cycle(const char* label, int* index, std::initializer_list<const char*> items) {
        return cycle(label, index, items.begin(), static_cast<int>(items.size()));
    }

    bool Context::inputText(const char* label, std::string* text) {
        Impl& m  = *impl_;
        Item  it = m.item(label, NoFlags);
        if (it.clicked) {
            m.focusId  = it.id;
            m.listenId = 0;
        }

        bool focused = m.focusId == it.id;
        bool changed = false;
        if (focused) {
            m.focusSeen = true;
            if (m.mousePressed[0] && !it.hovered)
                m.focusId = 0;
            for (std::uint32_t cp : m.chars) {
                appendUtf8(*text, cp);
                changed = true;
            }
            for (Key key : m.keysPressed) {
                if (key == Key::Backspace && !text->empty()) {
                    popCodepoint(*text);
                    changed = true;
                } else if (key == Key::Enter || key == Key::Escape) {
                    m.focusId = 0;
                }
            }
            // Consumed: nothing else should react to this frame's typing.
            m.chars.clear();
            m.keysPressed.clear();
            m.keysPressedOnce.clear();
        }

        Window& w     = *it.window;
        Rect    field = m.fieldRect(it.rect);
        w.draw.rect(field, m.style.fieldBg);
        w.draw.frame(field, focused ? m.style.accent : m.style.border, m.hairline());

        float pad = m.px(m.style.textPadding) - (field.x - it.rect.x);
        Rect  inner{field.x + pad, field.y, field.w - 2 * pad, field.h};
        float y = m.baseline(it.rect);
        if (text->empty() && !focused) {
            m.rowText(w, it.rect, label, it.labelEnd, m.style.textDim, false);
        } else {
            const char* begin = text->c_str();
            const char* end   = begin + text->size();
            float       textW = m.font.textWidth(begin, end);
            // Keep the caret in view once the text is wider than the field.
            float x = inner.x + std::min(0.0f, inner.w - 1 - textW);
            w.draw.pushClip(inner);
            w.draw.text({std::round(x), y}, begin, end, m.style.text);
            if (focused && std::fmod(m.time, 1.0) < 0.5) {
                float caretH = std::round(m.font.ascent - m.font.descent) - m.px(4);
                w.draw.rect(
                    {std::round(x + textW), std::round(field.y + (field.h - caretH) * 0.5f), 1, caretH},
                    m.style.text
                );
            }
            w.draw.popClip();
        }
        return changed;
    }

    bool Context::inputText(const char* label, char* buffer, std::size_t bufferSize) {
        if (bufferSize == 0)
            return false;
        std::string text(buffer);
        if (!inputText(label, &text))
            return false;
        // Drop whole codepoints until it fits again.
        while (text.size() >= bufferSize)
            popCodepoint(text);
        bool changed = text != buffer;
        std::memcpy(buffer, text.c_str(), text.size() + 1);
        return changed;
    }

    bool Context::keybind(const char* label, Key* key) {
        Impl& m  = *impl_;
        Item  it = m.item(label, NoFlags);
        if (it.clicked) {
            m.listenId = m.listenId == it.id ? 0 : it.id;
            m.focusId  = 0;
        }

        bool changed = false;
        if (m.listenId == it.id) {
            m.listenSeen = true;
            if (m.mousePressed[0] && !it.hovered)
                m.listenId = 0;
            if (!m.keysPressedOnce.empty()) {
                Key pressed = m.keysPressedOnce.front();
                if (pressed != Key::Escape) {
                    Key next = (pressed == Key::Backspace || pressed == Key::Delete) ? Key::None : pressed;
                    changed  = next != *key;
                    *key     = next;
                }
                m.listenId = 0;
                // Consumed, so the freshly bound key does not fire this frame.
                m.keysPressed.clear();
                m.keysPressedOnce.clear();
            }
        }

        bool        listening = m.listenId == it.id;
        const char* name      = listening ? "..." : keyName(*key);
        const char* nameEnd   = name + std::strlen(name);

        // The key sits in a cap at the right end of the row.
        Window& w   = *it.window;
        Rect    r   = it.rect;
        float   pad = m.px(m.style.textPadding), inner = m.px(6);
        float   capW = std::min(std::max(m.font.textWidth(name, nameEnd) + 2 * inner, m.px(26)), r.w - 2 * pad);
        Rect    cap  = m.fieldRect(r);
        cap.x        = r.x + r.w - pad - capW;
        cap.w        = capW;
        w.draw.rect(cap, m.style.fieldBg);
        w.draw.frame(cap, listening ? m.style.accent : m.style.border, m.hairline());
        m.rowText(
            w,
            {cap.x - pad + inner, cap.y, cap.w + 2 * (pad - inner), cap.h},
            name,
            nameEnd,
            listening ? m.style.accent : m.style.text,
            true
        );
        m.rowText(w, r, label, it.labelEnd, m.style.text, false, capW + pad);
        return changed;
    }

} // namespace snui
