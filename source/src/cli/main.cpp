// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 D3 Font Studio authors
//
// This file is part of D3 Font Studio, free software under the GNU General
// Public License, version 3 or any later version. See LICENSE for details.

// Command line front end, compatible with ExportUnicodeFontToDoom3 v1.2.
#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <cstring>

#include "../core/metrics.h"

#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#endif

using namespace fc;

namespace {

void print(FILE* to, const std::string& s) {
#ifdef _WIN32
    HANDLE h = GetStdHandle(to == stderr ? STD_ERROR_HANDLE : STD_OUTPUT_HANDLE);
    DWORD mode, written;
    if (GetConsoleMode(h, &mode)) {  // real console: write Unicode
        std::wstring w = widen(s + "\n");
        WriteConsoleW(h, w.c_str(), (DWORD)w.size(), &written, nullptr);
        return;
    }
#endif
    fprintf(to, "%s\n", s.c_str());
    fflush(to);
}

void usage() {
    print(stderr,
          "Usage: ExportUnicodeFontToDoom3 <font file> (-unicodeMap <file> | -codepage <id>) [options]\n"
          "\n"
          "Options of the original tool:\n"
          "  -size <pt>              repeatable; default 12, 24, 48\n"
          "  -name <name>            output font name (max 17 characters)\n"
          "  -xOffsetFix <none|glyph|font>   default: font\n"
          "  -textureFormat <tga|dds>        repeatable; default tga\n"
          "  -noXOffsetWarnings\n"
          "  -unicodeMap <file>      unicode.org \"Format A\" map\n"
          "  -startFileNumber <0..99>\n"
          "  -awayFromEdge <0..15>\n"
          "  -compact\n"
          "  -hirez (or -hires)\n"
          "  -bolding <-128..256>\n"
          "  -placeAt <DAT file> (or -inPlace)   experimental\n"
          "\n"
          "New options:\n"
          "  -codepage <id>          built-in map instead of -unicodeMap\n"
          "  -listCodepages\n"
          "  -out <folder>           base output folder (default: current)\n"
          "  -modLayout <language>   write fonts/<language>/<name>/ and dds/fonts/...\n"
          "  -ddsFormat <dxt3|dxt5|rgba>  default dxt3, as in the game\n"
          "  -engineScale            glyphScale = 48/size (default: largest size/size)\n"
          "  -legacyXOffset          measure left offsets like the original tool\n"
          "  -lightHinting           softer letters, truer to the shapes of the font\n"
          "  -metrics <file>         apply the metric corrections made in the DAT editor");
}

std::string lowered(std::string s) {
    for (char& c : s) c = (char)tolower((unsigned char)c);
    return s;
}

int run(const std::vector<std::string>& args) {
    Options opt;
    Output out;
    out.tga = false;
    bool haveMap = false, bad = false;
    std::string metricsPath;
    const Log log = [](Level level, const std::string& s) {
        if (level == Level::Info) print(stdout, s);
        else print(stderr, (level == Level::Warning ? "WARNING: " : "ERROR: ") + s);
    };
    print(stdout, "ExportUnicodeFontToDoom3 v2.0 (no external DLLs). Based on v1.2 by Geep and ExportFontToDoom3 by Grant Davies.\n");

    for (size_t i = 0; i < args.size() && !bad; ++i) {
        const std::string& a = args[i];
        if (a.empty()) continue;
#ifdef _WIN32
        const bool isSwitch = a[0] == '-' || a[0] == '/';
#else
        const bool isSwitch = a[0] == '-';
#endif
        if (!isSwitch) {
            if (!opt.fontPath.empty()) {
                print(stderr, "ERROR: unknown argument \"" + a + "\"");
                bad = true;
            }
            opt.fontPath = a;
            continue;
        }
        const std::string key = lowered(a.substr(1));
        auto value = [&](std::string& v) {
            if (i + 1 >= args.size()) {
                print(stderr, "ERROR: no value after " + a);
                bad = true;
                return false;
            }
            v = args[++i];
            return true;
        };
        auto number = [&](int& v, int lo, int hi) {
            std::string s;
            if (!value(s)) return;
            char* end;
            const long n = strtol(s.c_str(), &end, 10);
            if (end == s.c_str() || *end || n < lo || n > hi)
                print(stderr, "ERROR: " + a + " ignored, must be in range " + std::to_string(lo) + " to " + std::to_string(hi));
            else
                v = (int)n;
        };
        std::string v;
        if (key == "?" || key == "help" || key == "h") {
            usage();
            return 1;
        } else if (key == "listcodepages") {
            int n;
            const CodePage* pages = codePages(n);
            for (int k = 0; k < n; ++k) print(stdout, std::string(pages[k].id) + "\t" + narrow(pages[k].nameEn));
            return 0;
        } else if (key == "size") {
            int size = 0;
            number(size, 4, 200);
            if (size) opt.sizes.push_back(size);
        } else if (key == "xoffsetfix") {
            if (!value(v)) continue;
            v = lowered(v);
            if (v == "none") opt.xfix = XFix::None;
            else if (v == "glyph") opt.xfix = XFix::Glyph;
            else if (v == "font") opt.xfix = XFix::Font;
            else print(stderr, "ERROR: unrecognised fix type, expected none, glyph or font");
        } else if (key == "textureformat") {
            if (!value(v)) continue;
            v = lowered(v);
            if (v == "tga") out.tga = true;
            else if (v == "dds") out.dds = true;
            else {
                print(stderr, "ERROR: unsupported texture format \"" + v + "\", expected tga or dds");
                bad = true;
            }
        } else if (key == "ddsformat") {
            if (!value(v)) continue;
            v = lowered(v);
            if (v == "dxt3") out.ddsFormat = DdsFormat::Dxt3;
            else if (v == "dxt5") out.ddsFormat = DdsFormat::Dxt5;
            else if (v == "rgba") out.ddsFormat = DdsFormat::Rgba;
            else bad = true, print(stderr, "ERROR: -ddsFormat expects dxt3, dxt5 or rgba");
        } else if (key == "noxoffsetwarnings") {
            opt.noXOffsetWarnings = true;
        } else if (key == "name") {
            if (value(v)) opt.name = lowered(v);
        } else if (key == "startfilenumber") {
            number(opt.startFileNumber, 0, 99);
        } else if (key == "awayfromedge") {
            number(opt.awayFromEdge, 0, 15);
        } else if (key == "compact") {
            opt.compact = true;
        } else if (key == "hirez" || key == "hires") {
            opt.hirez = true;
        } else if (key == "bolding") {
            number(opt.bolding, -128, 256);
        } else if (key == "unicodemap" || key == "codepage") {
            if (!value(v)) continue;
            if (haveMap) {
                print(stderr, "ERROR: give only one -unicodeMap or -codepage");
                bad = true;
            } else if (key == "codepage") {
                const CodePage* page = findCodePage(v);
                if (!page) bad = true, print(stderr, "ERROR: unknown code page " + v + " (see -listCodepages)");
                else opt.map.set(*page), haveMap = true;
            } else {
                if (!opt.map.loadFile(v, log)) return -1;
                haveMap = true;
                print(stdout, "File " + v + " has " + std::to_string(opt.map.definedCount()) + " codepoints defined (out of 256 max).");
            }
        } else if (key == "placeat" || key == "inplace") {
            value(opt.placeAtPath);
        } else if (key == "out") {
            value(out.folder);
        } else if (key == "modlayout") {
            if (value(out.language)) out.modLayout = true;
        } else if (key == "enginescale") {
            opt.engineScale = true;
        } else if (key == "legacyxoffset") {
            opt.legacyPadding = true;
        } else if (key == "lighthinting") {
            opt.lightHinting = true;
        } else if (key == "metrics") {
            value(metricsPath);
        } else {
            print(stderr, "ERROR: unknown argument \"" + a + "\"");
            bad = true;
        }
    }
    if (!bad && opt.fontPath.empty()) bad = true, print(stderr, "ERROR: no font file name specified");
    if (!bad && !haveMap) bad = true, print(stderr, "ERROR: missing -unicodeMap <file> or -codepage <id>");
    if (bad) {
        usage();
        return -1;
    }
    if (!out.tga && !out.dds) out.tga = true;

    Tweaks tweaks;
    if (!metricsPath.empty() && !loadTweaks(metricsPath, tweaks, log)) return -1;

    Result result;
    if (!generate(opt, result, log)) return -1;
    int keys[256];
    tweakKeys(opt.map, keys);
    for (SizeResult& s : result.sizes) {
        const auto t = tweaks.find(s.size);
        if (t == tweaks.end()) continue;
        GlyphDesc base[256];
        std::copy(std::begin(s.glyphs), std::end(s.glyphs), base);
        applyTweak(t->second, keys, base, s.glyphScale, s.glyphs, s.glyphScale);
    }
    return writeResult(result, out, log) ? 0 : -1;
}

}  // namespace

#ifdef _WIN32
int main() {
    int argc = 0;
    wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc);
    std::vector<std::string> args;
    for (int i = 1; i < argc; ++i) args.push_back(narrow(argv[i]));
    LocalFree(argv);
    if (args.empty()) {
        usage();
        return 1;
    }
    return run(args);
}
#else
int main(int argc, char** argv) { return run(std::vector<std::string>(argv + 1, argv + argc)); }
#endif
