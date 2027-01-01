// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 D3 Font Studio authors
//
// This file is part of D3 Font Studio, free software under the GNU General
// Public License, version 3 or any later version. See LICENSE for details.

// Font export core for Doom 3 / The Dark Mod.
//
// The layout and rendering algorithms follow ExportUnicodeFontToDoom3 v1.2 by Geep,
// which is based on ExportFontToDoom3 by Grant Davies. DevIL is no longer used.
#pragma once

#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace fc {

// ---------------------------------------------------------------- language / log
// Interface and message language. Russian and English are written at the call sites; the others are
// looked up in lang.inc by the English text.
enum class Lang { Ru, En, Pl, Cs, Hu, Fr, De, It, Es };
const int kLangCount = 9;
extern Lang g_lang;
const wchar_t* trw(const wchar_t* ru, const wchar_t* en);
std::string tr(const char* ru, const char* en);

enum class Level { Info, Warning, Error };
using Log = std::function<void(Level, const std::string&)>;

// ---------------------------------------------------------------- files (UTF-8 paths)
std::wstring widen(const std::string& utf8);
std::string narrow(const std::wstring& wide);
FILE* openFile(const std::string& path, const char* mode);
bool makeDirs(const std::string& path);
bool readFile(const std::string& path, std::vector<uint8_t>& data);
bool writeFile(const std::string& path, const std::vector<uint8_t>& data);
bool replaceFile(const std::string& from, const std::string& to);  // "from" takes the place of "to"
std::string joinPath(const std::string& a, const std::string& b);
std::string nativePath(std::string path);  // for messages: "\" on Windows

// ---------------------------------------------------------------- character maps
struct CodePage {
    const char* id;
    const wchar_t* nameRu;
    const wchar_t* nameEn;
    const int* table;  // 256 entries, -1 = undefined
};
const CodePage* codePages(int& count);
const CodePage* findCodePage(const std::string& id);

struct CharMap {
    int uni[256];
    CharMap();
    void set(const CodePage& page);
    int definedCount() const;
    int byteFor(uint32_t unicode) const;  // -1 if not mapped
    bool loadFile(const std::string& path, const Log& log);  // unicode.org "Format A"
    bool saveFile(const std::string& path) const;
    bool operator==(const CharMap& other) const;
};

// ---------------------------------------------------------------- options
enum class XFix { None, Glyph, Font };

struct Options {
    std::string fontPath;
    std::string name;            // empty = font family name
    std::vector<int> sizes;      // empty = 12, 24, 48
    CharMap map;
    XFix xfix = XFix::Font;
    bool legacyPadding = false;  // measure left offsets on code points 0..255, like the old tool
    bool engineScale = false;    // glyphScale = 48 / size instead of largest / size
    bool lightHinting = false;   // FreeType "light" auto-hinting: softer, truer to the outlines
    bool noXOffsetWarnings = false;
    bool compact = false;
    bool hirez = false;
    int bolding = 0;             // -128..256, 1/64 pixel
    int awayFromEdge = 0;        // 0..15
    int startFileNumber = 0;     // 0..99
    std::string placeAtPath;     // optional DAT file
};

// ---------------------------------------------------------------- results
struct GlyphDesc {
    int height = 0, top = 0, bottom = 0, pitch = 0, xSkip = 0, imageWidth = 0, imageHeight = 0;
    float s = 0, t = 0, s2 = 0, t2 = 0;
    std::string shader;
};

struct Page {
    std::string name;  // without extension
    int width = 0, height = 0;
    std::vector<uint8_t> rgba;  // top row first
};

struct SizeResult {
    int size = 0;
    float glyphScale = 1;
    int padding = 0;
    bool hirez = false;
    std::vector<Page> pages;
    GlyphDesc glyphs[256];
};

struct Result {
    std::string title;
    std::vector<SizeResult> sizes;
};

// ---------------------------------------------------------------- font access
struct FontImpl;
class Font {
public:
    Font();
    ~Font();
    Font(const Font&) = delete;
    Font& operator=(const Font&) = delete;
    bool load(const std::string& path);
    void unload();
    bool loaded() const;
    std::string family() const;
    std::string style() const;
    bool hasChar(uint32_t unicode) const;
    // Grey bitmap of one character, for on-screen display.
    bool renderChar(uint32_t unicode, int pixelSize, std::vector<uint8_t>& grey,
                    int& width, int& height, int& left, int& top, int& advance) const;
    FontImpl* impl() const { return impl_; }
private:
    FontImpl* impl_;
};

const int kMaxTitle = 17;
// A name taken from the font file is cut one shorter, so that "fonts/<name>_<page>_<size>.tga" still
// fits the DAT file when a font needs ten or more textures.
const int kMaxAutoTitle = 16;
std::string cleanTitle(const std::string& raw, const Log& log, int maxLength = kMaxTitle);

bool generate(const Options& options, Result& result, const Log& log);

// ---------------------------------------------------------------- output
enum class DdsFormat { Dxt3, Dxt5, Rgba };  // Dxt3 is what the stock game fonts use

struct Output {
    std::string folder;          // base folder, empty = current
    bool tga = true;
    bool dds = false;
    DdsFormat ddsFormat = DdsFormat::Dxt3;
    bool modLayout = false;      // fonts/<lang>/<name>/ and dds/fonts/<lang>/<name>/
    std::string language = "english";
};

bool writeResult(const Result& result, const Output& output, const Log& log);
std::vector<uint8_t> encodeTga(const Page& page);
std::vector<uint8_t> encodeDds(const Page& page, DdsFormat format);
std::vector<uint8_t> encodeDat(const SizeResult& size);
// Reads a fontImage_*.dat file (20548 bytes).
bool readDat(const std::string& path, GlyphDesc (&glyphs)[256], float& glyphScale);

}  // namespace fc
