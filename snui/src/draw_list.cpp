#include "internal.h"

#include <algorithm>

namespace snui {

    Rect intersect(Rect a, Rect b) {
        float x0 = std::max(a.x, b.x), y0 = std::max(a.y, b.y);
        float x1 = std::min(a.x + a.w, b.x + b.w), y1 = std::min(a.y + a.h, b.y + b.h);
        return {x0, y0, std::max(0.0f, x1 - x0), std::max(0.0f, y1 - y0)};
    }

    Color lerpColor(Color a, Color b, float t) {
        t         = clamp01(t);
        Color out = 0;
        for (int shift = 0; shift < 32; shift += 8) {
            float ca = static_cast<float>((a >> shift) & 0xFF), cb = static_cast<float>((b >> shift) & 0xFF);
            out |= static_cast<Color>(ca + (cb - ca) * t + 0.5f) << shift;
        }
        return out;
    }

    Color withAlpha(Color c, float alphaScale) {
        float a = static_cast<float>(c >> 24) * clamp01(alphaScale);
        return (c & 0x00FFFFFFu) | static_cast<Color>(a + 0.5f) << 24;
    }

    std::uint32_t hashString(const char* begin, const char* end, std::uint32_t seed) {
        std::uint32_t h = seed ^ 2166136261u; // FNV-1a
        for (const char* p = begin; p < end; ++p) {
            h ^= static_cast<unsigned char>(*p);
            h *= 16777619u;
        }
        return h ? h : 1;
    }

    void DrawList::clear() {
        vertices.clear();
        indices.clear();
        commands.clear();
        clipStack_.clear();
    }

    void DrawList::setClip(Rect clip) {
        if (!commands.empty() && commands.back().indexCount == 0) {
            commands.back().clip = clip;
            return;
        }
        commands.push_back({clip, static_cast<std::uint32_t>(indices.size()), 0});
    }

    void DrawList::pushClip(Rect clip) {
        if (!clipStack_.empty())
            clip = intersect(clip, clipStack_.back());
        clipStack_.push_back(clip);
        setClip(clip);
    }

    void DrawList::popClip() {
        clipStack_.pop_back();
        setClip(clipStack_.empty() ? kNoClip : clipStack_.back());
    }

    void DrawList::reserve(std::size_t vertexCount, std::size_t indexCount) {
        if (commands.empty())
            setClip(clipStack_.empty() ? kNoClip : clipStack_.back());
        commands.back().indexCount += static_cast<std::uint32_t>(indexCount);
        vertices.reserve(vertices.size() + vertexCount);
        indices.reserve(indices.size() + indexCount);
    }

    void DrawList::rect(Rect r, Color color) {
        if (r.w <= 0 || r.h <= 0 || (color >> 24) == 0)
            return;
        reserve(4, 6);
        auto  base = static_cast<std::uint32_t>(vertices.size());
        float u = font->whiteUV.x, v = font->whiteUV.y;
        vertices.push_back({r.x, r.y, u, v, color});
        vertices.push_back({r.x + r.w, r.y, u, v, color});
        vertices.push_back({r.x + r.w, r.y + r.h, u, v, color});
        vertices.push_back({r.x, r.y + r.h, u, v, color});
        for (std::uint32_t i : {0u, 1u, 2u, 0u, 2u, 3u})
            indices.push_back(base + i);
    }

    void DrawList::frame(Rect r, Color color, float thickness) {
        float t = std::min(thickness, std::min(r.w, r.h) * 0.5f);
        rect({r.x, r.y, r.w, t}, color);
        rect({r.x, r.y + r.h - t, r.w, t}, color);
        rect({r.x, r.y + t, t, r.h - 2 * t}, color);
        rect({r.x + r.w - t, r.y + t, t, r.h - 2 * t}, color);
    }

    void DrawList::triangle(Vec2 a, Vec2 b, Vec2 c, Color color) {
        if ((color >> 24) == 0)
            return;
        reserve(3, 3);
        auto  base = static_cast<std::uint32_t>(vertices.size());
        float u = font->whiteUV.x, v = font->whiteUV.y;
        vertices.push_back({a.x, a.y, u, v, color});
        vertices.push_back({b.x, b.y, u, v, color});
        vertices.push_back({c.x, c.y, u, v, color});
        for (std::uint32_t i : {0u, 1u, 2u})
            indices.push_back(base + i);
    }

    void DrawList::text(Vec2 pos, const char* begin, const char* end, Color color) {
        if (begin >= end || (color >> 24) == 0)
            return;
        float x = pos.x, y = std::round(pos.y);
        for (const char* p = begin; p < end;) {
            const Glyph& g = font->glyph(nextCodepoint(p, end));
            if (g.x1 > g.x0) {
                reserve(4, 6);
                auto base = static_cast<std::uint32_t>(vertices.size());
                vertices.push_back({x + g.x0, y + g.y0, g.u0, g.v0, color});
                vertices.push_back({x + g.x1, y + g.y0, g.u1, g.v0, color});
                vertices.push_back({x + g.x1, y + g.y1, g.u1, g.v1, color});
                vertices.push_back({x + g.x0, y + g.y1, g.u0, g.v1, color});
                for (std::uint32_t i : {0u, 1u, 2u, 0u, 2u, 3u})
                    indices.push_back(base + i);
            }
            x += g.advance;
        }
    }

} // namespace snui
