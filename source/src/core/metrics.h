// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026-2027 D3 Font Studio authors
//
// This file is part of D3 Font Studio, free software under the GNU General
// Public License, version 3 or any later version. See LICENSE for details.

// Editing of glyph metrics: only the values that can change without breaking the match with the textures.
//
// Edits are kept as corrections to the original values, so the same corrections can be applied again
// after a font has been re-exported.
#pragma once

#include <map>

#include "fontcore.h"

namespace fc {

struct CharTweak {
    int shift = 0;    // added to top: positive moves the glyph up
    int spacing = 0;  // added to xSkip
    bool empty() const { return !shift && !spacing; }
};

// Corrections for one point size.
struct SizeTweak {
    int shift = 0, spacing = 0;  // every glyph
    int line = 0;                // added to the line height
    int scale = 100;             // glyphScale, percent of the original
    std::map<int, CharTweak> chars;
    bool empty() const { return !shift && !spacing && !line && scale == 100 && chars.empty(); }
};

using Tweaks = std::map<int, SizeTweak>;  // by point size

bool anyTweak(const Tweaks& tweaks);

// The line height the engine uses: the largest glyph height (Doom 3 does not look at glyph 255).
int lineHeight(const GlyphDesc (&glyphs)[256]);

// Keys for SizeTweak::chars when a font is exported: the character of every byte code (0 for unused ones).
void tweakKeys(const CharMap& map, int (&keys)[256]);

void applyTweak(const SizeTweak& tweak, const int (&keys)[256], const GlyphDesc (&base)[256], float baseScale,
                GlyphDesc (&out)[256], float& outScale);

// Text form, one correction per line ("size 48 shift 2 ..." or "size 48 char U+044F shift 1 spacing 0").
std::vector<std::string> tweakLines(const Tweaks& tweaks);
bool readTweakLine(const std::string& line, Tweaks& tweaks);
bool saveTweaks(const std::string& path, const Tweaks& tweaks);
bool loadTweaks(const std::string& path, Tweaks& tweaks, const Log& log);

// ---------------------------------------------------------------- existing fonts
const size_t kDatSize = 256 * 80 + 4 + 64;

// One fontImage_<size>.dat with the textures it refers to.
struct DatFont {
    std::string path;
    int size = 0;
    std::vector<uint8_t> raw;  // the file as it was opened
    GlyphDesc glyphs[256];
    float glyphScale = 1;
    std::vector<Page> pages;           // those that were found, named like in the shader names
    std::vector<std::string> missing;  // textures that were not found or could not be read
};

bool loadDatFont(const std::string& path, DatFont& font);

// The opened file with the changed metrics written into it. Every other byte is kept.
std::vector<uint8_t> patchDat(const DatFont& font, const GlyphDesc (&glyphs)[256], float glyphScale);

// Writes the file, first copying the previous one to "<path>.bak" unless such a copy already exists.
bool saveDatFile(const std::string& path, const std::vector<uint8_t>& data);

// Top mip level only. Colour is kept for TGA; for DDS only the alpha channel is decoded.
bool decodeTga(const std::vector<uint8_t>& data, Page& page);
bool decodeDds(const std::vector<uint8_t>& data, Page& page);

}  // namespace fc
