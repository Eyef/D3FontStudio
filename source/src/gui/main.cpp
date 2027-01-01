// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 D3 Font Studio authors
//
// This file is part of D3 Font Studio, free software under the GNU General
// Public License, version 3 or any later version. See LICENSE for details.

// D3 Font Studio: graphical front end for Doom 3 / The Dark Mod font export.
#include <algorithm>
#include <cwctype>

#include "app.h"

State g_state;
fc::Font g_font;
fc::Result g_preview;
HINSTANCE g_instance;
HFONT g_uiFont;
static int g_dpi = 96;
int S(int v) { return MulDiv(v, g_dpi, 96); }
std::vector<BaseSize> g_base;
bool g_dirty = true;

namespace {

enum Id {
    IDC_TABS = 100, IDC_PREVIEW_BTN, IDC_CREATE, IDC_CMD, IDC_COPY, IDC_LOG,
    // settings page
    IDC_FONT, IDC_FONT_BROWSE, IDC_FONT_INFO, IDC_NAME, IDC_NAME_INFO, IDC_CODEPAGE,
    IDC_FOLDER, IDC_FOLDER_BROWSE, IDC_PLAIN, IDC_MOD, IDC_LANG, IDC_TGA, IDC_DDS, IDC_DDSFMT,
    IDC_S12, IDC_S24, IDC_S48, IDC_OTHER, IDC_SCALE,
    IDC_BOLD, IDC_BOLD_EDIT, IDC_EDGE, IDC_COMPACT, IDC_HIREZ, IDC_XFIX, IDC_LEGACY, IDC_NOWARN, IDC_FIT,
    IDC_STARTNUM, IDC_PLACEAT, IDC_PLACEAT_BROWSE, IDC_PLACEAT_CLEAR, IDC_PLACEAT_NAME,
    // character table page
    IDC_CODEPAGE2, IDC_MAP_LOAD, IDC_MAP_SAVE, IDC_MAP_RESET, IDC_MAP_STATUS, IDC_GRID,
    IDC_CELL_TITLE, IDC_CELL_CHAR, IDC_CELL_HEX, IDC_CELL_APPLY, IDC_CELL_REMOVE, IDC_CELL_REVERT, IDC_CELL_INFO,
    // preview page
    IDC_PV_SIZE, IDC_PV_TEXTMODE, IDC_PV_TEXMODE, IDC_PV_PAGE, IDC_PV_ZOOM, IDC_PV_BOXES, IDC_PV_BG, IDC_PV_SAMPLE,
    IDC_CANVAS, IDC_PV_INFO,
    // the ids of the DAT editor page are in app.h
    // menu
    IDM_OPEN = 500, IDM_SAVE, IDM_OPEN_DAT, IDM_EXIT, IDM_HELP, IDM_ABOUT,
    IDM_LANG0 = 600  // + fc::Lang
};

const int kPages = 4;
HWND g_main, g_tabs, g_page[kPages], g_tooltip;
bool g_filling = false;  // controls are being set from code
int g_tab = 0;
std::wstring g_logText;

std::wstring W(const std::string& s) { return fc::widen(s); }
std::string U(const std::wstring& s) { return fc::narrow(s); }

}  // namespace

// ---------------------------------------------------------------- small helpers
namespace ui {

HWND find(int id) {
    for (HWND page : g_page)
        if (page)
            if (HWND h = GetDlgItem(page, id)) return h;
    return GetDlgItem(g_main, id);
}

std::wstring text(int id) {
    HWND h = find(id);
    std::wstring s(GetWindowTextLengthW(h) + 1, 0);
    s.resize(GetWindowTextW(h, &s[0], (int)s.size()));
    return s;
}

void setText(int id, const std::wstring& s) {
    if (text(id) == s) return;
    const bool was = g_filling;
    g_filling = true;
    SetWindowTextW(find(id), s.c_str());
    g_filling = was;
}

bool checked(int id) { return SendMessageW(find(id), BM_GETCHECK, 0, 0) == BST_CHECKED; }
void check(int id, bool on) { SendMessageW(find(id), BM_SETCHECK, on ? BST_CHECKED : BST_UNCHECKED, 0); }
int combo(int id) { return (int)SendMessageW(find(id), CB_GETCURSEL, 0, 0); }
void select(int id, int i) { SendMessageW(find(id), CB_SETCURSEL, i, 0); }
void add(int id, const wchar_t* s) { SendMessageW(find(id), CB_ADDSTRING, 0, (LPARAM)s); }

HWND make(HWND parent, const wchar_t* cls, const wchar_t* title, DWORD style, int x, int y, int w, int h, int id, DWORD ex) {
    HWND c = CreateWindowExW(ex, cls, title, WS_CHILD | WS_VISIBLE | style, S(x), S(y), S(w), S(h), parent, (HMENU)(INT_PTR)id,
                             g_instance, nullptr);
    SendMessageW(c, WM_SETFONT, (WPARAM)g_uiFont, FALSE);
    return c;
}

HWND label(HWND p, const wchar_t* s, int x, int y, int w, int id) { return make(p, L"STATIC", s, SS_NOPREFIX, x, y, w, 18, id); }
HWND group(HWND p, const wchar_t* s, int x, int y, int w, int h) { return make(p, L"BUTTON", s, BS_GROUPBOX, x, y, w, h); }
HWND button(HWND p, const wchar_t* s, int x, int y, int w, int id) { return make(p, L"BUTTON", s, WS_TABSTOP, x, y, w, 26, id); }
HWND checkbox(HWND p, const wchar_t* s, int x, int y, int w, int id) {
    return make(p, L"BUTTON", s, BS_AUTOCHECKBOX | WS_TABSTOP, x, y, w, 22, id);
}
HWND edit(HWND p, int x, int y, int w, int id, DWORD style) {
    return make(p, L"EDIT", L"", ES_AUTOHSCROLL | WS_TABSTOP | style, x, y, w, 23, id, WS_EX_CLIENTEDGE);
}
HWND dropdown(HWND p, int x, int y, int w, int id, DWORD style) {
    return make(p, L"COMBOBOX", L"", style | WS_VSCROLL | WS_TABSTOP, x, y, w, 300, id);
}

void tip(int id, const wchar_t* s) {
    HWND control = find(id);
    TOOLINFOW ti = {};
    ti.cbSize = TTTOOLINFOW_V1_SIZE;
    ti.uFlags = TTF_IDISHWND | TTF_SUBCLASS;
    ti.hwnd = GetParent(control);
    ti.uId = (UINT_PTR)control;
    ti.lpszText = const_cast<wchar_t*>(s);
    SendMessageW(g_tooltip, TTM_ADDTOOLW, 0, (LPARAM)&ti);
}

void logLine(fc::Level level, const std::string& s) {
    std::wstring line = level == fc::Level::Error     ? std::wstring(T(L"ОШИБКА: ", L"ERROR: "))
                        : level == fc::Level::Warning ? std::wstring(T(L"Внимание: ", L"Warning: "))
                                                      : std::wstring();
    g_logText += line + W(s) + L"\r\n";
    if (g_logText.size() > 30000) g_logText.erase(0, g_logText.size() - 20000);
    HWND h = find(IDC_LOG);
    SetWindowTextW(h, g_logText.c_str());
    SendMessageW(h, EM_SETSEL, g_logText.size(), g_logText.size());
    SendMessageW(h, EM_SCROLLCARET, 0, 0);
}

void message(const std::wstring& s, UINT icon) { MessageBoxW(g_main, s.c_str(), L"D3 Font Studio", MB_OK | icon); }

// ---------------------------------------------------------------- file dialogs
// "name\0pattern\0" pairs for the file dialogs; the terminating zero is the one of the string itself.
std::wstring fileFilter(const wchar_t* name, const wchar_t* pattern, bool all) {
    std::wstring f = name;
    f += L'\0';
    f += pattern;
    f += L'\0';
    if (all) {
        f += T(L"Все файлы", L"All files");
        f += L'\0';
        f += L"*.*";
        f += L'\0';
    }
    return f;
}

bool fileDialog(bool save, const wchar_t* filter, const wchar_t* extension, std::wstring& path) {
    wchar_t buf[2048] = L"";
    if (path.size() < 2047) wcscpy(buf, path.c_str());
    for (wchar_t* p = buf; *p; ++p)
        if (*p == L'/') *p = L'\\';
    OPENFILENAMEW of = {};
    of.lStructSize = sizeof of;
    of.hwndOwner = g_main;
    of.lpstrFilter = filter;
    of.lpstrFile = buf;
    of.nMaxFile = 2048;
    of.lpstrDefExt = extension;
    of.Flags = OFN_NOCHANGEDIR | OFN_HIDEREADONLY | (save ? OFN_OVERWRITEPROMPT : OFN_FILEMUSTEXIST);
    if (!(save ? GetSaveFileNameW(&of) : GetOpenFileNameW(&of))) return false;
    path = buf;
    return true;
}

}  // namespace ui

using namespace ui;

namespace {

int CALLBACK selectStartFolder(HWND h, UINT msg, LPARAM, LPARAM data) {
    if (msg == BFFM_INITIALIZED) SendMessageW(h, BFFM_SETSELECTIONW, TRUE, data);
    return 0;
}

bool folderDialog(std::wstring& path) {
    BROWSEINFOW bi = {};
    bi.hwndOwner = g_main;
    bi.lpszTitle = T(L"Папка для готового шрифта (или корень мода)", L"Folder for the font (or the mod root)");
    bi.ulFlags = BIF_RETURNONLYFSDIRS | BIF_NEWDIALOGSTYLE;
    bi.lParam = (LPARAM)path.c_str();
    bi.lpfn = selectStartFolder;
    PIDLIST_ABSOLUTE item = SHBrowseForFolderW(&bi);
    if (!item) return false;
    wchar_t buf[MAX_PATH];
    const bool ok = SHGetPathFromIDListW(item, buf);
    CoTaskMemFree(item);
    if (ok) path = buf;
    return ok;
}

std::wstring specialFolder(int which) {
    wchar_t buf[MAX_PATH] = L"";
    SHGetFolderPathW(nullptr, which | CSIDL_FLAG_CREATE, nullptr, 0, buf);
    return buf;
}

// ---------------------------------------------------------------- derived values
std::vector<int> selectedSizes() {
    std::vector<int> v;
    if (g_state.size12) v.push_back(12);
    if (g_state.size24) v.push_back(24);
    if (g_state.size48) v.push_back(48);
    int n = 0;
    for (size_t i = 0; i <= g_state.otherSizes.size(); ++i) {
        const wchar_t c = i < g_state.otherSizes.size() ? g_state.otherSizes[i] : L' ';
        if (c >= L'0' && c <= L'9') n = std::min(n * 10 + (c - L'0'), 1000);
        else if (n) v.push_back(n), n = 0;
    }
    std::sort(v.begin(), v.end());
    v.erase(std::unique(v.begin(), v.end()), v.end());
    return v;
}

std::string title() {
    const bool automatic = g_state.opt.name.empty();
    return fc::cleanTitle(automatic ? g_font.family() : g_state.opt.name, [](fc::Level, const std::string&) {},
                          automatic ? fc::kMaxAutoTitle : fc::kMaxTitle);
}

bool isCustomMap() {
    const fc::CodePage* base = fc::findCodePage(g_state.codepage);
    if (!base) return true;
    fc::CharMap m;
    m.set(*base);
    return !(m == g_state.opt.map);
}

bool isPrintable(int uni) { return uni >= 32 && !(uni >= 127 && uni < 160); }

}  // namespace
std::wstring ui::charText(int uni) {
    std::wstring s;
    if (!isPrintable(uni)) return s;
    if (uni < 0x10000) s += (wchar_t)uni;
    else s += (wchar_t)(0xD800 + ((uni - 0x10000) >> 10)), s += (wchar_t)(0xDC00 + ((uni - 0x10000) & 0x3FF));
    return s;
}

std::wstring ui::hexText(int uni) {
    wchar_t buf[16] = L"";
    if (uni >= 0) swprintf(buf, 16, L"%04X", uni);
    return buf;
}
namespace {

std::wstring quoted(const std::wstring& s) { return L"\"" + s + L"\""; }

std::wstring mapSavePath() {
    std::wstring folder = W(g_state.out.folder);
    if (!folder.empty() && folder.back() != L'\\' && folder.back() != L'/') folder += L'\\';
    return folder + W(title().empty() ? std::string("custom") : title()) + L".map";
}

std::wstring metricsSavePath() {
    std::wstring path = mapSavePath();
    return path.substr(0, path.size() - 4) + L".metrics";
}

std::wstring commandLine() {
    const fc::Options& o = g_state.opt;
    const fc::Output& out = g_state.out;
    std::wstring c = L"ExportUnicodeFontToDoom3.exe " + quoted(o.fontPath.empty() ? T(L"<шрифт.ttf>", L"<font.ttf>") : W(o.fontPath));
    if (isCustomMap()) c += L" -unicodeMap " + quoted(mapSavePath());
    else c += L" -codepage " + W(g_state.codepage);
    const std::vector<int> sizes = selectedSizes();
    if (sizes != std::vector<int>{12, 24, 48})
        for (int s : sizes) c += L" -size " + std::to_wstring(s);
    if (!o.name.empty()) c += L" -name " + quoted(W(o.name));
    if (o.xfix != fc::XFix::Font) c += o.xfix == fc::XFix::None ? L" -xOffsetFix none" : L" -xOffsetFix glyph";
    if (out.tga && out.dds) c += L" -textureFormat tga -textureFormat dds";
    else if (out.dds) c += L" -textureFormat dds";
    if (out.dds && out.ddsFormat != fc::DdsFormat::Dxt3)
        c += out.ddsFormat == fc::DdsFormat::Dxt5 ? L" -ddsFormat dxt5" : L" -ddsFormat rgba";
    if (o.noXOffsetWarnings) c += L" -noXOffsetWarnings";
    if (o.startFileNumber) c += L" -startFileNumber " + std::to_wstring(o.startFileNumber);
    if (o.awayFromEdge) c += L" -awayFromEdge " + std::to_wstring(o.awayFromEdge);
    if (o.compact) c += L" -compact";
    if (o.hirez) c += L" -hirez";
    if (o.bolding) c += L" -bolding " + std::to_wstring(o.bolding);
    if (!o.placeAtPath.empty()) c += L" -placeAt " + quoted(W(o.placeAtPath));
    if (o.engineScale && !sizes.empty() && sizes.back() != 48) c += L" -engineScale";
    if (o.legacyPadding) c += L" -legacyXOffset";
    if (o.lightHinting) c += L" -lightHinting";
    if (fc::anyTweak(g_state.tweaks)) c += L" -metrics " + quoted(metricsSavePath());
    if (!out.folder.empty()) c += L" -out " + quoted(W(out.folder));
    if (out.modLayout) c += L" -modLayout " + W(out.language);
    return c;
}

// ---------------------------------------------------------------- information lines
void updateInfo() {
    // font
    std::wstring info;
    if (g_state.opt.fontPath.empty()) {
        info = T(L"Выберите файл .ttf или .otf (можно перетащить в окно).", L"Choose a .ttf or .otf file (or drop it on the window).");
    } else if (!g_font.loaded()) {
        info = T(L"Не удалось открыть этот файл как шрифт.", L"This file could not be opened as a font.");
    } else {
        int total = 0, missing = 0;
        std::wstring examples;
        for (int u : g_state.opt.map.uni) {
            if (u < 0 || !isPrintable(u) || u == 0xA0 || u == 0xAD) continue;
            ++total;
            if (!g_font.hasChar(u)) {
                if (missing++ < 14) examples += charText(u) + L' ';
            }
        }
        info = W(g_font.family() + " " + g_font.style()) + L"\n";
        if (!missing)
            info += T(L"Все символы таблицы есть в шрифте: ", L"The font has every character of the table: ") + std::to_wstring(total);
        else
            info += T(L"Нет в шрифте: ", L"Missing in the font: ") + std::to_wstring(missing) + T(L" из ", L" of ") + std::to_wstring(total) +
                    L":  " + examples + (missing > 14 ? L"…" : L"");
    }
    setText(IDC_FONT_INFO, info);

    // name
    const std::string raw = g_state.opt.name.empty() ? g_font.family() : g_state.opt.name;
    const int limit = g_state.opt.name.empty() ? fc::kMaxAutoTitle : fc::kMaxTitle;
    std::wstring name = std::to_wstring(raw.size()) + L"/" + std::to_wstring(limit);
    if (g_state.opt.name.empty() && g_font.loaded()) name += T(L"  авто: ", L"  auto: ") + W(title());
    if ((int)raw.size() > limit) name += std::wstring(L"\n") + T(L"  — будет обрезано", L"  — will be cut");
    setText(IDC_NAME_INFO, name);

    // table
    int changed = 0;
    if (const fc::CodePage* base = fc::findCodePage(g_state.codepage))
        for (int i = 0; i < 256; ++i) changed += base->table[i] != g_state.opt.map.uni[i];
    setText(IDC_MAP_STATUS, T(L"Определено: ", L"Defined: ") + std::to_wstring(g_state.opt.map.definedCount()) +
                                T(L"   изменено вручную: ", L"   changed: ") + std::to_wstring(changed));
    setText(IDC_CMD, commandLine());
}

void updateCell() {
    const int code = gridSelection(find(IDC_GRID));
    const int uni = g_state.opt.map.uni[code];
    wchar_t head[64];
    swprintf(head, 64, T(L"Ячейка 0x%02X (байт %d)", L"Cell 0x%02X (byte %d)"), code, code);
    setText(IDC_CELL_TITLE, head);
    setText(IDC_CELL_CHAR, charText(uni));
    setText(IDC_CELL_HEX, hexText(uni));
    std::wstring info;
    if (uni < 0) info = T(L"Не используется: в игре будет «пустой квадрат» (глиф U+0000).",
                          L"Unused: the game shows the missing glyph (U+0000).");
    else if (!isPrintable(uni)) info = T(L"Управляющий код, не виден.", L"Control code, not visible.");
    else if (g_font.loaded() && !g_font.hasChar(uni)) info = T(L"Этого символа НЕТ в выбранном шрифте.", L"The chosen font does NOT have this character.");
    else info = T(L"Символ есть в шрифте.", L"The font has this character.");
    setText(IDC_CELL_INFO, info);
}

void changed() {
    g_dirty = true;
    updateInfo();
    InvalidateRect(find(IDC_GRID), nullptr, FALSE);
}

// ---------------------------------------------------------------- state <-> controls
int codePageIndex(const std::string& id) {
    int n;
    const fc::CodePage* pages = fc::codePages(n);
    for (int i = 0; i < n; ++i)
        if (id == pages[i].id) return i;
    return 0;
}

void fillControls() {
    g_filling = true;
    const fc::Options& o = g_state.opt;
    const fc::Output& out = g_state.out;
    setText(IDC_FONT, W(o.fontPath));
    setText(IDC_NAME, W(o.name));
    select(IDC_CODEPAGE, codePageIndex(g_state.codepage));
    select(IDC_CODEPAGE2, codePageIndex(g_state.codepage));
    select(IDC_ED_CODEPAGE, codePageIndex(g_state.codepage));
    setText(IDC_FOLDER, W(out.folder));
    check(IDC_PLAIN, !out.modLayout);
    check(IDC_MOD, out.modLayout);
    setText(IDC_LANG, W(out.language));
    EnableWindow(find(IDC_LANG), out.modLayout);
    check(IDC_TGA, out.tga);
    check(IDC_DDS, out.dds);
    select(IDC_DDSFMT, (int)out.ddsFormat);
    EnableWindow(find(IDC_DDSFMT), out.dds);
    check(IDC_S12, g_state.size12);
    check(IDC_S24, g_state.size24);
    check(IDC_S48, g_state.size48);
    setText(IDC_OTHER, g_state.otherSizes);
    select(IDC_SCALE, o.engineScale ? 0 : 1);
    SendMessageW(find(IDC_BOLD), TBM_SETPOS, TRUE, o.bolding);
    setText(IDC_BOLD_EDIT, std::to_wstring(o.bolding));
    setText(IDC_EDGE, std::to_wstring(o.awayFromEdge));
    check(IDC_COMPACT, o.compact);
    check(IDC_HIREZ, o.hirez);
    select(IDC_XFIX, o.xfix == fc::XFix::Font ? 0 : o.xfix == fc::XFix::Glyph ? 1 : 2);
    check(IDC_LEGACY, o.legacyPadding);
    check(IDC_NOWARN, o.noXOffsetWarnings);
    select(IDC_FIT, o.lightHinting ? 1 : 0);
    setText(IDC_STARTNUM, std::to_wstring(o.startFileNumber));
    setText(IDC_PLACEAT, W(o.placeAtPath));
    setText(IDC_PV_SAMPLE, g_state.sample);
    setText(IDC_ED_SAMPLE, g_state.sample);
    g_filling = false;
}

void loadFontFile() {
    g_font.unload();
    if (!g_state.opt.fontPath.empty()) g_font.load(g_state.opt.fontPath);
}

int number(const std::wstring& s, int lo, int hi) { return std::min(std::max((int)wcstol(s.c_str(), nullptr, 10), lo), hi); }

const wchar_t* const kLangNames[fc::kLangCount] = {L"Русский", L"English", L"Polski", L"Čeština", L"Magyar",
                                                  L"Français", L"Deutsch", L"Italiano", L"Español"};
const char* const kLangCodes[fc::kLangCount] = {"ru", "en", "pl", "cs", "hu", "fr", "de", "it", "es"};

// Pangrams for the preview, in the order of fc::Lang.
// The preview text does not depend on the interface language: an English line with basic and extended
// Latin, a Cyrillic line, then digits. What the code page lacks is drawn as red frames.
std::wstring sampleText(bool central) {
    return std::wstring(L"The quick brown fox jumps over the lazy dog. ") +
           (central ? L"Łódź, Škoda, Žižka, Győr" : L"Café, naïve, façade, Señor, Über") +
           L"\r\nСъешь же ещё этих мягких французских булок, да выпей чаю.\r\n0123456789  «The Dark Mod» — Doom 3";
}

// Central European code pages get their own extended letters.
std::wstring defaultSample(const std::string& page) {
    const fc::CodePage* p = fc::findCodePage(page);
    if (!p) return sampleText(false);
    fc::CharMap map;
    map.set(*p);
    return sampleText(map.byteFor(0x0141) >= 0 && map.byteFor(0x00F1) < 0);
}

bool isDefaultSample(const std::wstring& text) { return text == sampleText(false) || text == sampleText(true); }

void useCodePage(const std::string& id) {
    const fc::CodePage* page = fc::findCodePage(id);
    if (!page) return;
    const bool defaultText = isDefaultSample(g_state.sample);
    g_state.codepage = id;
    g_state.opt.map.set(*page);
    if (defaultText) g_state.sample = defaultSample(id);
}

// ---------------------------------------------------------------- settings files
bool g_langChosen = false;  // picked in the menu, so worth remembering

std::string serialise() {
    const fc::Options& o = g_state.opt;
    const fc::Output& out = g_state.out;
    std::string s;
    auto line = [&s](const std::string& k, const std::string& v) { s += k + "=" + v + "\n"; };
    auto num = [&line](const std::string& k, int v) { line(k, std::to_string(v)); };
    line("font", o.fontPath);
    line("name", o.name);
    line("codepage", g_state.codepage);
    std::string map;
    for (int u : o.map.uni) map += std::to_string(u) + ",";
    line("map", map);
    num("size12", g_state.size12);
    num("size24", g_state.size24);
    num("size48", g_state.size48);
    line("otherSizes", U(g_state.otherSizes));
    num("xfix", (int)o.xfix);
    num("legacy", o.legacyPadding);
    num("engineScale", o.engineScale);
    num("noWarnings", o.noXOffsetWarnings);
    num("compact", o.compact);
    num("hirez", o.hirez);
    num("bolding", o.bolding);
    num("edge", o.awayFromEdge);
    num("startNumber", o.startFileNumber);
    line("placeAt", o.placeAtPath);
    line("folder", out.folder);
    num("modLayout", out.modLayout);
    line("language", out.language);
    num("tga", out.tga);
    num("dds", out.dds);
    num("ddsFormat", (int)out.ddsFormat);
    if (g_langChosen) line("uiLang", kLangCodes[(int)fc::g_lang]);
    num("light", o.lightHinting);
    for (const std::string& metric : fc::tweakLines(g_state.tweaks)) line("metric", metric);
    std::wstring sample = g_state.sample;
    for (wchar_t& c : sample)
        if (c == L'\n') c = L'\x01';
    sample.erase(std::remove(sample.begin(), sample.end(), L'\r'), sample.end());
    if (!isDefaultSample(g_state.sample)) line("previewText", U(sample));
    return s;
}

// The interface language is restored only from the automatic settings of the previous session, and
// only if it was picked in the menu.
bool loadSettings(const std::string& path, bool restoreLanguage = false) {
    std::vector<uint8_t> data;
    if (!fc::readFile(path, data)) return false;
    const std::string all(data.begin(), data.end());
    if (all.compare(0, 5, "font=") != 0) return false;
    fc::Options& o = g_state.opt;
    fc::Output& out = g_state.out;
    bool custom = false;  // the file carries its own preview text
    size_t pos = 0;
    g_state.tweaks.clear();
    while (pos < all.size()) {
        size_t end = all.find('\n', pos);
        if (end == std::string::npos) end = all.size();
        std::string line = all.substr(pos, end - pos);
        pos = end + 1;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string k = line.substr(0, eq), v = line.substr(eq + 1);
        const int n = atoi(v.c_str());
        if (k == "font") o.fontPath = v;
        else if (k == "name") o.name = v;
        else if (k == "codepage") {
            g_state.codepage = fc::findCodePage(v) ? v : "cp1251";
            o.map.set(*fc::findCodePage(g_state.codepage));  // the "map" line, written later, overrides it
        }
        else if (k == "map") {
            const char* p = v.c_str();
            for (int i = 0; i < 256 && *p; ++i) {
                char* next;
                const long u = strtol(p, &next, 10);
                o.map.uni[i] = u >= -1 && u <= 0x10FFFF ? (int)u : -1;
                p = *next == ',' ? next + 1 : next;
            }
        } else if (k == "size12") g_state.size12 = n;
        else if (k == "size24") g_state.size24 = n;
        else if (k == "size48") g_state.size48 = n;
        else if (k == "otherSizes") g_state.otherSizes = W(v);
        else if (k == "xfix") o.xfix = (fc::XFix)std::min(std::max(n, 0), 2);
        else if (k == "legacy") o.legacyPadding = n;
        else if (k == "engineScale") o.engineScale = n;
        else if (k == "noWarnings") o.noXOffsetWarnings = n;
        else if (k == "compact") o.compact = n;
        else if (k == "hirez") o.hirez = n;
        else if (k == "bolding") o.bolding = std::min(std::max(n, -128), 256);
        else if (k == "edge") o.awayFromEdge = std::min(std::max(n, 0), 15);
        else if (k == "startNumber") o.startFileNumber = std::min(std::max(n, 0), 99);
        else if (k == "placeAt") o.placeAtPath = v;
        else if (k == "folder") out.folder = v;
        else if (k == "modLayout") out.modLayout = n;
        else if (k == "language") out.language = v;
        else if (k == "tga") out.tga = n;
        else if (k == "dds") out.dds = n;
        else if (k == "ddsFormat") out.ddsFormat = (fc::DdsFormat)std::min(std::max(n, 0), 2);
        else if (k == "light") o.lightHinting = n;
        else if (k == "metric") fc::readTweakLine(v, g_state.tweaks);
        else if (k == "uiLang") {
            for (int i = 0; i < fc::kLangCount && restoreLanguage; ++i)
                if (v == kLangCodes[i]) {
                    fc::g_lang = (fc::Lang)i;
                    g_langChosen = true;
                }
        }
        else if (k == "previewText") {
            custom = true;
            g_state.sample.clear();
            for (wchar_t c : W(v))
                if (c == L'\x01') g_state.sample += L"\r\n";
                else g_state.sample += c;
        }
    }
    if (!custom) g_state.sample = defaultSample(g_state.codepage);
    return true;
}

bool saveSettings(const std::string& path) {
    const std::string s = serialise();
    return fc::writeFile(path, std::vector<uint8_t>(s.begin(), s.end()));
}

std::string autoSettingsPath() {
    const std::wstring dir = specialFolder(CSIDL_APPDATA) + L"\\D3FontStudio";
    CreateDirectoryW(dir.c_str(), nullptr);
    return U(dir + L"\\last.d3font");
}

// ---------------------------------------------------------------- preview and export
void updatePreviewLists() {
    const int size = std::max(combo(IDC_PV_SIZE), 0);
    SendMessageW(find(IDC_PV_SIZE), CB_RESETCONTENT, 0, 0);
    for (const fc::SizeResult& s : g_preview.sizes) add(IDC_PV_SIZE, (std::to_wstring(s.size) + L" pt").c_str());
    g_canvas.sizeIndex = g_preview.sizes.empty() ? 0 : std::min(size, (int)g_preview.sizes.size() - 1);
    select(IDC_PV_SIZE, g_canvas.sizeIndex);
    SendMessageW(find(IDC_PV_PAGE), CB_RESETCONTENT, 0, 0);
    if (!g_preview.sizes.empty()) {
        const fc::SizeResult& s = g_preview.sizes[g_canvas.sizeIndex];
        for (const fc::Page& p : s.pages) add(IDC_PV_PAGE, W(p.name).c_str());
        g_canvas.page = std::max(0, std::min(g_canvas.page, (int)s.pages.size() - 1));
        select(IDC_PV_PAGE, g_canvas.page);
        std::wstring info = T(L"Текстур: ", L"Textures: ") + std::to_wstring(s.pages.size()) + L"  (" +
                            (s.hirez ? L"512×512" : L"256×256") + L")";
        setText(IDC_PV_INFO, info);
    } else {
        setText(IDC_PV_INFO, L"");
    }
    EnableWindow(find(IDC_PV_PAGE), g_canvas.textures);
    canvasRefresh(find(IDC_CANVAS));
}

}  // namespace

void applyProjectTweaks() {
    int keys[256];
    fc::tweakKeys(g_state.opt.map, keys);
    for (size_t i = 0; i < g_base.size() && i < g_preview.sizes.size(); ++i) {
        fc::SizeResult& s = g_preview.sizes[i];
        const auto t = g_state.tweaks.find(s.size);
        fc::applyTweak(t == g_state.tweaks.end() ? fc::SizeTweak() : t->second, keys, g_base[i].glyphs, g_base[i].scale,
                       s.glyphs, s.glyphScale);
    }
    setText(IDC_CMD, commandLine());  // it gets -metrics as soon as there is something to apply
    canvasRefresh(find(IDC_CANVAS));
}

bool generateNow(bool interactive) {
    if (g_state.opt.fontPath.empty()) {
        if (interactive) message(T(L"Сначала выберите файл шрифта.", L"Choose a font file first."), MB_ICONWARNING);
        return false;
    }
    const std::vector<int> sizes = selectedSizes();
    if (sizes.empty()) {
        if (interactive) message(T(L"Отметьте хотя бы один размер.", L"Select at least one size."), MB_ICONWARNING);
        return false;
    }
    fc::Options o = g_state.opt;
    o.sizes = sizes;
    std::string lastError;
    HCURSOR old = SetCursor(LoadCursor(nullptr, IDC_WAIT));
    const bool ok = fc::generate(o, g_preview, [&lastError](fc::Level level, const std::string& s) {
        if (level == fc::Level::Error) lastError = s;
        logLine(level, s);
    });
    SetCursor(old);
    if (!ok) {
        g_preview = fc::Result();
        if (interactive) message(W(lastError), MB_ICONERROR);
    }
    g_dirty = !ok;
    g_base.assign(g_preview.sizes.size(), BaseSize());
    for (size_t i = 0; i < g_base.size(); ++i) {
        std::copy(std::begin(g_preview.sizes[i].glyphs), std::end(g_preview.sizes[i].glyphs), g_base[i].glyphs);
        g_base[i].scale = g_preview.sizes[i].glyphScale;
    }
    applyProjectTweaks();
    if (ok && fc::anyTweak(g_state.tweaks))
        logLine(fc::Level::Info, fc::tr("Применены правки метрик из редактора DAT.", "The metric corrections from the DAT editor are applied."));
    updatePreviewLists();
    editorRefresh();
    return ok;
}

namespace {

void createFont() {
    if (g_state.out.folder.empty()) {
        message(T(L"Укажите папку для результата.", L"Choose an output folder."), MB_ICONWARNING);
        return;
    }
    if (!g_state.out.tga && !g_state.out.dds) {
        message(T(L"Отметьте хотя бы один формат текстур: TGA или DDS.", L"Select at least one texture format: TGA or DDS."), MB_ICONWARNING);
        return;
    }
    g_logText.clear();
    if (!generateNow(true)) return;
    const fc::Output& out = g_state.out;
    const std::string dir = fc::joinPath(out.folder, out.modLayout ? "fonts/" + out.language + "/" + g_preview.title : g_preview.title);
    for (const fc::SizeResult& s : g_preview.sizes) {
        const std::wstring dat = W(fc::joinPath(dir, "fontImage_" + std::to_string(s.size) + ".dat"));
        if (GetFileAttributesW(dat.c_str()) != INVALID_FILE_ATTRIBUTES) {
            const std::wstring q = T(L"В этой папке уже есть шрифт:\n", L"This folder already contains a font:\n") + W(fc::nativePath(dir)) +
                                   T(L"\n\nПерезаписать файлы?", L"\n\nOverwrite the files?");
            if (MessageBoxW(g_main, q.c_str(), L"D3 Font Studio", MB_YESNO | MB_ICONQUESTION) != IDYES) return;
            break;
        }
    }
    HCURSOR old = SetCursor(LoadCursor(nullptr, IDC_WAIT));
    std::string lastError;
    bool ok = fc::writeResult(g_preview, out, [&lastError](fc::Level level, const std::string& s) {
        if (level == fc::Level::Error) lastError = s;
        logLine(level, s);
    });
    if (ok && isCustomMap()) {
        const std::string path = U(mapSavePath());
        ok = g_state.opt.map.saveFile(path);
        if (ok) logLine(fc::Level::Info, fc::tr("Таблица символов сохранена: ", "Character map saved: ") + fc::nativePath(path));
        else lastError = fc::tr("Не удалось сохранить таблицу символов: ", "Could not save the character map: ") + fc::nativePath(path);
    }
    if (ok && fc::anyTweak(g_state.tweaks)) {
        const std::string path = U(metricsSavePath());
        ok = fc::saveTweaks(path, g_state.tweaks);
        if (ok) logLine(fc::Level::Info, fc::tr("Записан ", "Wrote ") + fc::nativePath(path));
        else lastError = fc::tr("Не удалось записать файл: ", "Cannot write file: ") + fc::nativePath(path);
    }
    SetCursor(old);
    if (!ok) {
        message(W(lastError), MB_ICONERROR);
        return;
    }
    const std::wstring q = T(L"Шрифт создан.\n", L"The font has been created.\n") + W(fc::nativePath(dir)) + T(L"\n\nОткрыть папку?", L"\n\nOpen the folder?");
    if (MessageBoxW(g_main, q.c_str(), L"D3 Font Studio", MB_YESNO | MB_ICONINFORMATION) == IDYES) {
        ShellExecuteW(g_main, L"open", W(fc::nativePath(dir)).c_str(), nullptr, nullptr, SW_SHOWNORMAL);
    }
}

void openFont(const std::wstring& path) {
    // corrections made for one font rarely suit another one
    if (fc::anyTweak(g_state.tweaks) && U(path) != g_state.opt.fontPath &&
        MessageBoxW(g_main,
                    T(L"Сбросить правки метрик, сделанные в редакторе DAT для прежнего шрифта?",
                      L"Discard the metric corrections made in the DAT editor for the previous font?"),
                    L"D3 Font Studio", MB_YESNO | MB_ICONQUESTION) == IDYES)
        g_state.tweaks.clear();
    g_state.opt.fontPath = U(path);
    loadFontFile();
    setText(IDC_FONT, path);
    changed();
    updateCell();
    if (g_tab == 2 || g_tab == 3) generateNow(false);
}

void loadMapFile(const std::wstring& path) {
    fc::CharMap map = g_state.opt.map;
    std::string error;
    if (!map.loadFile(U(path), [&error](fc::Level level, const std::string& s) {
            logLine(level, s);
            if (level == fc::Level::Error) error = s;
        })) {
        message(W(error), MB_ICONERROR);
        return;
    }
    g_state.opt.map = map;
    logLine(fc::Level::Info, fc::tr("Таблица загружена: ", "Map loaded: ") + U(path));
    changed();
    updateCell();
}

void usePlaceAt(const std::wstring& path) {
    g_state.opt.placeAtPath = U(path);
    setText(IDC_PLACEAT, path);
    changed();
}

// Takes -name and size from a DAT file, so that placeAt matches its texture names.
void nameFromDat() {
    fc::GlyphDesc glyphs[256];
    float scale;
    if (g_state.opt.placeAtPath.empty() || !fc::readDat(g_state.opt.placeAtPath, glyphs, scale)) {
        message(T(L"Сначала выберите корректный файл fontImage_*.dat.", L"Choose a valid fontImage_*.dat file first."), MB_ICONWARNING);
        return;
    }
    // shader is "fonts/<name>_<n>_<size>.tga"
    const std::string& s = glyphs['A'].shader;
    const size_t a = s.rfind('_'), b = a == std::string::npos || a == 0 ? std::string::npos : s.rfind('_', a - 1);
    if (s.size() < 11 || b == std::string::npos || b <= 6) {
        message(T(L"Имена текстур в этом DAT-файле имеют другой формат.", L"Texture names in this DAT file have a different format."),
                MB_ICONWARNING);
        return;
    }
    const int size = atoi(s.c_str() + a + 1);
    g_state.opt.name = s.substr(6, b - 6);
    g_state.size12 = size == 12;
    g_state.size24 = size == 24;
    g_state.size48 = size == 48;
    g_state.otherSizes = size == 12 || size == 24 || size == 48 ? L"" : std::to_wstring(size);
    fillControls();
    changed();
}

void showTab(int index);

void openAny(const std::wstring& path) {
    std::wstring ext = path.size() > 4 ? path.substr(path.rfind(L'.') == std::wstring::npos ? path.size() : path.rfind(L'.')) : L"";
    for (wchar_t& c : ext) c = towlower(c);
    // a DAT dropped on the settings page is the placeAt file, anywhere else it is opened in the editor
    if (ext == L".dat") {
        if (g_tab == 0 && IsWindowVisible(g_main)) usePlaceAt(path);
        else if (editorOpen(path)) showTab(3);
    }
    else if (ext == L".map" || ext == L".txt") loadMapFile(path);
    else if (ext == L".d3font") {
        if (loadSettings(U(path))) {
            loadFontFile();
            fillControls();
            changed();
            updateCell();
            if (g_tab == 3) editorShown();
        }
    } else openFont(path);
}

// ---------------------------------------------------------------- building the window
void buildSettingsPage(HWND p) {
    group(p, T(L"Шрифт", L"Font"), 8, 4, 500, 190);
    label(p, T(L"Файл:", L"File:"), 20, 28, 90);
    edit(p, 112, 25, 292, IDC_FONT);
    button(p, T(L"Обзор…", L"Browse…"), 410, 23, 86, IDC_FONT_BROWSE);
    make(p, L"STATIC", L"", SS_NOPREFIX, 112, 54, 384, 52, IDC_FONT_INFO);
    label(p, T(L"Имя в игре:", L"Name in game:"), 20, 114, 90);
    edit(p, 112, 111, 160, IDC_NAME, ES_LOWERCASE);
    make(p, L"STATIC", L"", SS_NOPREFIX, 280, 114, 224, 28, IDC_NAME_INFO);  // two lines
    label(p, T(L"Кодировка:", L"Code page:"), 20, 148, 90);
    dropdown(p, 112, 144, 384, IDC_CODEPAGE);

    group(p, T(L"Куда сохранить", L"Output"), 8, 200, 500, 162);
    label(p, T(L"Папка:", L"Folder:"), 20, 224, 90);
    edit(p, 112, 221, 292, IDC_FOLDER);
    button(p, T(L"Обзор…", L"Browse…"), 410, 219, 86, IDC_FOLDER_BROWSE);
    make(p, L"BUTTON", T(L"Отдельная папка с именем шрифта", L"A folder named after the font"), BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP,
         112, 250, 384, 22, IDC_PLAIN);
    make(p, L"BUTTON", T(L"В мод: fonts/<язык>/<имя>", L"Into a mod: fonts/<language>/<name>"), BS_AUTORADIOBUTTON, 112, 274, 250, 22, IDC_MOD);
    dropdown(p, 368, 273, 128, IDC_LANG, CBS_DROPDOWN);
    label(p, T(L"Текстуры:", L"Textures:"), 20, 326, 90);
    checkbox(p, L"TGA", 112, 324, 60, IDC_TGA);
    checkbox(p, L"DDS", 184, 324, 60, IDC_DDS);
    dropdown(p, 252, 323, 244, IDC_DDSFMT);

    group(p, T(L"Размеры", L"Sizes"), 516, 4, 468, 92);
    checkbox(p, L"12", 528, 26, 46, IDC_S12);
    checkbox(p, L"24", 580, 26, 46, IDC_S24);
    checkbox(p, L"48", 632, 26, 46, IDC_S48);
    label(p, T(L"другие:", L"other:"), 692, 29, 70);
    edit(p, 766, 26, 204, IDC_OTHER);
    label(p, L"glyphScale:", 528, 64, 90);
    dropdown(p, 620, 60, 350, IDC_SCALE);

    group(p, T(L"Внешний вид и упаковка", L"Appearance and packing"), 516, 102, 468, 210);
    label(p, T(L"Жирность:", L"Bolding:"), 528, 128, 90);
    make(p, TRACKBAR_CLASSW, L"", TBS_AUTOTICKS | WS_TABSTOP, 620, 122, 286, 30, IDC_BOLD);
    edit(p, 914, 124, 56, IDC_BOLD_EDIT);
    label(p, T(L"Отступ от края:", L"Away from edge:"), 528, 162, 110);
    edit(p, 640, 159, 52, IDC_EDGE, ES_NUMBER);
    make(p, UPDOWN_CLASSW, L"", UDS_SETBUDDYINT | UDS_ARROWKEYS | UDS_NOTHOUSANDS | UDS_ALIGNRIGHT, 0, 0, 0, 0, 0);
    HWND edgeSpin = GetWindow(GetDlgItem(p, IDC_EDGE), GW_HWNDNEXT);
    SendMessageW(edgeSpin, UDM_SETBUDDY, (WPARAM)GetDlgItem(p, IDC_EDGE), 0);
    SendMessageW(edgeSpin, UDM_SETRANGE32, 0, 15);
    checkbox(p, T(L"Плотная упаковка (compact)", L"Compact packing"), 710, 160, 262, IDC_COMPACT);
    checkbox(p, T(L"Высокое разрешение (hirez, 512×512)", L"High resolution (hirez, 512×512)"), 528, 190, 440, IDC_HIREZ);
    label(p, L"xOffsetFix:", 528, 222, 90);
    dropdown(p, 620, 218, 350, IDC_XFIX);
    checkbox(p, T(L"Сдвиг как в старой версии", L"Offsets like the old tool"), 528, 250, 220, IDC_LEGACY);
    checkbox(p, T(L"Без предупреждений о сдвиге", L"No x offset warnings"), 754, 250, 224, IDC_NOWARN);
    label(p, T(L"Сглаживание:", L"Smoothing:"), 528, 282, 90);
    dropdown(p, 620, 278, 350, IDC_FIT);

    group(p, T(L"Дополнительно", L"Advanced"), 516, 318, 468, 122);
    label(p, T(L"Номер первой текстуры:", L"First texture number:"), 528, 344, 170);
    edit(p, 704, 341, 56, IDC_STARTNUM, ES_NUMBER);
    make(p, UPDOWN_CLASSW, L"", UDS_SETBUDDYINT | UDS_ARROWKEYS | UDS_NOTHOUSANDS | UDS_ALIGNRIGHT, 0, 0, 0, 0, 0);
    HWND startSpin = GetWindow(GetDlgItem(p, IDC_STARTNUM), GW_HWNDNEXT);
    SendMessageW(startSpin, UDM_SETBUDDY, (WPARAM)GetDlgItem(p, IDC_STARTNUM), 0);
    SendMessageW(startSpin, UDM_SETRANGE32, 0, 99);
    label(p, L"placeAt (DAT):", 528, 376, 100);
    edit(p, 630, 373, 224, IDC_PLACEAT, ES_READONLY);
    button(p, T(L"Обзор…", L"Browse…"), 858, 371, 82, IDC_PLACEAT_BROWSE);
    button(p, L"×", 944, 371, 28, IDC_PLACEAT_CLEAR);
    button(p, T(L"Взять имя и размер из DAT", L"Take name and size from DAT"), 630, 404, 224, IDC_PLACEAT_NAME);
}

void buildTablePage(HWND p) {
    label(p, T(L"Кодировка:", L"Code page:"), 10, 12, 80);
    dropdown(p, 92, 8, 330, IDC_CODEPAGE2);
    button(p, T(L"Загрузить map…", L"Load map…"), 430, 6, 130, IDC_MAP_LOAD);
    button(p, T(L"Сохранить map…", L"Save map…"), 566, 6, 130, IDC_MAP_SAVE);
    button(p, T(L"Сбросить правки", L"Reset changes"), 702, 6, 130, IDC_MAP_RESET);
    label(p, L"", 10, 40, 600, IDC_MAP_STATUS);
    make(p, kGridClass, L"", WS_TABSTOP, 10, 62, 700, 400, IDC_GRID);
    label(p, L"", 0, 0, 260, IDC_CELL_TITLE);
    label(p, T(L"Символ:", L"Character:"), 0, 0, 90, 1001);
    edit(p, 0, 0, 70, IDC_CELL_CHAR);
    label(p, L"Unicode: U+", 0, 0, 90, 1002);
    edit(p, 0, 0, 70, IDC_CELL_HEX, ES_UPPERCASE);
    button(p, T(L"Применить", L"Apply"), 0, 0, 230, IDC_CELL_APPLY);
    button(p, T(L"Убрать символ (Del)", L"Remove (Del)"), 0, 0, 230, IDC_CELL_REMOVE);
    button(p, T(L"Вернуть из кодировки", L"Restore from code page"), 0, 0, 230, IDC_CELL_REVERT);
    make(p, L"STATIC", L"", SS_NOPREFIX, 0, 0, 260, 54, IDC_CELL_INFO);
    make(p, L"STATIC",
         T(L"Цвета ячеек:\nбелый — есть в шрифте\nкрасный — нет в шрифте\nжёлтый — изменено вручную\nсерый — не используется",
           L"Cell colours:\nwhite — in the font\nred — missing in the font\nyellow — changed by hand\ngrey — unused"),
         SS_NOPREFIX, 0, 0, 250, 100, 1003);
}

void buildPreviewPage(HWND p) {
    label(p, T(L"Размер:", L"Size:"), 10, 12, 56);
    dropdown(p, 68, 8, 74, IDC_PV_SIZE);
    make(p, L"BUTTON", T(L"Текст", L"Text"), BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP, 154, 9, 70, 22, IDC_PV_TEXTMODE);
    make(p, L"BUTTON", T(L"Текстуры", L"Textures"), BS_AUTORADIOBUTTON, 226, 9, 90, 22, IDC_PV_TEXMODE);
    dropdown(p, 320, 8, 200, IDC_PV_PAGE);
    label(p, T(L"Масштаб:", L"Zoom:"), 532, 12, 66);
    dropdown(p, 600, 8, 54, IDC_PV_ZOOM);
    checkbox(p, T(L"Рамки", L"Boxes"), 666, 9, 70, IDC_PV_BOXES);
    label(p, T(L"Фон:", L"Back:"), 746, 12, 40);
    dropdown(p, 790, 8, 120, IDC_PV_BG);
    make(p, L"EDIT", L"", ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_WANTRETURN | WS_VSCROLL | WS_TABSTOP, 10, 38, 960, 58,
         IDC_PV_SAMPLE, WS_EX_CLIENTEDGE);
    make(p, kCanvasClass, L"", WS_HSCROLL | WS_VSCROLL, 10, 102, 960, 300, IDC_CANVAS, WS_EX_CLIENTEDGE);
    label(p, L"", 10, 410, 960, IDC_PV_INFO);
}

void addTooltips() {
    tip(IDC_FONT, T(L"TrueType или OpenType шрифт, из которого будут сделаны текстуры.", L"The TrueType or OpenType font to convert."));
    tip(IDC_NAME, T(L"-name: имя шрифта в игре и начало имён текстур. Латиницей, до 17 символов (16, если текстур больше 10). Пусто — имя семейства из шрифта.",
                    L"-name: font name in game and prefix of texture names. Up to 17 characters (16 with 10+ textures). Empty: the family name."));
    tip(IDC_CODEPAGE, T(L"Какие символы Unicode попадут в 256 мест шрифта (замена -unicodeMap). Для русского Doom 3 — Windows-1251, для The Dark Mod — «The Dark Mod: русский».",
                        L"Which Unicode characters fill the 256 slots (replaces -unicodeMap). Russian Doom 3: Windows-1251. The Dark Mod has its own entries."));
    tip(IDC_MOD, T(L"Укажите в поле «Папка» корень мода: DAT и TGA попадут в fonts/<язык>/<имя>, DDS — в dds/fonts/<язык>/<имя>.",
                   L"Set Folder to the mod root: DAT and TGA go to fonts/<language>/<name>, DDS to dds/fonts/<language>/<name>."));
    tip(IDC_DDSFMT, T(L"DXT3 — формат оригинальных шрифтов игры. DXT5 чуть плавнее передаёт края букв. RGBA — без потерь, но в 4 раза больше.",
                      L"DXT3: the format of the stock game fonts. DXT5 keeps letter edges a little smoother. RGBA: lossless, four times larger."));
    tip(IDC_OTHER, T(L"Дополнительные размеры через пробел или запятую. Игра использует 12, 24 и 48.",
                     L"Extra sizes separated by spaces or commas. The game uses 12, 24 and 48."));
    tip(IDC_SCALE, T(L"Масштаб в DAT-файле. Игра ожидает 48/размер. Оригинальная программа пишет «наибольший выбранный/размер» — это то же самое, если выбран 48.",
                     L"Scale stored in the DAT. The game expects 48/size. The old tool writes largest/size, which is the same when 48 is selected."));
    tip(IDC_BOLD, T(L"-bolding: утолщение (>0) или утоньшение (<0) контуров, в 1/64 пикселя.",
                    L"-bolding: embolden (>0) or thin (<0) the outlines, in 1/64 pixel."));
    tip(IDC_EDGE, T(L"-awayFromEdge: пустые пиксели сверху и слева текстуры, например под свечение шрифта Mason.",
                    L"-awayFromEdge: empty pixels at the top and left of each texture, e.g. for the glow of the Mason font."));
    tip(IDC_COMPACT, T(L"-compact: плотнее укладывать символы, текстур получается меньше (для 48pt примерно вдвое).",
                       L"-compact: pack glyphs tighter, giving fewer textures (about half for 48pt)."));
    tip(IDC_HIREZ, T(L"-hirez: текстуры 512×512 с вдвое более крупными символами; размеры на экране не меняются.",
                     L"-hirez: 512×512 textures with glyphs drawn at double size; on-screen metrics stay the same."));
    tip(IDC_XFIX, T(L"-xOffsetFix: как учитывать символы, выступающие левее начала. font — надёжнее всего.",
                    L"-xOffsetFix: how to handle glyphs that reach left of the origin. font is the safest."));
    tip(IDC_LEGACY, T(L"Считать сдвиг по первым 256 кодам Unicode, как старая программа. Нужно только для совместимости: кириллица может обрезаться.",
                      L"Measure the offset on code points 0–255 like the old tool. Only for compatibility: Cyrillic may get clipped."));
    tip(IDC_FIT, T(L"-lightHinting: «мягкое» точнее повторяет форму и ширину букв, но на мелких размерах чуть размытее. «Чёткое» подгоняет штрихи под пиксели.",
                   L"-lightHinting: “soft” follows the shapes and widths of the font more closely but is a little blurrier at small sizes. “Sharp” snaps strokes to pixels."));
    tip(IDC_STARTNUM, T(L"-startFileNumber: с какого номера называть текстуры. Нужно, чтобы дополнить существующий шрифт.",
                        L"-startFileNumber: number of the first texture, used to supplement an existing font."));
    tip(IDC_PLACEAT, T(L"-placeAt (экспериментально): взять положение символов из готового DAT. Только один размер; обычно вместе с hirez.",
                       L"-placeAt (experimental): take glyph positions from an existing DAT. One size only; usually with hirez."));
    editorTooltips();
}

void fillLists() {
    int n;
    const fc::CodePage* pages = fc::codePages(n);
    for (int i = 0; i < n; ++i) {
        add(IDC_CODEPAGE, T(pages[i].nameRu, pages[i].nameEn));
        add(IDC_CODEPAGE2, T(pages[i].nameRu, pages[i].nameEn));
        add(IDC_ED_CODEPAGE, T(pages[i].nameRu, pages[i].nameEn));
    }
    for (const wchar_t* l : {L"english", L"russian", L"polish", L"czech", L"hungarian", L"french", L"german", L"italian", L"spanish"})
        add(IDC_LANG, l);
    add(IDC_DDSFMT, T(L"DXT3 (как в игре)", L"DXT3 (as in the game)"));
    add(IDC_DDSFMT, T(L"DXT5 (сжатый)", L"DXT5 (compressed)"));
    add(IDC_DDSFMT, T(L"RGBA (без сжатия)", L"RGBA (uncompressed)"));
    add(IDC_SCALE, T(L"48 / размер (как ждёт игра)", L"48 / size (what the game expects)"));
    add(IDC_SCALE, T(L"наибольший / размер (как в оригинале)", L"largest / size (original tool)"));
    add(IDC_XFIX, T(L"font — сдвинуть весь шрифт (по умолчанию)", L"font — shift the whole font (default)"));
    add(IDC_XFIX, T(L"glyph — только проблемные символы", L"glyph — only the affected glyphs"));
    add(IDC_XFIX, T(L"none — не исправлять", L"none — no fix"));
    add(IDC_FIT, T(L"чёткое (рекомендуется)", L"sharp (recommended)"));
    add(IDC_FIT, T(L"мягкое", L"soft"));
    for (const wchar_t* z : {L"1×", L"2×", L"3×", L"4×"}) add(IDC_PV_ZOOM, z);
    add(IDC_PV_BG, T(L"тёмный", L"dark"));
    add(IDC_PV_BG, T(L"светлый", L"light"));
    add(IDC_PV_BG, T(L"клетки", L"checker"));
    SendMessageW(find(IDC_BOLD), TBM_SETRANGEMIN, FALSE, -128);
    SendMessageW(find(IDC_BOLD), TBM_SETRANGEMAX, FALSE, 256);
    SendMessageW(find(IDC_BOLD), TBM_SETTICFREQ, 64, 0);
    SendMessageW(find(IDC_NAME), EM_SETLIMITTEXT, 40, 0);
    SendMessageW(find(IDC_CELL_CHAR), EM_SETLIMITTEXT, 2, 0);
    SendMessageW(find(IDC_CELL_HEX), EM_SETLIMITTEXT, 6, 0);
    check(IDC_PV_TEXTMODE, !g_canvas.textures);
    check(IDC_PV_TEXMODE, g_canvas.textures);
    check(IDC_PV_BOXES, g_canvas.boxes);
    select(IDC_PV_ZOOM, g_canvas.zoom - 1);
    select(IDC_PV_BG, g_canvas.background);
    editorFillLists();
}

void layout() {
    RECT r;
    GetClientRect(g_main, &r);
    const int w = r.right, h = r.bottom, m = S(8);
    const int logH = S(96), bottom = logH + S(70);
    auto move = [](HWND c, int x, int y, int cw, int ch) { MoveWindow(c, x, y, cw, ch, TRUE); };

    move(g_tabs, m, m, w - 2 * m, h - bottom - m);
    RECT page = {0, 0, w - 2 * m, h - bottom - m};
    TabCtrl_AdjustRect(g_tabs, FALSE, &page);
    for (HWND p : g_page) move(p, m + page.left, m + page.top, page.right - page.left, page.bottom - page.top);
    const int pw = page.right - page.left, ph = page.bottom - page.top;

    int y = h - bottom + m;
    move(find(IDC_CMD), m, y, w - 3 * m - S(110), S(24));
    move(find(IDC_COPY), w - m - S(110), y - S(1), S(110), S(26));
    y += S(32);
    move(find(IDC_LOG), m, y, w - 3 * m - S(180), h - y - m);
    move(find(IDC_PREVIEW_BTN), w - m - S(180), y, S(180), S(34));
    move(find(IDC_CREATE), w - m - S(180), y + S(40), S(180), h - y - m - S(40));

    // character table: grid on the left, cell editor on the right
    const int side = S(270);
    const int gw = std::max(pw - side - S(26), S(300)), gh = std::max(ph - S(70), S(200));
    move(find(IDC_GRID), S(10), S(62), gw, gh);
    const int x = S(20) + gw;
    move(find(IDC_CELL_TITLE), x, S(62), side - S(10), S(18));
    HWND tp = g_page[1];
    move(GetDlgItem(tp, 1001), x, S(91), S(90), S(18));
    move(find(IDC_CELL_CHAR), x + S(96), S(88), S(70), S(24));
    move(GetDlgItem(tp, 1002), x, S(121), S(90), S(18));
    move(find(IDC_CELL_HEX), x + S(96), S(118), S(70), S(24));
    move(find(IDC_CELL_APPLY), x, S(150), S(230), S(26));
    move(find(IDC_CELL_REMOVE), x, S(180), S(230), S(26));
    move(find(IDC_CELL_REVERT), x, S(210), S(230), S(26));
    move(find(IDC_CELL_INFO), x, S(244), side - S(10), S(56));
    move(GetDlgItem(tp, 1003), x, S(304), side - S(10), S(130));

    move(find(IDC_PV_SAMPLE), S(10), S(38), pw - S(20), S(58));
    move(find(IDC_CANVAS), S(10), S(102), pw - S(20), std::max(ph - S(128), S(60)));
    move(find(IDC_PV_INFO), S(10), ph - S(22), pw - S(20), S(18));

    layoutEditorPage(pw, ph);

    // moved controls must be repainted as a whole, otherwise stale pieces remain after a resize
    RedrawWindow(g_main, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

void showTab(int index) {
    g_tab = index;
    TabCtrl_SetCurSel(g_tabs, index);
    for (int i = 0; i < kPages; ++i) ShowWindow(g_page[i], i == index ? SW_SHOW : SW_HIDE);
    if (index == 1) updateCell();
    if (index == 2 && g_dirty) generateNow(false);
    if (index == 3) editorShown();
}

LRESULT CALLBACK pageProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_COMMAND:
        case WM_HSCROLL:
        case WM_GRID_SELECT:
        case WM_CANVAS_HOVER:
        case WM_EDIT_SELECT: return SendMessageW(g_main, msg, wp, lp);
        case WM_CTLCOLORSTATIC:
        case WM_CTLCOLORBTN:
            SetBkMode((HDC)wp, TRANSPARENT);
            return (LRESULT)GetSysColorBrush(COLOR_BTNFACE);
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void buildMenu() {
    HMENU bar = CreateMenu(), file = CreatePopupMenu(), language = CreatePopupMenu(), help = CreatePopupMenu();
    AppendMenuW(file, MF_STRING, IDM_OPEN, T(L"Открыть настройки…", L"Open settings…"));
    AppendMenuW(file, MF_STRING, IDM_SAVE, T(L"Сохранить настройки…", L"Save settings…"));
    AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(file, MF_STRING, IDM_OPEN_DAT, T(L"Открыть DAT в редакторе…", L"Open a DAT in the editor…"));
    AppendMenuW(file, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(file, MF_STRING, IDM_EXIT, T(L"Выход", L"Exit"));
    for (int i = 0; i < fc::kLangCount; ++i)
        AppendMenuW(language, MF_STRING | (i == (int)fc::g_lang ? MF_CHECKED : 0), IDM_LANG0 + i, kLangNames[i]);
    AppendMenuW(help, MF_STRING, IDM_HELP, T(L"Как добавить шрифт в игру", L"How to add the font to the game"));
    AppendMenuW(help, MF_STRING, IDM_ABOUT, T(L"О программе", L"About"));
    AppendMenuW(bar, MF_POPUP, (UINT_PTR)file, T(L"Файл", L"File"));
    AppendMenuW(bar, MF_POPUP, (UINT_PTR)language, T(L"Язык / Language", L"Language"));
    AppendMenuW(bar, MF_POPUP, (UINT_PTR)help, T(L"Справка", L"Help"));
    HMENU old = GetMenu(g_main);
    SetMenu(g_main, bar);
    if (old) DestroyMenu(old);
}

// Creates (or re-creates, after a language change) every control.
void buildUi() {
    g_filling = true;
    while (HWND child = GetWindow(g_main, GW_CHILD)) DestroyWindow(child);
    if (g_tooltip) DestroyWindow(g_tooltip);
    for (HWND& p : g_page) p = nullptr;
    buildMenu();

    g_tooltip = CreateWindowExW(WS_EX_TOPMOST, TOOLTIPS_CLASSW, nullptr, WS_POPUP | TTS_ALWAYSTIP | TTS_NOPREFIX, 0, 0, 0, 0, g_main,
                                nullptr, g_instance, nullptr);
    SendMessageW(g_tooltip, TTM_SETMAXTIPWIDTH, 0, S(380));
    SendMessageW(g_tooltip, TTM_SETDELAYTIME, TTDT_AUTOPOP, 30000);

    g_tabs = make(g_main, WC_TABCONTROLW, L"", WS_TABSTOP | WS_CLIPSIBLINGS, 0, 0, 10, 10, IDC_TABS);
    const wchar_t* names[kPages] = {T(L"Шрифт и параметры", L"Font and options"), T(L"Таблица символов", L"Character table"),
                                    T(L"Предпросмотр", L"Preview"), T(L"Редактор DAT", L"DAT editor")};
    for (int i = 0; i < kPages; ++i) {
        TCITEMW item = {};
        item.mask = TCIF_TEXT;
        item.pszText = const_cast<wchar_t*>(names[i]);
        SendMessageW(g_tabs, TCM_INSERTITEMW, i, (LPARAM)&item);
    }
    for (int i = 0; i < kPages; ++i) {
        g_page[i] = CreateWindowExW(WS_EX_CONTROLPARENT, L"D3FontPage", L"", WS_CHILD, 0, 0, 10, 10, g_main, nullptr,
                                    g_instance, nullptr);
        SetWindowPos(g_page[i], HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
    }
    buildSettingsPage(g_page[0]);
    buildTablePage(g_page[1]);
    buildPreviewPage(g_page[2]);
    buildEditorPage(g_page[3]);

    make(g_main, L"EDIT", L"", ES_AUTOHSCROLL | ES_READONLY | WS_TABSTOP, 0, 0, 10, 10, IDC_CMD, WS_EX_CLIENTEDGE);
    make(g_main, L"BUTTON", T(L"Копировать", L"Copy"), WS_TABSTOP, 0, 0, 10, 10, IDC_COPY);
    make(g_main, L"EDIT", g_logText.c_str(), ES_MULTILINE | ES_READONLY | ES_AUTOVSCROLL | WS_VSCROLL, 0, 0, 10, 10, IDC_LOG,
         WS_EX_CLIENTEDGE);
    make(g_main, L"BUTTON", T(L"Предпросмотр", L"Preview"), WS_TABSTOP, 0, 0, 10, 10, IDC_PREVIEW_BTN);
    make(g_main, L"BUTTON", T(L"Создать шрифт", L"Create font"), WS_TABSTOP | BS_DEFPUSHBUTTON, 0, 0, 10, 10, IDC_CREATE);

    fillLists();
    addTooltips();
    fillControls();
    g_filling = false;
    layout();
    showTab(g_tab);
    updatePreviewLists();
    editorRefresh();
    updateInfo();
    updateCell();
}

// ---------------------------------------------------------------- events
void applyCell(int uni) {
    const int code = gridSelection(find(IDC_GRID));
    g_state.opt.map.uni[code] = uni;
    changed();
    updateCell();
}

void onCommand(int id, int event) {
    if (g_filling) return;
    if (editorCommand(id, event)) return;
    fc::Options& o = g_state.opt;
    fc::Output& out = g_state.out;
    const bool clicked = event == BN_CLICKED, edited = event == EN_CHANGE, picked = event == CBN_SELCHANGE;
    switch (id) {
        case IDC_FONT:
            if (edited) {
                o.fontPath = U(text(id));
                loadFontFile();
                changed();
            }
            break;
        case IDC_FONT_BROWSE: {
            std::wstring path = W(o.fontPath);
            if (path.empty()) path.clear();
            if (fileDialog(false, fileFilter(T(L"Шрифты (*.ttf;*.otf;*.ttc)", L"Fonts (*.ttf;*.otf;*.ttc)"), L"*.ttf;*.otf;*.ttc").c_str(),
                           L"ttf", path))
                openFont(path);
            break;
        }
        case IDC_NAME:
            if (edited) {
                o.name = U(text(id));
                changed();
            }
            break;
        case IDC_CODEPAGE:
        case IDC_CODEPAGE2:
        case IDC_ED_CODEPAGE:
            if (picked) {
                int n;
                const fc::CodePage* pages = fc::codePages(n);
                const int i = combo(id);
                if (i < 0 || i >= n) break;
                if (isCustomMap() && MessageBoxW(g_main,
                                                 T(L"Ручные изменения таблицы символов будут потеряны. Продолжить?",
                                                   L"Your manual changes to the character table will be lost. Continue?"),
                                                 L"D3 Font Studio", MB_YESNO | MB_ICONQUESTION) != IDYES) {
                    select(id, codePageIndex(g_state.codepage));
                    break;
                }
                useCodePage(pages[i].id);
                fillControls();
                changed();
                updateCell();
                if (g_tab == 3) editorShown();
            }
            break;
        case IDC_FOLDER:
            if (edited) {
                out.folder = U(text(id));
                updateInfo();
            }
            break;
        case IDC_FOLDER_BROWSE: {
            std::wstring path = W(out.folder);
            if (folderDialog(path)) {
                out.folder = U(path);
                setText(IDC_FOLDER, path);
                updateInfo();
            }
            break;
        }
        case IDC_PLAIN:
        case IDC_MOD:
            out.modLayout = checked(IDC_MOD);
            EnableWindow(find(IDC_LANG), out.modLayout);
            updateInfo();
            break;
        case IDC_LANG:
            if (picked) {
                wchar_t buf[64] = L"";
                const int i = combo(id);
                if (i >= 0 && SendMessageW(find(id), CB_GETLBTEXTLEN, i, 0) < 63) SendMessageW(find(id), CB_GETLBTEXT, i, (LPARAM)buf);
                out.language = U(buf);
            } else if (event == CBN_EDITCHANGE) {
                out.language = U(text(id));
            }
            updateInfo();
            break;
        case IDC_TGA:
        case IDC_DDS:
            out.tga = checked(IDC_TGA);
            out.dds = checked(IDC_DDS);
            EnableWindow(find(IDC_DDSFMT), out.dds);
            updateInfo();
            break;
        case IDC_DDSFMT:
            if (picked) {
                out.ddsFormat = (fc::DdsFormat)std::min(std::max(combo(id), 0), 2);
                updateInfo();
            }
            break;
        case IDC_S12:
        case IDC_S24:
        case IDC_S48:
            g_state.size12 = checked(IDC_S12);
            g_state.size24 = checked(IDC_S24);
            g_state.size48 = checked(IDC_S48);
            changed();
            break;
        case IDC_OTHER:
            if (edited) {
                g_state.otherSizes = text(id);
                changed();
            }
            break;
        case IDC_SCALE:
            if (picked) {
                o.engineScale = combo(id) == 0;
                changed();
            }
            break;
        case IDC_BOLD_EDIT:
            if (edited) {
                o.bolding = number(text(id), -128, 256);
                SendMessageW(find(IDC_BOLD), TBM_SETPOS, TRUE, o.bolding);
                changed();
            } else if (event == EN_KILLFOCUS) {
                setText(id, std::to_wstring(o.bolding));
            }
            break;
        case IDC_EDGE:
            if (edited) {
                o.awayFromEdge = number(text(id), 0, 15);
                changed();
            } else if (event == EN_KILLFOCUS) {
                setText(id, std::to_wstring(o.awayFromEdge));
            }
            break;
        case IDC_STARTNUM:
            if (edited) {
                o.startFileNumber = number(text(id), 0, 99);
                changed();
            } else if (event == EN_KILLFOCUS) {
                setText(id, std::to_wstring(o.startFileNumber));
            }
            break;
        case IDC_COMPACT:
        case IDC_HIREZ:
        case IDC_LEGACY:
        case IDC_NOWARN:
            o.compact = checked(IDC_COMPACT);
            o.hirez = checked(IDC_HIREZ);
            o.legacyPadding = checked(IDC_LEGACY);
            o.noXOffsetWarnings = checked(IDC_NOWARN);
            changed();
            break;
        case IDC_XFIX:
            if (picked) {
                o.xfix = combo(id) == 0 ? fc::XFix::Font : combo(id) == 1 ? fc::XFix::Glyph : fc::XFix::None;
                changed();
            }
            break;
        case IDC_FIT:
            if (picked) {
                o.lightHinting = combo(id) == 1;
                changed();
            }
            break;
        case IDC_PLACEAT_BROWSE: {
            std::wstring path = W(o.placeAtPath);
            if (fileDialog(false, L"DAT (*.dat)\0*.dat\0", L"dat", path)) usePlaceAt(path);
            break;
        }
        case IDC_PLACEAT_CLEAR: usePlaceAt(L""); break;
        case IDC_PLACEAT_NAME: nameFromDat(); break;

        case IDC_MAP_LOAD: {
            std::wstring path;
            if (fileDialog(false, fileFilter(T(L"Таблицы (*.map;*.txt)", L"Maps (*.map;*.txt)"), L"*.map;*.txt").c_str(),
                           L"map", path))
                loadMapFile(path);
            break;
        }
        case IDC_MAP_SAVE: {
            std::wstring path = L"custom.map";
            if (fileDialog(true, fileFilter(T(L"Таблицы (*.map;*.txt)", L"Maps (*.map;*.txt)"), L"*.map;*.txt", false).c_str(), L"map", path)) {
                if (o.map.saveFile(U(path))) logLine(fc::Level::Info, fc::tr("Таблица сохранена: ", "Map saved: ") + U(path));
                else message(T(L"Не удалось сохранить файл.", L"Could not save the file."), MB_ICONERROR);
            }
            break;
        }
        case IDC_MAP_RESET:
            useCodePage(g_state.codepage);
            changed();
            updateCell();
            break;
        case IDC_CELL_CHAR:
            if (edited) {
                const std::wstring s = text(id);
                if (!s.empty()) {
                    int uni = s[0];
                    if (s.size() > 1 && s[0] >= 0xD800 && s[0] < 0xDC00) uni = 0x10000 + ((s[0] - 0xD800) << 10) + (s[1] - 0xDC00);
                    setText(IDC_CELL_HEX, hexText(uni));
                }
            }
            break;
        case IDC_CELL_HEX:
            if (edited) {
                const std::wstring s = text(id);
                wchar_t* end;
                const long u = wcstol(s.c_str(), &end, 16);
                if (!s.empty() && !*end && u >= 0 && u <= 0x10FFFF) setText(IDC_CELL_CHAR, charText((int)u));
            }
            break;
        case IDC_CELL_APPLY: {
            const std::wstring s = text(IDC_CELL_HEX);
            wchar_t* end;
            const long u = wcstol(s.c_str(), &end, 16);
            if (s.empty()) applyCell(-1);
            else if (*end || u < 0 || u > 0x10FFFF || (u >= 0xD800 && u < 0xE000))
                message(T(L"Введите код Unicode в шестнадцатеричном виде, например 0410.", L"Enter a hexadecimal Unicode value, e.g. 0410."),
                        MB_ICONWARNING);
            else applyCell((int)u);
            break;
        }
        case IDC_CELL_REMOVE: applyCell(-1); break;
        case IDC_CELL_REVERT:
            if (const fc::CodePage* base = fc::findCodePage(g_state.codepage)) applyCell(base->table[gridSelection(find(IDC_GRID))]);
            break;

        case IDC_PV_SIZE:
            if (picked) {
                g_canvas.sizeIndex = combo(id);
                updatePreviewLists();
            }
            break;
        case IDC_PV_PAGE:
            if (picked) {
                g_canvas.page = combo(id);
                canvasRefresh(find(IDC_CANVAS));
            }
            break;
        case IDC_PV_TEXTMODE:
        case IDC_PV_TEXMODE:
            g_canvas.textures = checked(IDC_PV_TEXMODE);
            EnableWindow(find(IDC_PV_PAGE), g_canvas.textures);
            canvasRefresh(find(IDC_CANVAS));
            break;
        case IDC_PV_ZOOM:
        case IDC_PV_BG:
            if (picked) {
                g_canvas.zoom = combo(IDC_PV_ZOOM) + 1;
                g_canvas.background = combo(IDC_PV_BG);
                canvasRefresh(find(IDC_CANVAS));
            }
            break;
        case IDC_PV_BOXES:
            g_canvas.boxes = checked(id);
            canvasRefresh(find(IDC_CANVAS));
            break;
        case IDC_PV_SAMPLE:
        case IDC_ED_SAMPLE:  // the same text on both pages
            if (edited) {
                g_state.sample = text(id);
                setText(id == IDC_PV_SAMPLE ? (int)IDC_ED_SAMPLE : (int)IDC_PV_SAMPLE, g_state.sample);
                canvasRefresh(find(IDC_CANVAS));
                canvasRefresh(find(IDC_ED_CANVAS));
            }
            break;

        case IDC_PREVIEW_BTN:
            if (clicked) {
                g_logText.clear();
                g_dirty = true;
                if (generateNow(true)) showTab(2);
            }
            break;
        case IDC_CREATE:
            if (clicked) createFont();
            break;
        case IDC_COPY: {
            const std::wstring s = commandLine();
            if (OpenClipboard(g_main)) {
                EmptyClipboard();
                if (HGLOBAL mem = GlobalAlloc(GMEM_MOVEABLE, (s.size() + 1) * sizeof(wchar_t))) {
                    memcpy(GlobalLock(mem), s.c_str(), (s.size() + 1) * sizeof(wchar_t));
                    GlobalUnlock(mem);
                    if (!SetClipboardData(CF_UNICODETEXT, mem)) GlobalFree(mem);
                }
                CloseClipboard();
            }
            if (isCustomMap())
                logLine(fc::Level::Info, fc::tr("Команда ссылается на файл таблицы, он будет сохранён при создании шрифта.",
                                                "The command refers to a map file that is saved when the font is created."));
            break;
        }

        case IDM_OPEN: {
            std::wstring path;
            if (fileDialog(false, L"D3 Font Studio (*.d3font)\0*.d3font\0", L"d3font", path)) {
                if (!loadSettings(U(path))) {
                    message(T(L"Это не файл настроек D3 Font Studio.", L"This is not a D3 Font Studio settings file."), MB_ICONERROR);
                    break;
                }
                loadFontFile();
                g_dirty = true;
                g_preview = fc::Result();
                g_base.clear();
                buildUi();
            }
            break;
        }
        case IDM_SAVE: {
            std::wstring path = W(title().empty() ? "font" : title()) + L".d3font";
            if (fileDialog(true, L"D3 Font Studio (*.d3font)\0*.d3font\0", L"d3font", path) && !saveSettings(U(path)))
                message(T(L"Не удалось сохранить файл.", L"Could not save the file."), MB_ICONERROR);
            break;
        }
        case IDM_OPEN_DAT: {
            std::wstring path;
            if (fileDialog(false, fileFilter(L"fontImage_*.dat", L"*.dat").c_str(), L"dat", path) && editorOpen(path)) showTab(3);
            break;
        }
        case IDM_EXIT: SendMessageW(g_main, WM_CLOSE, 0, 0); break;
        case IDM_LANG0:
        case IDM_LANG0 + 1:
        case IDM_LANG0 + 2:
        case IDM_LANG0 + 3:
        case IDM_LANG0 + 4:
        case IDM_LANG0 + 5:
        case IDM_LANG0 + 6:
        case IDM_LANG0 + 7:
        case IDM_LANG0 + 8: {
            const bool defaultText = isDefaultSample(g_state.sample);
            fc::g_lang = (fc::Lang)(id - IDM_LANG0);
            g_langChosen = true;
            if (defaultText) g_state.sample = defaultSample(g_state.codepage);
            g_logText.clear();
            buildUi();
            break;
        }
        case IDM_HELP:
            message(T(L"1. Выберите шрифт, кодировку и нажмите «Предпросмотр».\n"
                      L"2. Включите «В мод» и укажите корень мода (для The Dark Mod — папку своей миссии).\n"
                      L"3. Язык — папка, которую читает игра при этом языке (russian, english…).\n"
                      L"4. Чтобы заменить существующий шрифт, задайте в «Имя в игре» имя его папки (например stone, carleton, mason).\n"
                      L"5. Нажмите «Создать шрифт», при необходимости упакуйте папки fonts и dds в .pk4 (это обычный zip).\n\n"
                      L"Проверяйте результат в игре: предпросмотр повторяет раскладку движка, но не все его эффекты.",
                      L"1. Choose a font and a code page, then press Preview.\n"
                      L"2. Select “Into a mod” and set the folder to the mod root (for The Dark Mod, your mission folder).\n"
                      L"3. The language is the folder the game reads in that language (russian, english…).\n"
                      L"4. To replace an existing font, use its folder name (stone, carleton, mason…) as the name in game.\n"
                      L"5. Press Create font; if needed pack the fonts and dds folders into a .pk4 (a plain zip).\n\n"
                      L"Check the result in game: the preview follows the engine layout but not all of its effects."));
            break;
        case IDM_ABOUT:
            message(L"D3 Font Studio 1.3\n\n"
                    L"ExportFontToDoom3 © Grant Davies, 2005\n"
                    L"ExportUnicodeFontToDoom3 v1.2 — Geep, The Dark Mod, 2025–2026\n"
                    L"License: GNU General Public License v3 or later (GPL-3.0-or-later); see LICENSE.\n\n"
                    L"Portions of this software are copyright © 2026 The FreeType Project (www.freetype.org). All rights reserved.");
            break;
    }
}

LRESULT CALLBACK mainProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_COMMAND: onCommand(LOWORD(wp), HIWORD(wp)); return 0;
        case WM_HSCROLL:
            if ((HWND)lp == find(IDC_BOLD)) {
                g_state.opt.bolding = (int)SendMessageW((HWND)lp, TBM_GETPOS, 0, 0);
                setText(IDC_BOLD_EDIT, std::to_wstring(g_state.opt.bolding));
                changed();
            }
            return 0;
        case WM_NOTIFY:
            if (((NMHDR*)lp)->idFrom == IDC_TABS && ((NMHDR*)lp)->code == (UINT)TCN_SELCHANGE) showTab(TabCtrl_GetCurSel(g_tabs));
            return 0;
        case WM_GRID_SELECT:
            if (lp == 1) applyCell(-1);
            else updateCell();
            return 0;
        case WM_CANVAS_HOVER: {
            const int code = (int)wp;
            if (code < 0 || g_preview.sizes.empty()) return 0;
            const fc::SizeResult& s = g_preview.sizes[std::max(0, std::min(g_canvas.sizeIndex, (int)g_preview.sizes.size() - 1))];
            const fc::GlyphDesc& g = s.glyphs[code];
            wchar_t buf[256];
            const int uni = g_state.opt.map.uni[code];
            const std::wstring what =
                uni < 0 ? T(L"— (не используется)", L"— (unused)") : L"U+" + hexText(uni) + L"  " + quoted(charText(uni));
            swprintf(buf, 256, L"0x%02X  %ls   %d×%d   top %d   xSkip %d   %ls", code, what.c_str(), g.imageWidth, g.imageHeight,
                     g.top, g.xSkip, W(g.shader).c_str());
            setText(IDC_PV_INFO, buf);
            return 0;
        }
        case WM_EDIT_SELECT: editorRefresh(); return 0;
        case WM_CLOSE:
            if (editorMayDiscard()) DestroyWindow(hwnd);
            return 0;
        case WM_SIZE:
            if (g_tabs && wp != SIZE_MINIMIZED) layout();
            return 0;
        case WM_GETMINMAXINFO: {
            RECT r = {0, 0, S(1008), S(650)};
            AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, TRUE);
            ((MINMAXINFO*)lp)->ptMinTrackSize = {r.right - r.left, r.bottom - r.top};
            return 0;
        }
        case WM_DROPFILES: {
            wchar_t path[2048];
            if (DragQueryFileW((HDROP)wp, 0, path, 2048)) openAny(path);
            DragFinish((HDROP)wp);
            return 0;
        }
        case WM_DESTROY:
            saveSettings(autoSettingsPath());
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

}  // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    g_instance = instance;
    CoInitialize(nullptr);
    INITCOMMONCONTROLSEX icc = {sizeof icc, ICC_STANDARD_CLASSES | ICC_TAB_CLASSES | ICC_BAR_CLASSES | ICC_UPDOWN_CLASS};
    InitCommonControlsEx(&icc);
    HDC screen = GetDC(nullptr);
    g_dpi = GetDeviceCaps(screen, LOGPIXELSX);
    ReleaseDC(nullptr, screen);
    NONCLIENTMETRICSW metrics = {};
    metrics.cbSize = sizeof metrics;
    SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof metrics, &metrics, 0);
    g_uiFont = CreateFontIndirectW(&metrics.lfMessageFont);

    // defaults, then the previous session
    // The interface starts in English; only the code page follows the language of Windows.
    fc::g_lang = fc::Lang::En;
    switch (PRIMARYLANGID(GetUserDefaultUILanguage())) {
        case LANG_RUSSIAN: g_state.codepage = "cp1251"; break;
        case LANG_POLISH:
        case LANG_CZECH:
        case LANG_HUNGARIAN: g_state.codepage = "cp1250"; break;
        default: g_state.codepage = "cp1252";
    }
    g_state.opt.map.set(*fc::findCodePage(g_state.codepage));
    g_state.opt.engineScale = true;
    g_state.opt.compact = false;
    g_state.out.folder = U(specialFolder(CSIDL_PERSONAL) + L"\\D3Fonts");
    g_state.sample = defaultSample(g_state.codepage);
    loadSettings(autoSettingsPath(), true);
    if (isDefaultSample(g_state.sample)) g_state.sample = defaultSample(g_state.codepage);
    loadFontFile();

    registerViews();
    WNDCLASSW wc = {};
    wc.hInstance = instance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.hIcon = LoadIcon(nullptr, IDI_APPLICATION);
    wc.hbrBackground = (HBRUSH)(COLOR_BTNFACE + 1);
    wc.lpfnWndProc = pageProc;
    wc.lpszClassName = L"D3FontPage";
    RegisterClassW(&wc);
    wc.lpfnWndProc = mainProc;
    wc.lpszClassName = L"D3FontStudio";
    RegisterClassW(&wc);

    RECT r = {0, 0, S(1060), S(690)};
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, TRUE);
    g_main = CreateWindowExW(WS_EX_ACCEPTFILES, L"D3FontStudio", L"D3 Font Studio", WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, CW_USEDEFAULT,
                             CW_USEDEFAULT, r.right - r.left, r.bottom - r.top, nullptr, nullptr, instance, nullptr);
    buildUi();

    // A file given on the command line (e.g. dropped on the program icon).
    int argc = 0;
    if (wchar_t** argv = CommandLineToArgvW(GetCommandLineW(), &argc)) {
        if (argc > 1) openAny(argv[1]);
        LocalFree(argv);
    }

    ShowWindow(g_main, show);
    UpdateWindow(g_main);
    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        // Enter in the cell editor applies the value.
        if (msg.message == WM_KEYDOWN && msg.wParam == VK_RETURN &&
            (msg.hwnd == find(IDC_CELL_CHAR) || msg.hwnd == find(IDC_CELL_HEX))) {
            onCommand(IDC_CELL_APPLY, BN_CLICKED);
            continue;
        }
        wchar_t cls[32] = L"";
        GetClassNameW(msg.hwnd, cls, 32);
        const bool wantsReturn = msg.message == WM_KEYDOWN && msg.wParam == VK_RETURN && (msg.hwnd == find(IDC_PV_SAMPLE) || msg.hwnd == find(IDC_ED_SAMPLE));
        if (!wantsReturn && msg.message == WM_KEYDOWN && msg.wParam == VK_TAB && IsDialogMessageW(g_main, &msg)) continue;
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    CoUninitialize();
    return 0;
}
