// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026-2027 D3 Font Studio authors
//
// This file is part of D3 Font Studio, free software under the GNU General
// Public License, version 3 or any later version. See LICENSE for details.

#include "metrics.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>

namespace fc {
namespace {

int clamped(long long v, int lo, int hi) { return (int)std::max<long long>(lo, std::min<long long>(v, hi)); }

const int kLimit = 4096;
const int kMaxSide = 4096;

uint32_t get32(const uint8_t* p) { return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24); }

void set32(uint8_t* p, uint32_t v) {
    for (int i = 0; i < 4; ++i) p[i] = (uint8_t)(v >> (8 * i));
}

bool exists(const std::string& path) {
    FILE* f = openFile(path, "rb");
    if (f) fclose(f);
    return f != nullptr;
}

}  // namespace

bool anyTweak(const Tweaks& tweaks) {
    for (const auto& t : tweaks)
        if (!t.second.empty()) return true;
    return false;
}

int lineHeight(const GlyphDesc (&g)[256]) {
    int h = 0;
    for (int i = 0; i < 255; ++i) h = std::max(h, g[i].height);
    return h;
}

void tweakKeys(const CharMap& map, int (&keys)[256]) {
    for (int i = 0; i < 256; ++i) keys[i] = std::max(map.uni[i], 0);
}

void applyTweak(const SizeTweak& t, const int (&keys)[256], const GlyphDesc (&base)[256], float baseScale, GlyphDesc (&out)[256],
                float& outScale) {
    const int baseLine = lineHeight(base);
    const int line = clamped((long long)baseLine + t.line, 0, kLimit);
    for (int i = 0; i < 256; ++i) {
        const GlyphDesc& b = base[i];
        GlyphDesc g = b;
        long long shift = t.shift, spacing = t.spacing;
        const auto c = t.chars.find(keys[i]);
        if (c != t.chars.end()) {
            shift += c->second.shift;
            spacing += c->second.spacing;
        }
        if (shift) g.top = clamped(b.top + shift, -kLimit, kLimit);
        if (spacing) g.xSkip = clamped(b.xSkip + spacing, 0, kLimit);
        // The height does not affect how a glyph is drawn, only the largest one matters: the tallest
        // glyphs get the new line height and nothing else may exceed it.
        if (t.line && baseLine > 0) g.height = b.height == baseLine && i < 255 ? line : std::min(b.height, line);
        out[i] = g;
    }
    outScale = t.scale == 100 ? baseScale : baseScale * float(t.scale) / 100.0f;
}

std::vector<std::string> tweakLines(const Tweaks& tweaks) {
    std::vector<std::string> lines;
    char buf[128];
    for (const auto& s : tweaks) {
        const SizeTweak& t = s.second;
        if (t.shift || t.spacing || t.line || t.scale != 100) {
            snprintf(buf, sizeof buf, "size %d shift %d spacing %d line %d scale %d", s.first, t.shift, t.spacing, t.line, t.scale);
            lines.push_back(buf);
        }
        for (const auto& c : t.chars) {
            if (c.second.empty()) continue;
            snprintf(buf, sizeof buf, "size %d char U+%04X shift %d spacing %d", s.first, c.first, c.second.shift, c.second.spacing);
            lines.push_back(buf);
        }
    }
    return lines;
}

bool readTweakLine(const std::string& line, Tweaks& tweaks) {
    // "name value" pairs, the first one is "size"
    std::vector<std::string> words;
    for (size_t i = 0; i < line.size();) {
        while (i < line.size() && isspace((unsigned char)line[i])) ++i;
        size_t end = i;
        while (end < line.size() && !isspace((unsigned char)line[end])) ++end;
        if (end > i) words.push_back(line.substr(i, end - i));
        i = end;
    }
    auto number = [](const std::string& word, int base, long& value) {
        char* end;
        value = strtol(word.c_str(), &end, base);
        return !word.empty() && !*end;
    };
    long size = 0, key = -1;
    if (words.size() < 2 || words.size() % 2 || words[0] != "size" || !number(words[1], 10, size) || size < 1 || size > 1000)
        return false;
    SizeTweak t;
    for (size_t i = 2; i < words.size(); i += 2) {
        const std::string &word = words[i], &text = words[i + 1];
        if (word == "char") {
            if (text.size() < 3 || (text[0] != 'U' && text[0] != 'u') || text[1] != '+' || !number(text.substr(2), 16, key) || key < 0 ||
                key > 0x10FFFF)
                return false;
            continue;
        }
        long parsed = 0;
        if (!number(text, 10, parsed)) return false;
        const int value = clamped(parsed, -kLimit, kLimit);
        if (word == "shift") t.shift = value;
        else if (word == "spacing") t.spacing = value;
        else if (word == "line") t.line = value;
        else if (word == "scale") t.scale = clamped(value, 10, 1000);
        else return false;
    }
    SizeTweak& target = tweaks[(int)size];
    if (key >= 0) {
        target.chars[(int)key] = CharTweak{t.shift, t.spacing};
    } else {
        target.shift = t.shift;
        target.spacing = t.spacing;
        target.line = t.line;
        target.scale = t.scale;
    }
    return true;
}

bool saveTweaks(const std::string& path, const Tweaks& tweaks) {
    std::string s = "# D3 Font Studio: metric corrections (use with -metrics)\n";
    for (const std::string& line : tweakLines(tweaks)) s += line + "\n";
    return writeFile(path, std::vector<uint8_t>(s.begin(), s.end()));
}

bool loadTweaks(const std::string& path, Tweaks& tweaks, const Log& log) {
    std::vector<uint8_t> data;
    if (!readFile(path, data)) {
        log(Level::Error, tr("Не удалось открыть файл поправок: ", "Cannot open the corrections file: ") + path);
        return false;
    }
    const std::string all(data.begin(), data.end());
    Tweaks result;
    size_t pos = 0;
    for (int number = 1; pos < all.size(); ++number) {
        size_t end = all.find('\n', pos);
        if (end == std::string::npos) end = all.size();
        std::string line = all.substr(pos, end - pos);
        pos = end + 1;
        while (!line.empty() && isspace((unsigned char)line.back())) line.pop_back();
        if (line.empty() || line[0] == '#') continue;
        if (!readTweakLine(line, result)) {
            log(Level::Error, tr("Ошибка формата в строке ", "Bad format in line ") + std::to_string(number) + ": " + path);
            return false;
        }
    }
    tweaks = result;
    return true;
}

// ---------------------------------------------------------------- textures
bool decodeTga(const std::vector<uint8_t>& d, Page& page) {
    if (d.size() < 18) return false;
    const int type = d[2], bpp = d[16], desc = d[17];
    const int w = d[12] | (d[13] << 8), h = d[14] | (d[15] << 8);
    const bool rle = type == 10 || type == 11, grey = type == 3 || type == 11;
    if (d[1] != 0 || (type != 2 && type != 3 && type != 10 && type != 11)) return false;
    if (grey ? bpp != 8 : bpp != 24 && bpp != 32) return false;
    if (w < 1 || h < 1 || w > kMaxSide || h > kMaxSide) return false;
    const size_t bytes = bpp / 8, count = (size_t)w * h;
    size_t pos = 18 + (size_t)d[0];
    page.width = w;
    page.height = h;
    page.rgba.assign(count * 4, 0);
    auto put = [&](size_t index, const uint8_t* p) {
        int x = (int)(index % w), y = (int)(index / w);
        if (desc & 0x10) x = w - 1 - x;
        if (!(desc & 0x20)) y = h - 1 - y;
        uint8_t* out = &page.rgba[((size_t)y * w + x) * 4];
        if (grey) {
            out[0] = out[1] = out[2] = 255;
            out[3] = p[0];
        } else {
            out[0] = p[2];
            out[1] = p[1];
            out[2] = p[0];
            out[3] = bytes == 4 ? p[3] : 255;
        }
    };
    for (size_t i = 0; i < count;) {
        size_t run = count - i;
        bool repeat = false;
        if (rle) {
            if (pos >= d.size()) return false;
            repeat = (d[pos] & 0x80) != 0;
            run = std::min<size_t>((d[pos] & 0x7F) + 1, count - i);
            ++pos;
        }
        if (d.size() < pos || d.size() - pos < (repeat ? 1 : run) * bytes) return false;
        for (size_t k = 0; k < run; ++k, ++i) put(i, &d[pos + (repeat ? 0 : k * bytes)]);
        pos += (repeat ? 1 : run) * bytes;
    }
    return true;
}

bool decodeDds(const std::vector<uint8_t>& d, Page& page) {
    if (d.size() < 128 || memcmp(d.data(), "DDS ", 4) != 0 || get32(&d[4]) != 124) return false;
    const uint32_t h = get32(&d[12]), w = get32(&d[16]), flags = get32(&d[80]);
    if (w < 1 || h < 1 || w > (uint32_t)kMaxSide || h > (uint32_t)kMaxSide) return false;
    page.width = (int)w;
    page.height = (int)h;
    page.rgba.assign((size_t)w * h * 4, 255);
    auto alpha = [&page](uint32_t x, uint32_t y, int a) {
        if (x < (uint32_t)page.width && y < (uint32_t)page.height) page.rgba[((size_t)y * page.width + x) * 4 + 3] = (uint8_t)a;
    };
    const uint8_t* data = d.data() + 128;
    const size_t left = d.size() - 128;

    if (flags & 0x4) {  // block compressed
        if (memcmp(&d[84], "DXT", 3) != 0 || (d[87] != '1' && d[87] != '3' && d[87] != '5')) return false;
        const int kind = d[87] - '0';
        const size_t block = kind == 1 ? 8 : 16;
        const uint32_t bw = (w + 3) / 4, bh = (h + 3) / 4;
        if (left < (size_t)bw * bh * block) return false;
        for (uint32_t by = 0; by < bh; ++by)
            for (uint32_t bx = 0; bx < bw; ++bx) {
                const uint8_t* p = data + ((size_t)by * bw + bx) * block;
                if (kind == 1) {
                    const bool punch = (p[0] | (p[1] << 8)) <= (p[2] | (p[3] << 8));
                    const uint32_t bits = get32(p + 4);
                    for (int i = 0; i < 16; ++i)
                        alpha(bx * 4 + i % 4, by * 4 + i / 4, punch && ((bits >> (2 * i)) & 3) == 3 ? 0 : 255);
                } else if (kind == 3) {
                    for (int i = 0; i < 16; ++i) alpha(bx * 4 + i % 4, by * 4 + i / 4, ((p[i / 2] >> (4 * (i & 1))) & 15) * 17);
                } else {
                    int pal[8] = {p[0], p[1]};
                    if (pal[0] > pal[1]) {
                        for (int i = 1; i < 7; ++i) pal[i + 1] = ((7 - i) * pal[0] + i * pal[1]) / 7;
                    } else {
                        for (int i = 1; i < 5; ++i) pal[i + 1] = ((5 - i) * pal[0] + i * pal[1]) / 5;
                        pal[6] = 0;
                        pal[7] = 255;
                    }
                    uint64_t bits = 0;
                    for (int i = 0; i < 6; ++i) bits |= (uint64_t)p[2 + i] << (8 * i);
                    for (int i = 0; i < 16; ++i) alpha(bx * 4 + i % 4, by * 4 + i / 4, pal[(bits >> (3 * i)) & 7]);
                }
            }
        return true;
    }

    const uint32_t bits = get32(&d[88]);
    if (bits != 8 && bits != 16 && bits != 24 && bits != 32) return false;
    const size_t bytes = bits / 8;
    if (left < (size_t)w * h * bytes) return false;
    uint32_t mask = (flags & 0x3) ? get32(&d[104]) : 0;  // alpha, or alpha only
    if (!mask && (flags & 0x20000) && bits == 8) mask = 0xFF;  // luminance
    if (!mask) return true;
    int shift = 0;
    while (!((mask >> shift) & 1)) ++shift;
    const uint32_t full = mask >> shift;
    for (uint32_t y = 0; y < h; ++y)
        for (uint32_t x = 0; x < w; ++x) {
            const uint8_t* p = data + ((size_t)y * w + x) * bytes;
            uint32_t v = 0;
            for (size_t i = 0; i < bytes; ++i) v |= (uint32_t)p[i] << (8 * i);
            alpha(x, y, (int)((uint64_t)((v & mask) >> shift) * 255 / full));
        }
    return true;
}

// ---------------------------------------------------------------- existing fonts
namespace {

// "fonts/<name>_<n>_<size>.tga" -> "<name>_<n>_<size>"
std::string textureName(const std::string& shader) {
    if (shader.size() <= 10) return std::string();
    return shader.substr(6, shader.size() - 10);
}

// The folder where a mod keeps the DDS files of the fonts in "folder": .../dds/fonts/... for .../fonts/...
std::string ddsMirror(std::string folder) {
    for (char& c : folder)
        if (c == '\\') c = '/';
    std::string low;
    for (char c : folder) low += (char)tolower((unsigned char)c);
    const std::string walled = "/" + low + "/";
    const size_t at = walled.rfind("/fonts/");
    if (at == std::string::npos) return std::string();
    return folder.substr(0, at) + "dds/" + folder.substr(at);
}

bool loadTexture(const std::string& folder, const std::string& name, Page& page) {
    std::vector<uint8_t> data;
    const std::string mirror = ddsMirror(folder);
    page.name = name;
    if (readFile(joinPath(folder, name + ".tga"), data)) return decodeTga(data, page);
    if (readFile(joinPath(folder, name + ".dds"), data)) return decodeDds(data, page);
    if (!mirror.empty() && readFile(joinPath(mirror, name + ".dds"), data)) return decodeDds(data, page);
    return false;
}

}  // namespace

bool loadDatFont(const std::string& path, DatFont& font) {
    font = DatFont();
    font.path = path;
    if (!readFile(path, font.raw) || font.raw.size() != kDatSize) return false;
    if (!readDat(path, font.glyphs, font.glyphScale)) return false;
    if (!(font.glyphScale > 0.0f && font.glyphScale < 1000.0f)) return false;

    const size_t slash = path.find_last_of("/\\");
    const std::string folder = slash == std::string::npos ? std::string() : path.substr(0, slash);
    const std::string file = path.substr(slash == std::string::npos ? 0 : slash + 1);
    const size_t underscore = file.rfind('_');
    if (underscore != std::string::npos) font.size = atoi(file.c_str() + underscore + 1);
    if (font.size < 1 || font.size > 1000) font.size = std::max(1, std::min((int)(48.0f / font.glyphScale + 0.5f), 1000));

    std::vector<std::string> seen;
    for (const GlyphDesc& g : font.glyphs) {
        const std::string name = textureName(g.shader);
        if (name.empty() || std::find(seen.begin(), seen.end(), name) != seen.end()) continue;
        seen.push_back(name);
        // A texture name is a plain file name; anything else is not looked up.
        Page page;
        if (name.find_first_of("/\\:") == std::string::npos && loadTexture(folder.empty() ? "." : folder, name, page))
            font.pages.push_back(std::move(page));
        else
            font.missing.push_back(name);
        if (seen.size() >= 100) break;
    }
    return true;
}

std::vector<uint8_t> patchDat(const DatFont& font, const GlyphDesc (&glyphs)[256], float glyphScale) {
    std::vector<uint8_t> v = font.raw;
    if (v.size() != kDatSize) return v;
    for (int i = 0; i < 256; ++i) {
        uint8_t* p = &v[(size_t)i * 80];
        const GlyphDesc& was = font.glyphs[i];
        if (glyphs[i].height != was.height) set32(p, (uint32_t)glyphs[i].height);
        if (glyphs[i].top != was.top) set32(p + 4, (uint32_t)glyphs[i].top);
        if (glyphs[i].xSkip != was.xSkip) set32(p + 16, (uint32_t)glyphs[i].xSkip);
    }
    if (glyphScale != font.glyphScale) {
        uint32_t u;
        memcpy(&u, &glyphScale, 4);
        set32(&v[256 * 80], u);
    }
    return v;
}

bool saveDatFile(const std::string& path, const std::vector<uint8_t>& data) {
    const std::string backup = path + ".bak", temporary = path + ".tmp";
    if (!exists(backup)) {
        std::vector<uint8_t> old;
        if (exists(path) && (!readFile(path, old) || !writeFile(backup, old))) return false;
    }
    if (!writeFile(temporary, data)) return false;
    return replaceFile(temporary, path);
}

}  // namespace fc
