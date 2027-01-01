// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 D3 Font Studio authors
//
// This file is part of D3 Font Studio, free software under the GNU General
// Public License, version 3 or any later version. See LICENSE for details.

// UTF-8 aware file helpers, character maps and code pages.
#include "fontcore.h"

#include <cctype>
#include <cerrno>
#include <cstdlib>
#include <cstring>
#include <cwchar>

#ifdef _WIN32
#include <windows.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#endif

namespace fc {

Lang g_lang = Lang::En;

namespace {
struct Translation {
    const wchar_t* en;
    const wchar_t* text[kLangCount - 2];  // Pl, Cs, Hu, Fr, De, It, Es
};
const Translation kTranslations[] = {
#include "lang.inc"
};
const wchar_t* translate(const wchar_t* en) {
    for (const Translation& t : kTranslations)
        if (!wcscmp(t.en, en)) return t.text[(int)g_lang - 2];
    return nullptr;
}
}  // namespace

const wchar_t* trw(const wchar_t* ru, const wchar_t* en) {
    if (g_lang == Lang::Ru) return ru;
    if (g_lang == Lang::En) return en;
    const wchar_t* t = translate(en);
    return t ? t : en;
}

std::string tr(const char* ru, const char* en) {
    if (g_lang == Lang::Ru) return ru;
    if (g_lang == Lang::En) return en;
    const wchar_t* t = translate(widen(en).c_str());
    return t ? narrow(t) : std::string(en);
}

std::wstring widen(const std::string& s) {
#ifdef _WIN32
    if (s.empty()) return std::wstring();
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring out(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &out[0], n);
    return out;
#else
    std::wstring out;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = s[i];
        int extra = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
        uint32_t cp = extra ? c & (0x3F >> extra) : c;
        for (++i; extra && i < s.size(); --extra, ++i) cp = (cp << 6) | (s[i] & 0x3F);
        out += (wchar_t)cp;
    }
    return out;
#endif
}

std::string narrow(const std::wstring& w) {
    std::string out;
#ifdef _WIN32
    if (w.empty()) return out;
    int n = WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), nullptr, 0, nullptr, nullptr);
    out.resize(n);
    WideCharToMultiByte(CP_UTF8, 0, w.data(), (int)w.size(), &out[0], n, nullptr, nullptr);
#else
    for (uint32_t cp : w) {
        if (cp < 0x80) out += (char)cp;
        else if (cp < 0x800) { out += (char)(0xC0 | (cp >> 6)); out += (char)(0x80 | (cp & 63)); }
        else { out += (char)(0xE0 | (cp >> 12)); out += (char)(0x80 | ((cp >> 6) & 63)); out += (char)(0x80 | (cp & 63)); }
    }
#endif
    return out;
}

FILE* openFile(const std::string& path, const char* mode) {
#ifdef _WIN32
    return _wfopen(widen(path).c_str(), widen(mode).c_str());
#else
    return fopen(path.c_str(), mode);
#endif
}

std::string joinPath(const std::string& a, const std::string& b) {
    if (a.empty()) return b;
    char last = a[a.size() - 1];
    if (last == '/' || last == '\\') return a + b;
    return a + "/" + b;
}

std::string nativePath(std::string path) {
#ifdef _WIN32
    for (char& c : path)
        if (c == '/') c = '\\';
#endif
    return path;
}

static bool makeOneDir(const std::string& path) {
#ifdef _WIN32
    if (CreateDirectoryW(widen(path).c_str(), nullptr)) return true;
    DWORD a = GetFileAttributesW(widen(path).c_str());
    return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
#else
    return mkdir(path.c_str(), 0777) == 0 || errno == EEXIST;
#endif
}

bool makeDirs(const std::string& path) {
    for (size_t i = 1; i < path.size(); ++i)
        if (path[i] == '/' || path[i] == '\\') makeOneDir(path.substr(0, i));  // may fail for "C:"
    return path.empty() || makeOneDir(path);
}

bool readFile(const std::string& path, std::vector<uint8_t>& data) {
    FILE* f = openFile(path, "rb");
    if (!f) return false;
    data.clear();
    uint8_t buf[65536];
    size_t n;
    while ((n = fread(buf, 1, sizeof buf, f)) > 0) {
        data.insert(data.end(), buf, buf + n);
        if (data.size() > 256u * 1024 * 1024) break;
    }
    bool ok = !ferror(f);
    fclose(f);
    return ok;
}

bool writeFile(const std::string& path, const std::vector<uint8_t>& data) {
    FILE* f = openFile(path, "wb");
    if (!f) return false;
    bool ok = data.empty() || fwrite(data.data(), 1, data.size(), f) == data.size();
    if (fclose(f) != 0) ok = false;
    return ok;
}

bool replaceFile(const std::string& from, const std::string& to) {
#ifdef _WIN32
    return MoveFileExW(widen(from).c_str(), widen(to).c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
#else
    return rename(from.c_str(), to.c_str()) == 0;
#endif
}

// ---------------------------------------------------------------- code pages
#include "codepages.inc"

const CodePage* codePages(int& count) {
    count = (int)(sizeof(kCodePages) / sizeof(kCodePages[0]));
    return kCodePages;
}

const CodePage* findCodePage(const std::string& id) {
    std::string want;
    for (char c : id) want += (char)tolower((unsigned char)c);
    for (const CodePage& p : kCodePages)
        if (want == p.id) return &p;
    return nullptr;
}

CharMap::CharMap() {
    for (int& u : uni) u = -1;
}

void CharMap::set(const CodePage& page) { memcpy(uni, page.table, sizeof uni); }

bool CharMap::operator==(const CharMap& o) const { return memcmp(uni, o.uni, sizeof uni) == 0; }

int CharMap::definedCount() const {
    int n = 0;
    for (int u : uni) n += u >= 0;
    return n;
}

int CharMap::byteFor(uint32_t unicode) const {
    if (unicode < 256 && uni[unicode] == (int)unicode) return (int)unicode;
    for (int i = 0; i < 256; ++i)
        if (uni[i] == (int)unicode) return i;
    return -1;
}

// Reads "0xNN" or "U+NNNN" style hexadecimal number; advances p.
static bool parseHex(const char*& p, long& value) {
    while (*p == ' ' || *p == '\t') ++p;
    if ((p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) || ((p[0] == 'U' || p[0] == 'u') && p[1] == '+')) p += 2;
    else return false;
    if (!isxdigit((unsigned char)*p)) return false;
    char* end;
    value = strtol(p, &end, 16);
    p = end;
    return true;
}

bool CharMap::loadFile(const std::string& path, const Log& log) {
    std::vector<uint8_t> data;
    if (!readFile(path, data)) {
        log(Level::Error, tr("Не удалось открыть файл таблицы: ", "Cannot open map file: ") + path);
        return false;
    }
    std::string text(data.begin(), data.end());
    if (text.compare(0, 3, "\xEF\xBB\xBF") == 0) text.erase(0, 3);
    CharMap result;
    int lineNo = 0, count = 0;
    size_t pos = 0;
    while (pos < text.size()) {
        size_t end = text.find('\n', pos);
        if (end == std::string::npos) end = text.size();
        std::string line = text.substr(pos, end - pos);
        pos = end + 1;
        ++lineNo;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ' || line.back() == '\t' || line.back() == 0x1A))
            line.pop_back();
        const char* p = line.c_str();
        while (*p == ' ' || *p == '\t') ++p;
        if (*p == 0 || *p == '#') continue;
        long code = 0, value = 0;
        bool ok = parseHex(p, code) && code >= 0 && code <= 255;
        if (ok) {
            while (*p == ' ' || *p == '\t') ++p;
            if (*p == 0 || *p == '#') continue;  // undefined code point
            ok = parseHex(p, value) && value >= 0 && value <= 0x10FFFF;
        }
        if (!ok) {
            log(Level::Error, tr("Ошибка формата в строке ", "Bad format in line ") + std::to_string(lineNo) + ": " + path);
            return false;
        }
        if (result.uni[code] >= 0)
            log(Level::Warning, tr("Код повторяется, взята последняя строка: строка ", "Duplicate code, last one wins: line ") + std::to_string(lineNo));
        else
            ++count;
        result.uni[code] = (int)value;
    }
    if (!count) {
        log(Level::Error, tr("В файле таблицы нет ни одного символа: ", "No code points defined in ") + path);
        return false;
    }
    *this = result;
    return true;
}

bool CharMap::saveFile(const std::string& path) const {
    std::string out = "#\n# Unicode map, \"Format A\" (unicode.org)\n#\n";
    char buf[64];
    for (int i = 0; i < 256; ++i) {
        if (uni[i] >= 0) snprintf(buf, sizeof buf, "0x%02X\t0x%04X\t#CHAR\n", i, uni[i]);
        else snprintf(buf, sizeof buf, "0x%02X\t      \t#UNDEFINED\n", i);
        out += buf;
    }
    return writeFile(path, std::vector<uint8_t>(out.begin(), out.end()));
}

}  // namespace fc
