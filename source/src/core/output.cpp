// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 D3 Font Studio authors
//
// This file is part of D3 Font Studio, free software under the GNU General
// Public License, version 3 or any later version. See LICENSE for details.

// TGA, DDS and DAT writers (replacing DevIL).
#include "fontcore.h"

#include <algorithm>
#include <cstring>

namespace fc {
namespace {

void put16(std::vector<uint8_t>& v, unsigned x) {
    v.push_back(x & 255);
    v.push_back((x >> 8) & 255);
}

void put32(std::vector<uint8_t>& v, uint32_t x) {
    put16(v, x & 0xFFFF);
    put16(v, x >> 16);
}

void putFloat(std::vector<uint8_t>& v, float f) {
    uint32_t u;
    memcpy(&u, &f, 4);
    put32(v, u);
}

void putString(std::vector<uint8_t>& v, const std::string& s, size_t size) {
    const size_t n = std::min(s.size(), size);
    v.insert(v.end(), s.begin(), s.begin() + n);
    v.insert(v.end(), size - n, 0);
}

// DXT5 alpha block: tries both interpolation modes and keeps the better one.
void alphaBlock(const uint8_t a[16], std::vector<uint8_t>& out) {
    int lo = 255, hi = 0, lo2 = 255, hi2 = 0;
    for (int i = 0; i < 16; ++i) {
        lo = std::min<int>(lo, a[i]);
        hi = std::max<int>(hi, a[i]);
        if (a[i] != 0 && a[i] != 255) {
            lo2 = std::min<int>(lo2, a[i]);
            hi2 = std::max<int>(hi2, a[i]);
        }
    }
    if (lo2 > hi2) lo2 = hi2 = 0;

    long bestError = -1;
    int best0 = 0, best1 = 0;
    uint64_t bestBits = 0;
    for (int mode = 0; mode < 2; ++mode) {
        const int a0 = mode == 0 ? hi : lo2, a1 = mode == 0 ? lo : hi2;
        if (mode == 0 && a0 <= a1) continue;
        int pal[8] = {a0, a1};
        if (a0 > a1) {
            for (int i = 1; i < 7; ++i) pal[i + 1] = ((7 - i) * a0 + i * a1) / 7;
        } else {
            for (int i = 1; i < 5; ++i) pal[i + 1] = ((5 - i) * a0 + i * a1) / 5;
            pal[6] = 0;
            pal[7] = 255;
        }
        long error = 0;
        uint64_t bits = 0;
        for (int i = 0; i < 16; ++i) {
            int index = 0, delta = 1000;
            for (int k = 0; k < 8; ++k) {
                const int d = a[i] > pal[k] ? a[i] - pal[k] : pal[k] - a[i];
                if (d < delta) {
                    delta = d;
                    index = k;
                }
            }
            error += (long)delta * delta;
            bits |= (uint64_t)index << (3 * i);
        }
        if (bestError < 0 || error < bestError) {
            bestError = error;
            best0 = a0;
            best1 = a1;
            bestBits = bits;
        }
    }
    out.push_back((uint8_t)best0);
    out.push_back((uint8_t)best1);
    for (int i = 0; i < 6; ++i) out.push_back((uint8_t)(bestBits >> (8 * i)));
}

}  // namespace

std::vector<uint8_t> encodeTga(const Page& p) {
    std::vector<uint8_t> v;
    v.reserve(p.rgba.size() + 44);
    v.insert(v.end(), {0, 0, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0});
    put16(v, p.width);
    put16(v, p.height);
    v.push_back(32);
    v.push_back(8);  // 8 alpha bits, bottom-left origin
    for (int y = p.height - 1; y >= 0; --y) {
        const uint8_t* row = &p.rgba[(size_t)y * p.width * 4];
        for (int x = 0; x < p.width; ++x, row += 4) v.insert(v.end(), {row[2], row[1], row[0], row[3]});
    }
    put32(v, 0);
    put32(v, 0);
    const char footer[] = "TRUEVISION-XFILE.";
    v.insert(v.end(), footer, footer + sizeof footer);
    return v;
}

namespace {

// The next mip level: every texel is the average of a 2x2 block, as the engine does for TGA files.
Page halve(const Page& p) {
    Page m;
    m.width = std::max(p.width / 2, 1);
    m.height = std::max(p.height / 2, 1);
    m.rgba.resize((size_t)m.width * m.height * 4);
    for (int y = 0; y < m.height; ++y)
        for (int x = 0; x < m.width; ++x)
            for (int c = 0; c < 4; ++c) {
                int sum = 0;
                for (int j = 0; j < 4; ++j) {
                    const int sx = std::min(x * 2 + (j & 1), p.width - 1), sy = std::min(y * 2 + (j >> 1), p.height - 1);
                    sum += p.rgba[((size_t)sy * p.width + sx) * 4 + c];
                }
                m.rgba[((size_t)y * m.width + x) * 4 + c] = (uint8_t)((sum + 2) / 4);
            }
    return m;
}

void ddsLevel(const Page& p, DdsFormat format, std::vector<uint8_t>& v) {
    if (format == DdsFormat::Rgba) {
        for (size_t i = 0; i < p.rgba.size(); i += 4) v.insert(v.end(), {p.rgba[i + 2], p.rgba[i + 1], p.rgba[i], p.rgba[i + 3]});
        return;
    }
    for (int by = 0; by < p.height; by += 4)
        for (int bx = 0; bx < p.width; bx += 4) {
            uint8_t a[16];  // levels smaller than a block leave the rest of it empty
            for (int y = 0; y < 4; ++y)
                for (int x = 0; x < 4; ++x)
                    a[y * 4 + x] = by + y < p.height && bx + x < p.width ? p.rgba[((size_t)(by + y) * p.width + bx + x) * 4 + 3] : 0;
            if (format == DdsFormat::Dxt5) {
                alphaBlock(a, v);
            } else {  // DXT3: four bits of alpha per texel
                for (int i = 0; i < 16; i += 2) v.push_back((uint8_t)((a[i] + 8) / 17 | ((a[i + 1] + 8) / 17) << 4));
            }
            // Colour is solid white everywhere: glyph edges never pick up a dark fringe.
            v.insert(v.end(), {0xFF, 0xFF, 0xFF, 0xFF, 0, 0, 0, 0});
        }
}

}  // namespace

// The engine loads only the mip levels stored in the file, while its default texture filter needs all of them.
std::vector<uint8_t> encodeDds(const Page& p, DdsFormat format) {
    const bool dxt = format != DdsFormat::Rgba;
    int levels = 1;
    for (int side = std::max(p.width, p.height); side > 1; side /= 2) ++levels;

    std::vector<uint8_t> v;
    v.insert(v.end(), {'D', 'D', 'S', ' '});
    put32(v, 124);
    put32(v, 0x21007 | (dxt ? 0x80000 : 0x8));  // caps, height, width, pixel format, mip count + linear size or pitch
    put32(v, p.height);
    put32(v, p.width);
    put32(v, dxt ? p.width * p.height : p.width * 4);
    put32(v, 0);
    put32(v, levels);
    for (int i = 0; i < 11; ++i) put32(v, 0);
    put32(v, 32);
    if (dxt) {
        put32(v, 0x5);  // four-character code + alpha
        v.insert(v.end(), {'D', 'X', 'T', uint8_t(format == DdsFormat::Dxt3 ? '3' : '5')});
        for (int i = 0; i < 5; ++i) put32(v, 0);
    } else {
        put32(v, 0x41);  // RGB + alpha
        put32(v, 0);
        put32(v, 32);
        put32(v, 0x00FF0000);
        put32(v, 0x0000FF00);
        put32(v, 0x000000FF);
        put32(v, 0xFF000000);
    }
    put32(v, 0x401008);  // texture with mip levels
    for (int i = 0; i < 4; ++i) put32(v, 0);

    Page level = p;
    for (int i = 0; i < levels; ++i) {
        if (i) level = halve(level);
        ddsLevel(level, format, v);
    }
    return v;
}

std::vector<uint8_t> encodeDat(const SizeResult& s) {
    std::vector<uint8_t> v;
    for (const GlyphDesc& g : s.glyphs) {
        put32(v, g.height);
        put32(v, g.top);
        put32(v, g.bottom);
        put32(v, g.pitch);
        put32(v, g.xSkip);
        put32(v, g.imageWidth);
        put32(v, g.imageHeight);
        putFloat(v, g.s);
        putFloat(v, g.t);
        putFloat(v, g.s2);
        putFloat(v, g.t2);
        put32(v, 0);
        putString(v, g.shader, 32);
    }
    putFloat(v, s.glyphScale);
    putString(v, "fonts/fontImage_" + std::to_string(s.size), 64);
    return v;
}

bool readDat(const std::string& path, GlyphDesc (&glyphs)[256], float& glyphScale) {
    std::vector<uint8_t> d;
    if (!readFile(path, d) || d.size() != 256 * 80 + 4 + 64) return false;
    const uint8_t* p = d.data();
    auto get32 = [&p]() {
        const uint32_t v = p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24);
        p += 4;
        return (int32_t)v;
    };
    auto getFloat = [&get32]() {
        const int32_t u = get32();
        float f;
        memcpy(&f, &u, 4);
        return f;
    };
    for (GlyphDesc& g : glyphs) {
        g.height = get32();
        g.top = get32();
        g.bottom = get32();
        g.pitch = get32();
        g.xSkip = get32();
        g.imageWidth = get32();
        g.imageHeight = get32();
        g.s = getFloat();
        g.t = getFloat();
        g.s2 = getFloat();
        g.t2 = getFloat();
        get32();
        const char* name = reinterpret_cast<const char*>(p);
        size_t n = 0;
        while (n < 32 && name[n]) ++n;
        g.shader.assign(name, n);
        p += 32;
        // Reject values that would break the arithmetic on a damaged file.
        for (float* f : {&g.s, &g.t, &g.s2, &g.t2})
            if (!(*f > -16.0f && *f < 16.0f)) *f = 0;
        if (g.top < -4096 || g.top > 4096) g.top = 0;
    }
    glyphScale = getFloat();
    return true;
}

bool writeResult(const Result& r, const Output& o, const Log& log) {
    std::string base = o.folder, ddsDir;
    std::string dir;
    if (o.modLayout) {
        std::string lang = o.language.empty() ? "english" : o.language;
        dir = joinPath(base, "fonts/" + lang + "/" + r.title);
        ddsDir = joinPath(base, "dds/fonts/" + lang + "/" + r.title);
    } else {
        dir = ddsDir = joinPath(base, r.title);
    }
    auto save = [&log](const std::string& path, const std::vector<uint8_t>& data) {
        if (!writeFile(path, data)) {
            log(Level::Error, tr("Не удалось записать файл: ", "Cannot write file: ") + nativePath(path));
            return false;
        }
        log(Level::Info, tr("Записан ", "Wrote ") + nativePath(path));
        return true;
    };
    if (!makeDirs(dir) || (o.dds && !makeDirs(ddsDir))) {
        log(Level::Error, tr("Не удалось создать папку: ", "Cannot create folder: ") + nativePath(dir));
        return false;
    }
    for (const SizeResult& s : r.sizes) {
        if (!save(joinPath(dir, "fontImage_" + std::to_string(s.size) + ".dat"), encodeDat(s))) return false;
        for (const Page& p : s.pages) {
            if (o.tga && !save(joinPath(dir, p.name + ".tga"), encodeTga(p))) return false;
            if (o.dds && !save(joinPath(ddsDir, p.name + ".dds"), encodeDds(p, o.ddsFormat))) return false;
        }
    }
    log(Level::Info, tr("Шрифт успешно экспортирован.", "Font exported successfully."));
    return true;
}

}  // namespace fc
