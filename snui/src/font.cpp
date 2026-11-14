#include "internal.h"

#define STB_TRUETYPE_IMPLEMENTATION
#define STBTT_STATIC
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wunused-function"
#pragma GCC diagnostic ignored "-Wmissing-field-initializers"
#endif
#include "stb_truetype.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace snui {

    namespace {

        // Rows of solid white appended below the packed glyphs; shapes sample them.
        constexpr int kWhiteRows   = 4;
        constexpr int kOversampleX = 2;

        const int     kExtraCodepoints[] = {0x2013, 0x2014, 0x2022, 0x2026};
        constexpr int kExtraCount        = static_cast<int>(sizeof(kExtraCodepoints) / sizeof(int));

        Glyph makeGlyph(const stbtt_packedchar& c, int width, int height) {
            Glyph g;
            g.x0      = c.xoff;
            g.y0      = c.yoff;
            g.x1      = c.xoff2;
            g.y1      = c.yoff2;
            g.u0      = static_cast<float>(c.x0) / static_cast<float>(width);
            g.v0      = static_cast<float>(c.y0) / static_cast<float>(height);
            g.u1      = static_cast<float>(c.x1) / static_cast<float>(width);
            g.v1      = static_cast<float>(c.y1) / static_cast<float>(height);
            g.advance = c.xadvance;
            return g;
        }

    } // namespace

    bool Font::bake(const unsigned char* data, float pixelSize) {
        stbtt_fontinfo info;
        int            offset = stbtt_GetFontOffsetForIndex(data, 0);
        if (offset < 0 || !stbtt_InitFont(&info, data, offset))
            return false;

        int ascentUnits, descentUnits, lineGap;
        stbtt_GetFontVMetrics(&info, &ascentUnits, &descentUnits, &lineGap);
        float fontScale = stbtt_ScaleForPixelHeight(&info, pixelSize);
        ascent          = static_cast<float>(ascentUnits) * fontScale;
        descent         = static_cast<float>(descentUnits) * fontScale;

        std::vector<stbtt_packedchar> ascii(95), latin1(96), extra(kExtraCount);
        stbtt_pack_range              ranges[3]    = {};
        ranges[0].font_size                        = pixelSize;
        ranges[0].first_unicode_codepoint_in_range = 32;
        ranges[0].num_chars                        = 95;
        ranges[0].chardata_for_range               = ascii.data();
        ranges[1].font_size                        = pixelSize;
        ranges[1].first_unicode_codepoint_in_range = 160;
        ranges[1].num_chars                        = 96;
        ranges[1].chardata_for_range               = latin1.data();
        ranges[2].font_size                        = pixelSize;
        ranges[2].array_of_unicode_codepoints      = const_cast<int*>(kExtraCodepoints);
        ranges[2].num_chars                        = kExtraCount;
        ranges[2].chardata_for_range               = extra.data();

        // Grow the atlas until everything fits.
        for (int size = 256; size <= 4096; size *= 2) {
            int                       packHeight = size - kWhiteRows;
            std::vector<std::uint8_t> bitmap(static_cast<std::size_t>(size) * size, 0);
            stbtt_pack_context        pack;
            if (!stbtt_PackBegin(&pack, bitmap.data(), size, packHeight, 0, 1, nullptr))
                return false;
            stbtt_PackSetOversampling(&pack, kOversampleX, 1);
            int ok = stbtt_PackFontRanges(&pack, data, 0, ranges, 3);
            stbtt_PackEnd(&pack);
            if (!ok)
                continue;

            for (std::size_t i = static_cast<std::size_t>(packHeight) * size; i < bitmap.size(); ++i)
                bitmap[i] = 255;

            pixels = std::move(bitmap);
            width = height = size;
            whiteUV        = {0.5f, (static_cast<float>(size) - kWhiteRows * 0.5f) / static_cast<float>(size)};

            latin_.assign(256, Glyph{});
            for (int i = 0; i < 95; ++i)
                latin_[32 + i] = makeGlyph(ascii[i], size, size);
            for (int i = 0; i < 96; ++i)
                latin_[160 + i] = makeGlyph(latin1[i], size, size);
            extra_.clear();
            for (int i = 0; i < kExtraCount; ++i)
                extra_[static_cast<std::uint32_t>(kExtraCodepoints[i])] = makeGlyph(extra[i], size, size);
            return true;
        }
        return false;
    }

    const Glyph& Font::glyph(std::uint32_t codepoint) const {
        if (codepoint < 256) {
            if (codepoint >= 32 && (codepoint < 127 || codepoint >= 160))
                return latin_[codepoint];
            return latin_['?'];
        }
        auto it = extra_.find(codepoint);
        return it != extra_.end() ? it->second : latin_['?'];
    }

    float Font::textWidth(const char* begin, const char* end) const {
        float w = 0;
        for (const char* p = begin; p < end;)
            w += glyph(nextCodepoint(p, end)).advance;
        return w;
    }

    std::uint32_t nextCodepoint(const char*& p, const char* end) {
        auto          byte = [&](const char* q) { return static_cast<std::uint32_t>(static_cast<unsigned char>(*q)); };
        std::uint32_t c    = byte(p++);
        if (c < 0x80)
            return c;

        int extra = (c >= 0xF0 && c < 0xF8) ? 3 : (c >= 0xE0 && c < 0xF0) ? 2 : (c >= 0xC0 && c < 0xE0) ? 1 : -1;
        if (extra < 0)
            return 0xFFFD;
        std::uint32_t cp = c & (0x3Fu >> extra);
        for (int i = 0; i < extra; ++i) {
            if (p >= end || (byte(p) & 0xC0) != 0x80)
                return 0xFFFD;
            cp = (cp << 6) | (byte(p++) & 0x3F);
        }
        return cp;
    }

} // namespace snui
