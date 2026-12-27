// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 D3 Font Studio authors
//
// This file is part of D3 Font Studio, free software under the GNU General
// Public License, version 3 or any later version. See LICENSE for details.

// Glyph rendering and packing.
//
// The DAT layout and the packing order follow ExportUnicodeFontToDoom3 v1.2. The glyph images come from a
// newer FreeType (2.15 instead of 2.2.1), so pixels and metrics differ from the original tool: the old
// auto-hinter gave letters of the same height different pixel heights at small sizes.
#include "fontcore.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>

#include <ft2build.h>
#include FT_FREETYPE_H
#include FT_OUTLINE_H
#include FT_FONT_FORMATS_H

namespace fc {

struct FontImpl {
    FT_Library library = nullptr;
    FT_Face face = nullptr;
    std::vector<uint8_t> data;  // must live as long as the face
};

Font::Font() : impl_(new FontImpl) { FT_Init_FreeType(&impl_->library); }

Font::~Font() {
    unload();
    if (impl_->library) FT_Done_FreeType(impl_->library);
    delete impl_;
}

void Font::unload() {
    if (impl_->face) FT_Done_Face(impl_->face);
    impl_->face = nullptr;
    impl_->data.clear();
}

bool Font::load(const std::string& path) {
    unload();
    if (!impl_->library || !readFile(path, impl_->data) || impl_->data.empty()) return false;
    if (FT_New_Memory_Face(impl_->library, impl_->data.data(), (FT_Long)impl_->data.size(), 0, &impl_->face)) {
        impl_->face = nullptr;
        return false;
    }
    return true;
}

bool Font::loaded() const { return impl_->face != nullptr; }
std::string Font::family() const { return loaded() && impl_->face->family_name ? impl_->face->family_name : ""; }
std::string Font::style() const { return loaded() && impl_->face->style_name ? impl_->face->style_name : ""; }
bool Font::hasChar(uint32_t u) const { return loaded() && FT_Get_Char_Index(impl_->face, u) != 0; }

bool Font::renderChar(uint32_t unicode, int pixelSize, std::vector<uint8_t>& grey,
                      int& width, int& height, int& left, int& top, int& advance) const {
    if (!loaded()) return false;
    FT_Face face = impl_->face;
    if (FT_Set_Pixel_Sizes(face, 0, pixelSize)) return false;
    if (FT_Load_Glyph(face, FT_Get_Char_Index(face, unicode), FT_LOAD_RENDER)) return false;
    FT_GlyphSlot slot = face->glyph;
    if (slot->bitmap.pixel_mode != FT_PIXEL_MODE_GRAY) return false;
    width = slot->bitmap.width;
    height = slot->bitmap.rows;
    left = slot->bitmap_left;
    top = slot->bitmap_top;
    advance = (int)(slot->advance.x >> 6);
    grey.assign((size_t)width * height, 0);
    for (int y = 0; y < height; ++y)
        memcpy(&grey[(size_t)y * width], slot->bitmap.buffer + y * slot->bitmap.pitch, width);
    return true;
}

// ---------------------------------------------------------------- title
std::string cleanTitle(const std::string& raw, const Log& log, int maxLength) {
    std::string title;
    for (unsigned char c : raw) {
        if (c == ' ' || c < 32 || c >= 127 || strchr("\\/:*?\"<>|", c)) c = '_';
        title += (char)c;
    }
    if ((int)title.size() > maxLength) {
        std::string cut = title.substr(0, maxLength);
        log(Level::Warning,
            tr("Имя шрифта слишком длинное для формата DAT: '", "Font title is too long for the DAT format: '") + title +
                tr("', обрезано до '", "', truncated to '") + cut + "'.");
        title = cut;
    }
    return title;
}

namespace {

struct Rect {
    int x = 0, y = 0, w = 0, h = 0;
    int area() const { return w * h; }
};

struct Bitmap {
    int width = 0, height = 0;  // size reported to the packer
    int left = 0, top = 0;
    float advance = 0;
    std::vector<uint8_t> rgba;  // empty when the glyph has no pixels
};

// Loads and renders one glyph into the FreeType slot.
bool loadSlot(FT_Face face, unsigned glyphIndex, int bolding, bool light) {
    // TrueType fonts are hinted by FreeType itself, not by the instructions inside the font: at 12 pt those
    // lose the dots of "i" and "j" in some fonts (Microgramma), and FreeType 2.2.1 as built here never ran them.
    FT_Int32 target = light ? FT_LOAD_TARGET_LIGHT : FT_LOAD_TARGET_NORMAL;
    if (strcmp(FT_Get_Font_Format(face), "TrueType") == 0) target |= FT_LOAD_FORCE_AUTOHINT;
    if (bolding != 0) {
        if (FT_Load_Glyph(face, glyphIndex, FT_LOAD_NO_BITMAP | target)) return false;
        if (FT_Outline_Embolden(&face->glyph->outline, bolding)) return false;
        return FT_Render_Glyph(face->glyph, FT_RENDER_MODE_NORMAL) == 0;
    }
    return FT_Load_Glyph(face, glyphIndex, FT_LOAD_RENDER | target) == 0;
}

bool loadGlyph(FT_Face face, unsigned glyphIndex, XFix fix, int padding, int bolding, bool light, Bitmap& out) {
    if (!loadSlot(face, glyphIndex, bolding, light)) return false;
    FT_GlyphSlot slot = face->glyph;
    const FT_Bitmap& bm = slot->bitmap;
    const int gw = bm.width, gh = bm.rows;
    out = Bitmap();
    out.width = gw;
    out.height = gh;
    out.left = slot->bitmap_left;
    out.top = slot->bitmap_top;
    out.advance = float((slot->advance.x + 32) >> 6);  // whole pixels, rounded
    if (gw == 0 || gh == 0) return true;
    if (bm.pixel_mode != FT_PIXEL_MODE_GRAY && bm.pixel_mode != FT_PIXEL_MODE_MONO) return false;

    int xPad = 0;
    if (fix == XFix::Glyph) xPad = std::max(out.left, 0);
    else if (fix == XFix::Font) xPad = padding + out.left;

    const int sw = std::max(gw + xPad, 1);
    out.width = sw;
    out.rgba.assign((size_t)sw * gh * 4, 0);
    for (int y = 0; y < gh; ++y) {
        const uint8_t* line = bm.buffer + y * bm.pitch;
        for (int x = 0; x < gw; ++x) {
            const int dx = xPad + x;
            if (dx < 0 || dx >= sw) continue;  // only possible with legacyPadding
            uint8_t* px = &out.rgba[((size_t)y * sw + dx) * 4];
            px[0] = px[1] = px[2] = 0xFF;
            px[3] = bm.pixel_mode == FT_PIXEL_MODE_GRAY ? line[x] : (line[x >> 3] & (0x80 >> (x & 7)) ? 255 : 0);
        }
    }
    return true;
}

void blit(const Bitmap& src, Page& dst, int x, int y) {
    if (src.rgba.empty()) return;
    const int x0 = std::max(x, 0), y0 = std::max(y, 0);
    const int x1 = std::min(x + src.width, dst.width), y1 = std::min(y + src.height, dst.height);
    for (int dy = y0; dy < y1; ++dy) {
        if (x1 <= x0) break;
        // Same clipping as the original: the source always starts at its own origin.
        const uint8_t* from = &src.rgba[(size_t)(dy - y0) * src.width * 4];
        memcpy(&dst.rgba[((size_t)dy * dst.width + x0) * 4], from, (size_t)(x1 - x0) * 4);
    }
}

struct Packer {
    Page page;
    std::vector<Rect> free;

    Packer(const std::string& name, int awayFromEdge, bool hirez) {
        page.name = name;
        page.width = page.height = hirez ? 512 : 256;
        page.rgba.assign((size_t)page.width * page.height * 4, 0);
        const int edge = hirez ? awayFromEdge * 2 : awayFromEdge;
        free.push_back({edge, edge, page.width - edge, page.height - edge});
    }

    static int powerOfTwo(int v) {
        int p = 1;
        while (p < v) p <<= 1;
        return p;
    }

    static Rect padded(const Bitmap& g, bool compact) {
        Rect r;
        r.w = g.width;
        r.h = g.height;
        if (compact) {
            r.w += 5;
            r.h += 5;
        } else {
            if (r.w > 0) r.w = powerOfTwo(r.w + 5);
            if (r.h > 0) r.h = powerOfTwo(r.h + 5);
        }
        return r;
    }

    int bestFit(const Bitmap& g, bool compact) const {
        const Rect r = padded(g, compact);
        int best = -1, bestArea = 0x0fffffff;
        for (size_t i = 0; i < free.size(); ++i)
            if (r.w <= free[i].w && r.h <= free[i].h && free[i].area() < bestArea) {
                best = (int)i;
                bestArea = free[i].area();
            }
        return best;
    }

    // Returns false (and an empty rectangle) if the glyph does not fit.
    bool add(const Bitmap& g, bool compact, Rect& placed) {
        placed = Rect();
        const int best = bestFit(g, compact);
        if (best < 0) return false;
        const Rect o = free[best];
        const Rect r = padded(g, compact);
        blit(g, page, o.x, o.y);
        free.erase(free.begin() + best);

        const Rect top{o.x + r.w, o.y, o.w - r.w, r.h};
        if (top.w > 0 && top.h > 0) free.push_back(top);
        const Rect below{o.x, o.y + r.h, r.w, o.h - r.h};
        if (below.w > 0 && top.h > 0) free.push_back(below);  // "top.h" as in the original
        const Rect corner{o.x + r.w, o.y + r.h, o.w - r.w, o.h - r.h};
        if (corner.w > 0 && corner.h > 0) free.push_back(corner);

        placed = {o.x, o.y, g.width, g.height};
        return true;
    }
};

int roundToInt(double f) { return (int)(f >= 0.0 ? f + 0.5 : f - 0.5); }

std::string lower(std::string s) {
    for (char& c : s) c = (char)tolower((unsigned char)c);
    return s;
}

std::string describeChar(int byte, int unicode) {
    char buf[48];
    snprintf(buf, sizeof buf, "0x%02X (U+%04X)", byte, unicode < 0 ? 0 : unicode);
    return buf;
}

class Exporter {
public:
    Exporter(const Options& o, FT_Face face, const std::string& title, const Log& log)
        : opt(o), face(face), title(title), log(log) {}

    bool run(int size, SizeResult& out) {
        out.size = size;
        out.hirez = opt.hirez;
        if (FT_Set_Char_Size(face, (opt.hirez ? size * 2 : size) * 64, 0, 0, 0)) {
            log(Level::Error, tr("Не удалось задать размер шрифта ", "Unable to set the font size ") + std::to_string(size));
            return false;
        }
        if (!measure(out.padding)) return false;
        packers.clear();
        used.clear();
        oversized = 0;

        for (int code = 0; code < 256; ++code) {
            const uint32_t uni = opt.map.uni[code] < 0 ? 0 : (uint32_t)opt.map.uni[code];
            const bool ok = opt.placeAtPath.empty() ? exportChar(uni, code, out) : exportAtPlace(uni, code, out);
            if (!ok) {
                if (!reported)
                    log(Level::Error, tr("Не удалось экспортировать символ ", "Unable to export character ") + describeChar(code, (int)uni));
                return false;
            }
        }
        if (oversized)
            log(Level::Warning, std::to_string(oversized) + tr(" символ(ов) не помещается на текстуре и будет пустым; уменьшите размер.",
                                                                " glyph(s) do not fit on a texture page and will be blank; use a smaller size."));
        out.pages.clear();
        for (Packer& p : packers) out.pages.push_back(std::move(p.page));
        return true;
    }

    std::vector<GlyphDesc> placeAt;  // 256 entries when used

private:
    const Options& opt;
    FT_Face face;
    std::string title;
    const Log& log;
    std::vector<Packer> packers;
    std::vector<std::pair<unsigned, int>> used;  // glyph index -> first byte code
    int oversized = 0;
    bool reported = false;

    bool measure(int& padding) {
        padding = 0;
        int negative = 0, positive = 0;
        for (int code = 0; code < 256; ++code) {
            const uint32_t uni = opt.legacyPadding ? (uint32_t)code : (opt.map.uni[code] < 0 ? 0u : (uint32_t)opt.map.uni[code]);
            if (!loadSlot(face, FT_Get_Char_Index(face, uni), opt.bolding, opt.lightHinting)) {
                log(Level::Error, tr("Не удалось загрузить символ ", "Unable to load character ") + describeChar(code, (int)uni) +
                                      (opt.bolding ? tr(" (для растровых шрифтов жирность не поддерживается)",
                                                        " (bolding is not supported for bitmap fonts)")
                                                   : std::string()));
                return false;
            }
            const int left = face->glyph->bitmap_left;
            if (left > 0) ++positive;
            if (left < 0) {
                ++negative;
                padding = std::max(padding, -left);
            }
        }
        if (opt.noXOffsetWarnings || positive + negative == 0) return true;
        if (opt.xfix == XFix::None)
            log(Level::Warning, std::to_string(positive + negative) +
                                    tr(" из 256 символов имеют смещение по X; без исправления игра отрисует их плохо.",
                                       " out of 256 characters have an x offset; the default Doom 3 renderer will draw them poorly without a fix."));
        else if (opt.xfix == XFix::Glyph && negative > 0)
            log(Level::Warning, std::to_string(negative) +
                                    tr(" из 256 символов имеют отрицательное смещение по X; режим 'font' это учитывает.",
                                       " out of 256 characters have a negative x offset; the 'font' fix type accounts for it."));
        else if (opt.xfix == XFix::Font)
            log(Level::Info, tr("Чтобы символы не обрезались слева, все сдвинуты на ", "So that no glyph is clipped on the left, all are shifted by ") +
                                 std::to_string(padding) + tr(" пикс.", " pixels."));
        return true;
    }

    std::string pageName(int index, int size) const {
        return title + "_" + std::to_string(index + opt.startFileNumber) + "_" + std::to_string(size);
    }

    bool finishDesc(GlyphDesc& d, const Bitmap& g, const Rect& r, const Page& page, const SizeResult& out) {
        d = GlyphDesc();
        d.imageWidth = r.w;
        d.imageHeight = r.h;
        d.s = float(r.x) / page.width;
        d.s2 = float(r.x + r.w) / page.width;
        d.t = float(r.y) / page.height;
        d.t2 = float(r.y + r.h) / page.height;
        d.top = g.top;
        d.pitch = r.w;
        d.height = r.h;
        d.xSkip = (int)g.advance;
        if (opt.xfix == XFix::None) {
            d.pitch = g.left;
        } else if (opt.xfix == XFix::Font) {
            // The original also added -left to xSkip for glyphs that reach left of the origin. The common
            // padding already places them correctly, so that only left a gap after them in small sizes.
            d.pitch = out.padding;
        }
        if (opt.hirez) {
            d.imageWidth = roundToInt(d.imageWidth / 2.0);
            d.imageHeight = d.height = roundToInt(d.imageHeight / 2.0);
            d.top = roundToInt(d.top / 2.0);
            d.xSkip = roundToInt(d.xSkip / 2.0);
        }
        d.shader = "fonts/" + page.name + ".tga";
        if (d.shader.size() > 32) {
            const int over = (int)d.shader.size() - 32;
            log(Level::Error, tr("Имя файла текстуры не помещается в DAT: ", "Texture file name does not fit in the DAT file: ") + d.shader +
                                  tr(". Задайте имя шрифта не длиннее ", ". Use a font name of at most ") +
                                  std::to_string((int)title.size() - over) + tr(" символов.", " characters."));
            reported = true;
            return false;
        }
        return true;
    }

    bool exportChar(uint32_t uni, int code, SizeResult& out) {
        const unsigned index = FT_Get_Char_Index(face, uni);
        for (const auto& u : used)
            if (u.first == index) {
                out.glyphs[code] = out.glyphs[u.second];
                return true;
            }
        used.push_back({index, code});

        Bitmap g;
        if (!loadGlyph(face, index, opt.xfix, out.padding, opt.bolding, opt.lightHinting, g)) return false;

        size_t page = 0;
        while (page < packers.size() && packers[page].bestFit(g, opt.compact) < 0) ++page;
        if (page == packers.size())
            packers.emplace_back(pageName((int)page, out.size), opt.awayFromEdge, opt.hirez);
        Rect r;
        if (!packers[page].add(g, opt.compact, r)) ++oversized;
        return finishDesc(out.glyphs[code], g, r, packers[page].page, out);
    }

    // Experimental -placeAt mode: positions come from an existing DAT file.
    bool exportAtPlace(uint32_t uni, int code, SizeResult& out) {
        const GlyphDesc& ref = placeAt[code];
        std::string shortName = ref.shader.size() > 10 ? lower(ref.shader.substr(6, ref.shader.size() - 10)) : std::string();
        int page = -1;
        for (int i = 0; i < 100 && page < 0; ++i)
            if (lower(pageName(i, out.size)) == shortName) page = i;
        if (page < 0) {
            log(Level::Error, tr("placeAt: DAT-файл ссылается на '", "placeAt: the DAT file refers to '") + ref.shader +
                                  tr("', а при текущих настройках будет '", "', but the current settings give 'fonts/") +
                                  pageName(0, out.size) + tr("'. Укажите такое же имя шрифта и размер.",
                                                             ".tga'. Use the same font name and size."));
            reported = true;
            return false;
        }
        while ((int)packers.size() <= page)
            packers.emplace_back(pageName((int)packers.size(), out.size), opt.awayFromEdge, opt.hirez);

        Bitmap g;
        if (!loadGlyph(face, FT_Get_Char_Index(face, uni), opt.xfix, out.padding, opt.bolding, opt.lightHinting, g)) return false;

        Page& target = packers[page].page;
        const int x = std::max(roundToInt(ref.s * target.width), 0);
        const int tTop = opt.hirez ? roundToInt(g.top / 2.0) : g.top;
        const int y = std::max(roundToInt(ref.t * target.height) + ref.top - tTop, 0);
        const Rect r{x, y, g.width, g.height};
        blit(g, target, x, y);
        return finishDesc(out.glyphs[code], g, r, target, out);
    }
};

}  // namespace

bool generate(const Options& options, Result& result, const Log& log) {
    result = Result();
    Font font;
    if (!font.load(options.fontPath)) {
        log(Level::Error, tr("Не удалось загрузить шрифт: ", "Unable to load font: ") + options.fontPath);
        return false;
    }
    if (!options.map.definedCount()) {
        log(Level::Error, tr("Таблица символов пуста.", "The character map is empty."));
        return false;
    }
    std::vector<int> sizes = options.sizes;
    if (sizes.empty()) sizes = {12, 24, 48};
    std::sort(sizes.begin(), sizes.end());
    sizes.erase(std::unique(sizes.begin(), sizes.end()), sizes.end());
    if (sizes.front() < 4 || sizes.back() > 200) {
        log(Level::Error, tr("Размер должен быть от 4 до 200.", "Point size must be between 4 and 200."));
        return false;
    }
    if (!options.placeAtPath.empty() && sizes.size() != 1) {
        log(Level::Error, tr("С placeAt можно выбрать только один размер.", "With placeAt exactly one point size must be requested."));
        return false;
    }

    result.title = options.name.empty() ? cleanTitle(font.family(), log, kMaxAutoTitle) : cleanTitle(options.name, log);
    if (result.title.empty() || result.title == "." || result.title == "..") {
        log(Level::Error, tr("Задайте имя шрифта.", "Please set a font name."));
        return false;
    }

    Exporter exporter(options, font.impl()->face, result.title, log);
    if (!options.placeAtPath.empty()) {
        GlyphDesc glyphs[256];
        float scale;
        if (!readDat(options.placeAtPath, glyphs, scale)) {
            log(Level::Error, tr("Не удалось прочитать DAT-файл placeAt: ", "Could not read placeAt DAT file: ") + options.placeAtPath);
            return false;
        }
        exporter.placeAt.assign(glyphs, glyphs + 256);
        if (!options.hirez)
            log(Level::Warning, tr("placeAt — экспериментальный режим; без hirez результат не проверялся автором оригинала.",
                                   "placeAt is experimental; the original author intended it for hirez output."));
    }

    result.sizes.resize(sizes.size());
    for (size_t i = 0; i < sizes.size(); ++i) {
        SizeResult& s = result.sizes[i];
        log(Level::Info, tr("Обработка ", "Exporting ") + result.title + " " + std::to_string(sizes[i]) + "pt");
        if (!exporter.run(sizes[i], s)) return false;
        s.glyphScale = float(options.engineScale ? 48 : sizes.back()) / float(sizes[i]);
    }
    return true;
}

}  // namespace fc
