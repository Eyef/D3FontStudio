// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026-2027 D3 Font Studio authors
//
// This file is part of D3 Font Studio, free software under the GNU General
// Public License, version 3 or any later version. See LICENSE for details.

// The DAT editor page. It edits one of two things:
//  - the font of the project: the corrections are kept in the settings and applied at every export;
//  - existing fontImage_*.dat files: the corrections are written into them.
#include <algorithm>
#include <cmath>
#include <cwctype>

#include "app.h"

using namespace ui;

namespace {

struct FileFont {
    fc::DatFont dat;
    fc::SizeTweak tweak;
    std::vector<uint8_t> saved;  // what is on disk now
};

bool s_fileMode = false;
std::vector<FileFont> s_files;
bool s_allSizes = true;
int s_index = -1;      // selected size; -1: the largest one, where a pixel is the finest step
bool s_filling = false;

HWND s_page;

// ---------------------------------------------------------------- what is being edited
int targetCount() {
    return s_fileMode ? (int)s_files.size() : (int)std::min(g_base.size(), g_preview.sizes.size());
}
int pointSize(int i) { return s_fileMode ? s_files[i].dat.size : g_preview.sizes[i].size; }
const fc::GlyphDesc (&baseGlyphs(int i))[256] { return s_fileMode ? s_files[i].dat.glyphs : g_base[i].glyphs; }
float baseScale(int i) { return s_fileMode ? s_files[i].dat.glyphScale : g_base[i].scale; }

fc::SizeTweak& tweakOf(int i) { return s_fileMode ? s_files[i].tweak : g_state.tweaks[pointSize(i)]; }
const fc::SizeTweak& currentTweak(int i) {
    static const fc::SizeTweak none;
    if (s_fileMode) return s_files[i].tweak;
    const auto t = g_state.tweaks.find(pointSize(i));
    return t == g_state.tweaks.end() ? none : t->second;
}

// Exported fonts keep corrections by character, opened files by byte code.
void keysOf(int (&keys)[256]) {
    if (s_fileMode)
        for (int i = 0; i < 256; ++i) keys[i] = i;
    else fc::tweakKeys(g_state.opt.map, keys);
}

void resultOf(int i, fc::GlyphDesc (&out)[256], float& scale) {
    int keys[256];
    keysOf(keys);
    fc::applyTweak(currentTweak(i), keys, baseGlyphs(i), baseScale(i), out, scale);
}

// An opened file with its corrections.
std::vector<uint8_t> patched(const FileFont& f) {
    int keys[256];
    for (int i = 0; i < 256; ++i) keys[i] = i;
    fc::GlyphDesc glyphs[256];
    float scale;
    fc::applyTweak(f.tweak, keys, f.dat.glyphs, f.dat.glyphScale, glyphs, scale);
    return fc::patchDat(f.dat, glyphs, scale);
}

bool unsaved() {
    for (const FileFont& f : s_files)
        if (patched(f) != f.saved) return true;
    return false;
}

// ---------------------------------------------------------------- filling the page
std::wstring number(int v) { return std::to_wstring(v); }

void put(int id, const std::wstring& s, int keep) {
    if (id != keep) setText(id, s);
}

void fillEditView() {
    g_edit.pages = nullptr;
    g_edit.base = nullptr;
    const int n = targetCount();
    if (n) s_index = s_index < 0 ? n - 1 : std::min(s_index, n - 1);
    if (!n) {
        g_edit.empty = s_fileMode ? T(L"Нажмите «Открыть DAT…» и выберите файл fontImage_12.dat, fontImage_24.dat или fontImage_48.dat. Остальные размеры и текстуры (TGA или DDS) из той же папки загрузятся сами. Файл можно просто перетащить в окно.",
                                      L"Press “Open DAT…” and choose fontImage_12.dat, fontImage_24.dat or fontImage_48.dat. The other sizes and the textures (TGA or DDS) from the same folder are loaded with it. You can also drop the file on the window.")
                                  : T(L"Выберите шрифт на первой вкладке. Здесь появятся его символы, а правки будут запоминаться в проекте.",
                                      L"Choose a font on the first tab. Its characters appear here, and the corrections are kept in the project.");
        return;
    }
    g_edit.pages = s_fileMode ? &s_files[s_index].dat.pages : &g_preview.sizes[s_index].pages;
    g_edit.size = pointSize(s_index);
    g_edit.base = &baseGlyphs(s_index)[0];
    float scale;
    resultOf(s_index, g_edit.glyphs, scale);
    g_edit.scale = currentTweak(s_index).scale / 100.0f;
    int keys[256];
    keysOf(keys);
    // yellow cells: characters with corrections of their own
    for (int i = 0; i < 256; ++i) g_edit.corrected[i] = currentTweak(s_index).chars.count(keys[i]) != 0;
}

std::wstring describe(int code) {
    wchar_t buf[64];
    swprintf(buf, 64, L"0x%02X (%d)", code, code);
    std::wstring s = buf;
    const int uni = g_state.opt.map.uni[code];
    if (uni >= 0) {
        s += L"  U+" + hexText(uni);
        const std::wstring c = charText(uni);
        if (!c.empty()) s += L"  \"" + c + L"\"";
    }
    return s;
}

// The selected glyph whose numbers are shown; -1 if nothing is selected.
int shownGlyph() {
    if (g_selection.on[g_selection.primary]) return g_selection.primary;
    for (int i = 0; i < 256; ++i)
        if (g_selection.on[i]) return i;
    return -1;
}

void fillStatus() {
    std::wstring s;
    if (!s_fileMode) {
        s = T(L"Правки запоминаются в проекте и попадают в шрифт при «Создать шрифт».",
              L"The corrections are kept in the project and go into the font when you press “Create font”.");
    } else if (targetCount()) {
        const FileFont& f = s_files[s_index];
        s = fc::widen(fc::nativePath(f.dat.path));
        if (patched(f) != f.saved) s = L"* " + s;
        if (!f.dat.missing.empty())
            s = T(L"Не найдены текстуры: ", L"Textures not found: ") + fc::widen(f.dat.missing[0]) +
                (f.dat.missing.size() > 1 ? L" (+" + number((int)f.dat.missing.size() - 1) + L")" : L"") + L".   " + s;
    }
    setText(IDC_ED_STATUS, s);
}
}  // namespace

void editorRefresh(int keep) {
    if (!s_page) return;
    s_filling = true;
    fillEditView();
    const int n = targetCount();

    SendMessageW(find(IDC_ED_SIZE), CB_RESETCONTENT, 0, 0);
    for (int i = 0; i < n; ++i) add(IDC_ED_SIZE, (number(pointSize(i)) + L" pt").c_str());
    select(IDC_ED_SIZE, s_index);
    check(IDC_ED_PROJECT, !s_fileMode);
    check(IDC_ED_FILE, s_fileMode);
    check(IDC_ED_ALLSIZES, s_allSizes);

    const fc::SizeTweak t = n ? currentTweak(s_index) : fc::SizeTweak();
    put(IDC_ED_SHIFT, number(t.shift), keep);
    put(IDC_ED_SPACING, number(t.spacing), keep);
    put(IDC_ED_LINE, n ? number(fc::lineHeight(g_edit.glyphs)) : L"", keep);
    put(IDC_ED_SCALE, number(t.scale), keep);

    const int code = shownGlyph(), selected = g_selection.count();
    setText(IDC_ED_SELTITLE, T(L"Выбрано символов: ", L"Selected characters: ") + number(selected));
    fc::CharTweak c;
    std::wstring info;
    if (n && code >= 0) {
        int keys[256];
        keysOf(keys);
        const auto found = t.chars.find(keys[code]);
        if (found != t.chars.end()) c = found->second;
        const fc::GlyphDesc &g = g_edit.glyphs[code], &b = g_edit.base[code];
        auto value = [](int now, int was) {
            return now == was ? number(now) : number(was) + L" -> " + number(now);
        };
        info = describe(code) + L"\ntop " + value(g.top, b.top) + L"    xSkip " + value(g.xSkip, b.xSkip) + L"\n" +
               T(L"картинка ", L"image ") + number(g.imageWidth) + L"×" + number(g.imageHeight);
    }
    setText(IDC_ED_CINFO, info);
    put(IDC_ED_CSHIFT, number(c.shift), keep);
    put(IDC_ED_CSPACING, number(c.spacing), keep);

    auto enable = [](int id, bool on) {
        HWND h = find(id);
        EnableWindow(h, on);
        wchar_t cls[32] = L"";
        if (HWND up = GetWindow(h, GW_HWNDNEXT))
            if (GetClassNameW(up, cls, 32) && !lstrcmpiW(cls, UPDOWN_CLASSW)) EnableWindow(up, on);
    };
    for (int id : {IDC_ED_SHIFT, IDC_ED_SPACING, IDC_ED_LINE, IDC_ED_SCALE, IDC_ED_SELALL, IDC_ED_RESETALL, IDC_ED_SIZE})
        enable(id, n > 0);
    for (int id : {IDC_ED_CSHIFT, IDC_ED_CSPACING, IDC_ED_RESETSEL}) enable(id, n > 0 && selected > 0);
    EnableWindow(find(IDC_ED_OPEN), s_fileMode);
    EnableWindow(find(IDC_ED_SAVE), s_fileMode && n > 0 && unsaved());
    fillStatus();
    InvalidateRect(find(IDC_ED_GRID), nullptr, FALSE);
    InvalidateRect(find(IDC_ED_CANVAS), nullptr, FALSE);
    s_filling = false;
}

namespace {

// ---------------------------------------------------------------- changing values
void changedValues(int keep) {
    if (!s_fileMode) applyProjectTweaks();
    editorRefresh(keep);
}

// A value in pixels of one size, converted to the pixels of another one.
int scaled(int value, int from, int to) { return (int)std::lround((double)value * to / from); }

std::vector<int> affected() {
    std::vector<int> v;
    for (int i = 0; i < targetCount(); ++i)
        if (s_allSizes || i == s_index) v.push_back(i);
    return v;
}

void dropIfEmpty() {
    for (auto it = g_state.tweaks.begin(); it != g_state.tweaks.end();)
        it = it->second.empty() ? g_state.tweaks.erase(it) : std::next(it);
}

void setWhole(int id, int value) {
    const int from = pointSize(s_index);
    if (id == IDC_ED_LINE) value -= fc::lineHeight(baseGlyphs(s_index));
    for (int i : affected()) {
        fc::SizeTweak& t = tweakOf(i);
        if (id == IDC_ED_SHIFT) t.shift = scaled(value, from, pointSize(i));
        else if (id == IDC_ED_SPACING) t.spacing = scaled(value, from, pointSize(i));
        else if (id == IDC_ED_LINE) t.line = scaled(value, from, pointSize(i));
        else t.scale = value;  // relative, so the same for every size
    }
    if (!s_fileMode) dropIfEmpty();
}

void setSelected(int id, int value) {
    int keys[256];
    keysOf(keys);
    const int from = pointSize(s_index);
    for (int i : affected()) {
        fc::SizeTweak& t = tweakOf(i);
        for (int code = 0; code < 256; ++code) {
            if (!g_selection.on[code]) continue;
            fc::CharTweak& c = t.chars[keys[code]];
            (id == IDC_ED_CSHIFT ? c.shift : c.spacing) = scaled(value, from, pointSize(i));
            if (c.empty()) t.chars.erase(keys[code]);
        }
    }
    if (!s_fileMode) dropIfEmpty();
}

bool parse(int id, int lo, int hi, int& value) {
    const std::wstring s = text(id);
    wchar_t* end;
    const long v = wcstol(s.c_str(), &end, 10);
    if (end == s.c_str() || *end) return false;
    value = (int)std::min<long>(std::max<long>(v, lo), hi);
    return v >= lo && v <= hi;
}

void fieldEdited(int id) {
    if (!targetCount()) return;
    int value = 0;
    const int lo = id == IDC_ED_SCALE ? 10 : id == IDC_ED_LINE ? 0 : -200;
    const int hi = id == IDC_ED_SCALE ? 1000 : id == IDC_ED_LINE ? 1000 : 200;
    if (!parse(id, lo, hi, value)) return;  // still being typed
    if (id == IDC_ED_CSHIFT || id == IDC_ED_CSPACING) setSelected(id, value);
    else setWhole(id, value);
    changedValues(id);
}

bool saveFiles() {
    for (FileFont& f : s_files) {
        const std::vector<uint8_t> data = patched(f);
        if (data == f.saved) continue;
        if (!fc::saveDatFile(f.dat.path, data)) {
            const std::string what = fc::tr("Не удалось записать файл: ", "Cannot write file: ") + fc::nativePath(f.dat.path);
            logLine(fc::Level::Error, what);
            message(fc::widen(what), MB_ICONERROR);
            return false;
        }
        f.saved = data;
        logLine(fc::Level::Info, fc::tr("Записан ", "Wrote ") + fc::nativePath(f.dat.path) +
                                     fc::tr("  (исходный файл — в .bak)", "  (the original is kept as .bak)"));
    }
    return true;
}

void setMode(bool file) {
    s_fileMode = file;
    if (!file && g_dirty) generateNow(false);
    editorRefresh();
}

}  // namespace

bool editorMayDiscard() {
    if (s_files.empty() || !unsaved()) return true;
    const int answer = MessageBoxW(GetAncestor(s_page, GA_ROOT),
                                   T(L"Сохранить изменения в DAT-файлах?", L"Save the changes to the DAT files?"), L"D3 Font Studio",
                                   MB_YESNOCANCEL | MB_ICONQUESTION);
    return answer == IDNO || (answer == IDYES && saveFiles());
}

bool editorOpen(const std::wstring& path) {
    if (!editorMayDiscard()) return false;
    const std::string chosen = fc::narrow(path);
    FileFont first;
    if (!fc::loadDatFont(chosen, first.dat)) {
        message(T(L"Это не файл fontImage_*.dat (он должен занимать ровно 20548 байт).",
                  L"This is not a fontImage_*.dat file (it must be exactly 20548 bytes long)."),
                MB_ICONERROR);
        return false;
    }
    first.saved = first.dat.raw;

    // the other sizes of the same font lie next to it
    std::vector<FileFont> files;
    const size_t slash = chosen.find_last_of("/\\");
    const std::string folder = slash == std::string::npos ? std::string(".") : chosen.substr(0, slash);
    std::wstring name = fc::widen(chosen.substr(slash == std::string::npos ? 0 : slash + 1));
    for (wchar_t& c : name) c = towlower(c);
    if (name.compare(0, 10, L"fontimage_") == 0)
        for (int size : {12, 24, 48}) {
            if (size == first.dat.size) continue;
            FileFont other;
            if (!fc::loadDatFont(fc::joinPath(folder, "fontImage_" + std::to_string(size) + ".dat"), other.dat)) continue;
            other.saved = other.dat.raw;
            files.push_back(std::move(other));
        }
    const int size = first.dat.size;
    files.push_back(std::move(first));
    std::sort(files.begin(), files.end(), [](const FileFont& a, const FileFont& b) { return a.dat.size < b.dat.size; });
    s_files = std::move(files);
    for (size_t i = 0; i < s_files.size(); ++i) {
        if (s_files[i].dat.size == size) s_index = (int)i;
        const fc::DatFont& d = s_files[i].dat;
        logLine(fc::Level::Info, fc::tr("Открыт ", "Opened ") + fc::nativePath(d.path));
        if (!d.missing.empty())
            logLine(fc::Level::Warning, fc::tr("Не найдены текстуры: ", "Textures not found: ") + d.missing[0] + " (" +
                                            std::to_string(d.missing.size()) + ")");
    }
    std::fill(std::begin(g_selection.on), std::end(g_selection.on), false);
    g_selection.on[g_selection.primary] = true;
    s_fileMode = true;
    editorRefresh();
    return true;
}

void editorShown() {
    if (!s_fileMode && g_dirty) generateNow(false);
    editorRefresh();
}

namespace {

// Edit field with spin buttons.
void spin(HWND p, int x, int y, int id, int lo, int hi) {
    edit(p, x, y, 70, id);
    HWND up = make(p, UPDOWN_CLASSW, L"", UDS_SETBUDDYINT | UDS_ARROWKEYS | UDS_NOTHOUSANDS | UDS_ALIGNRIGHT, 0, 0, 0, 0, 0);
    SendMessageW(up, UDM_SETBUDDY, (WPARAM)GetDlgItem(p, id), 0);
    SendMessageW(up, UDM_SETRANGE32, lo, hi);
}

}  // namespace

void buildEditorPage(HWND p) {
    s_page = p;
    make(p, L"BUTTON", T(L"Шрифт проекта", L"Project font"), BS_AUTORADIOBUTTON | WS_GROUP | WS_TABSTOP, 10, 9, 150, 22, IDC_ED_PROJECT);
    make(p, L"BUTTON", T(L"Готовый DAT", L"Existing DAT"), BS_AUTORADIOBUTTON, 164, 9, 130, 22, IDC_ED_FILE);
    button(p, T(L"Открыть DAT…", L"Open DAT…"), 300, 7, 140, IDC_ED_OPEN);
    label(p, T(L"Размер:", L"Size:"), 452, 12, 56);
    dropdown(p, 510, 8, 74, IDC_ED_SIZE);
    label(p, T(L"Кодировка:", L"Code page:"), 600, 12, 80);
    dropdown(p, 682, 8, 280, IDC_ED_CODEPAGE);

    group(p, T(L"Весь шрифт", L"Whole font"), 10, 36, 270, 136);
    label(p, T(L"Выше / ниже:", L"Up / down:"), 20, 61, 168);
    spin(p, 200, 58, IDC_ED_SHIFT, -200, 200);
    label(p, T(L"Интервал между буквами:", L"Letter spacing:"), 20, 89, 176);
    spin(p, 200, 86, IDC_ED_SPACING, -200, 200);
    label(p, T(L"Высота строки:", L"Line height:"), 20, 117, 176);
    spin(p, 200, 114, IDC_ED_LINE, 0, 1000);
    label(p, T(L"Масштаб текста, %:", L"Text scale, %:"), 20, 145, 176);
    spin(p, 200, 142, IDC_ED_SCALE, 10, 1000);

    group(p, L"", 10, 176, 270, 166);
    label(p, L"", 20, 176, 240, IDC_ED_SELTITLE);
    label(p, T(L"Выше / ниже:", L"Up / down:"), 20, 201, 168);
    spin(p, 200, 198, IDC_ED_CSHIFT, -200, 200);
    label(p, T(L"Интервал после буквы:", L"Spacing after it:"), 20, 229, 176);
    spin(p, 200, 226, IDC_ED_CSPACING, -200, 200);
    make(p, L"STATIC", L"", SS_NOPREFIX, 20, 254, 252, 52, IDC_ED_CINFO);
    button(p, T(L"Выбрать все", L"Select all"), 20, 309, 122, IDC_ED_SELALL);
    button(p, T(L"Сбросить", L"Reset"), 148, 309, 122, IDC_ED_RESETSEL);

    checkbox(p, T(L"Все размеры пропорционально", L"All sizes in proportion"), 12, 346, 268, IDC_ED_ALLSIZES);
    button(p, T(L"Сбросить всё", L"Reset all"), 10, 372, 130, IDC_ED_RESETALL);
    button(p, T(L"Сохранить DAT", L"Save DAT"), 150, 372, 130, IDC_ED_SAVE);

    make(p, kEditGridClass, L"", WS_TABSTOP, 290, 40, 330, 380, IDC_ED_GRID);
    make(p, L"EDIT", L"", ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL | ES_WANTRETURN | WS_VSCROLL | WS_TABSTOP, 630, 40, 340, 52,
         IDC_ED_SAMPLE, WS_EX_CLIENTEDGE);
    checkbox(p, T(L"Было", L"Before"), 630, 96, 80, IDC_ED_GHOST);
    checkbox(p, T(L"Линии", L"Guides"), 714, 96, 90, IDC_ED_GUIDES);
    dropdown(p, 808, 95, 54, IDC_ED_ZOOM);
    dropdown(p, 868, 95, 100, IDC_ED_BG);
    make(p, kEditCanvasClass, L"", WS_HSCROLL | WS_VSCROLL, 630, 122, 340, 298, IDC_ED_CANVAS, WS_EX_CLIENTEDGE);
    make(p, L"STATIC", L"", SS_NOPREFIX | SS_PATHELLIPSIS, 10, 424, 960, 18, IDC_ED_STATUS);
}

void layoutEditorPage(int pw, int ph) {
    auto move = [](int id, int x, int y, int w, int h) { MoveWindow(find(id), x, y, w, h, TRUE); };
    const int bottom = std::max(ph - S(24), S(404));
    // the glyph table and the preview share the space right of the fields
    const int free = std::max(pw - S(310), S(660));
    const int gridW = std::min(std::max(free * 48 / 100, S(320)), S(560));
    move(IDC_ED_GRID, S(290), S(40), gridW, bottom - S(40));
    const int x = S(300) + gridW, w = std::max(pw - x - S(10), S(330));
    move(IDC_ED_SAMPLE, x, S(40), w, S(52));
    move(IDC_ED_GHOST, x, S(96), S(80), S(22));
    move(IDC_ED_GUIDES, x + S(82), S(96), S(90), S(22));
    move(IDC_ED_ZOOM, x + S(174), S(95), S(52), S(300));
    move(IDC_ED_BG, x + S(230), S(95), S(100), S(300));
    move(IDC_ED_CANVAS, x, S(122), w, bottom - S(122));
    move(IDC_ED_STATUS, S(10), ph - S(20), pw - S(20), S(18));
}

void editorFillLists() {
    for (const wchar_t* z : {L"½×", L"1×", L"2×", L"3×", L"4×"}) add(IDC_ED_ZOOM, z);
    add(IDC_ED_BG, T(L"тёмный", L"dark"));
    add(IDC_ED_BG, T(L"светлый", L"light"));
    add(IDC_ED_BG, T(L"клетки", L"checker"));
    select(IDC_ED_ZOOM, g_editZoom);
    select(IDC_ED_BG, g_editBackground);
    check(IDC_ED_GHOST, g_ghost);
    check(IDC_ED_GUIDES, g_guides);
    for (int id : {IDC_ED_SHIFT, IDC_ED_SPACING, IDC_ED_LINE, IDC_ED_SCALE, IDC_ED_CSHIFT, IDC_ED_CSPACING})
        SendMessageW(find(id), EM_SETLIMITTEXT, 5, 0);
}

void editorTooltips() {
    tip(IDC_ED_PROJECT, T(L"Шрифт, который делается из выбранного TTF. Правки хранятся в настройках проекта и накладываются при каждом экспорте.",
                          L"The font made from the chosen TTF. The corrections are stored in the project settings and applied at every export."));
    tip(IDC_ED_FILE, T(L"Уже готовые fontImage_*.dat, например из игры или мода. Изменения записываются в сами файлы.",
                       L"Finished fontImage_*.dat files, for example from the game or a mod. The changes are written into the files."));
    tip(IDC_ED_SHIFT, T(L"Поле top всех символов, в пикселях выбранного размера. Больше нуля — текст выше.",
                        L"The top field of every character, in pixels of the selected size. Positive moves the text up."));
    tip(IDC_ED_CSHIFT, T(L"Поле top выбранных символов. Значение задаётся сразу всем выбранным. Больше нуля — выше.",
                         L"The top field of the selected characters; the value is set for all of them. Positive moves them up."));
    tip(IDC_ED_SPACING, T(L"Прибавка к xSkip всех символов: расстояние от буквы до следующей.",
                          L"Added to xSkip of every character: the distance from a letter to the next one."));
    tip(IDC_ED_CSPACING, T(L"Прибавка к xSkip выбранных символов. Сдвинуть саму букву влево или вправо через DAT нельзя: левый отступ записан в картинке.",
                           L"Added to xSkip of the selected characters. A DAT cannot move a letter itself left or right: the left margin is part of the image."));
    tip(IDC_ED_LINE, T(L"Наибольшая высота символа. По ней игра расставляет строки и ставит первую строку в окне. Сами буквы не меняются.",
                       L"The largest glyph height. The game uses it to space the lines and to place the first one in a window. The letters themselves do not change."));
    tip(IDC_ED_SCALE, T(L"glyphScale в процентах от исходного: весь текст этого шрифта крупнее или мельче.",
                        L"glyphScale as a percentage of the original: all text in this font gets larger or smaller."));
    tip(IDC_ED_ALLSIZES, T(L"Менять сразу все размеры: значения в пикселях пересчитываются пропорционально размеру. Снимите, чтобы подправить только выбранный.",
                           L"Change every size at once: pixel values are recalculated in proportion to the size. Clear it to adjust the selected size only."));
    tip(IDC_ED_GHOST, T(L"Показывать под текстом красным, как он выглядел до правок.",
                        L"Show in red, under the text, how it looked before the corrections."));
    tip(IDC_ED_GUIDES, T(L"Оранжевый пунктир — верхняя граница текстового окна, синие линии — базовые линии строк.",
                         L"Orange dashes: the top edge of the text window; blue lines: the baselines."));
    tip(IDC_ED_SAVE, T(L"Записать изменения в файлы. Перед первой записью рядом сохраняется копия .bak.",
                       L"Write the changes into the files. Before the first write a .bak copy is saved next to each."));
}

bool editorCommand(int id, int event) {
    if (id < IDC_ED_PROJECT || id >= IDC_ED_LAST) return false;
    if (id == IDC_ED_CODEPAGE || id == IDC_ED_SAMPLE) return false;  // shared with the other pages, see main.cpp
    if (s_filling) return true;
    switch (id) {
        case IDC_ED_PROJECT:
        case IDC_ED_FILE:
            if (event == BN_CLICKED && checked(IDC_ED_FILE) != s_fileMode) setMode(checked(IDC_ED_FILE));
            break;
        case IDC_ED_OPEN: {
            std::wstring path;
            if (fileDialog(false, fileFilter(L"fontImage_*.dat", L"*.dat").c_str(), L"dat", path)) editorOpen(path);
            break;
        }
        case IDC_ED_SIZE:
            if (event == CBN_SELCHANGE) {
                s_index = combo(id);
                editorRefresh();
            }
            break;
        case IDC_ED_SHIFT:
        case IDC_ED_SPACING:
        case IDC_ED_LINE:
        case IDC_ED_SCALE:
        case IDC_ED_CSHIFT:
        case IDC_ED_CSPACING:
            if (event == EN_CHANGE) fieldEdited(id);
            else if (event == EN_KILLFOCUS) editorRefresh();
            break;
        case IDC_ED_SELALL:
            std::fill(std::begin(g_selection.on), std::end(g_selection.on), true);
            editorRefresh();
            break;
        case IDC_ED_RESETSEL: {
            int keys[256];
            keysOf(keys);
            for (int i : affected()) {
                fc::SizeTweak& t = tweakOf(i);
                for (int code = 0; code < 256; ++code)
                    if (g_selection.on[code]) t.chars.erase(keys[code]);
            }
            if (!s_fileMode) dropIfEmpty();
            changedValues(0);
            break;
        }
        case IDC_ED_RESETALL:
            if (MessageBoxW(GetAncestor(s_page, GA_ROOT),
                            T(L"Сбросить все правки (во всех размерах)?", L"Reset all corrections (in every size)?"), L"D3 Font Studio",
                            MB_YESNO | MB_ICONQUESTION) == IDYES) {
                if (s_fileMode)
                    for (FileFont& f : s_files) f.tweak = fc::SizeTweak();
                else g_state.tweaks.clear();
                changedValues(0);
            }
            break;
        case IDC_ED_ALLSIZES: s_allSizes = checked(id); break;
        case IDC_ED_SAVE:
            if (s_fileMode) {
                saveFiles();
                editorRefresh();
            }
            break;
        case IDC_ED_GHOST: g_ghost = checked(id); InvalidateRect(find(IDC_ED_CANVAS), nullptr, FALSE); break;
        case IDC_ED_GUIDES: g_guides = checked(id); InvalidateRect(find(IDC_ED_CANVAS), nullptr, FALSE); break;
        case IDC_ED_ZOOM:
        case IDC_ED_BG:
            if (event == CBN_SELCHANGE) {
                g_editZoom = combo(IDC_ED_ZOOM);
                g_editBackground = combo(IDC_ED_BG);
                InvalidateRect(find(IDC_ED_CANVAS), nullptr, FALSE);
            }
            break;
    }
    return true;
}
