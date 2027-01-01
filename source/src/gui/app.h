// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 D3 Font Studio authors
//
// This file is part of D3 Font Studio, free software under the GNU General
// Public License, version 3 or any later version. See LICENSE for details.

// D3 Font Studio: shared declarations for the Win32 interface.
#pragma once

#undef WINVER
#undef _WIN32_WINNT
#define WINVER 0x0601
#define _WIN32_WINNT 0x0601
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <commdlg.h>
#include <shellapi.h>
#include <shlobj.h>

#include <string>
#include <vector>

#include "../core/metrics.h"

// Everything the user can set. Controls are filled from it and write back into it.
struct State {
    fc::Options opt;
    fc::Output out;
    std::string codepage = "cp1251";  // built-in id the map is based on
    bool size12 = true, size24 = true, size48 = true;
    std::wstring otherSizes;
    std::wstring sample;
    fc::Tweaks tweaks;  // metric corrections for the exported font (DAT editor)
};

// Picks the Russian or English string.
inline const wchar_t* T(const wchar_t* ru, const wchar_t* en) { return fc::trw(ru, en); }

extern State g_state;
extern fc::Font g_font;  // used for on-screen display only
extern fc::Result g_preview;
extern HINSTANCE g_instance;
extern HFONT g_uiFont;
int S(int v);  // scale by DPI

// ---- views.cpp
extern const wchar_t* const kGridClass;
extern const wchar_t* const kCanvasClass;
void registerViews();
int gridSelection(HWND grid);
const UINT WM_GRID_SELECT = WM_APP + 1;  // sent to the parent

struct CanvasSettings {
    int sizeIndex = 0;
    int page = 0;
    int zoom = 2;
    bool textures = false;
    bool boxes = false;
    int background = 0;  // 0 dark, 1 light, 2 checker
};
extern CanvasSettings g_canvas;
void canvasRefresh(HWND canvas);
const UINT WM_CANVAS_HOVER = WM_APP + 2;  // wParam = byte code or -1

// What the DAT editor page shows; filled by editor.cpp.
struct EditView {
    const std::vector<fc::Page>* pages = nullptr;  // null: nothing to show
    int size = 0;
    const fc::GlyphDesc* base = nullptr;  // 256 glyphs before the corrections
    fc::GlyphDesc glyphs[256];            // with them
    float scale = 1;                      // glyphScale relative to the original
    bool corrected[256] = {};
    const wchar_t* empty = L"";  // shown when there is nothing to edit
};
extern EditView g_edit;
struct EditSelection {
    bool on[256] = {};
    int primary = 'A';
    EditSelection() { on['A'] = true; }
    int count() const;
};
extern EditSelection g_selection;
extern bool g_ghost, g_guides;  // editor preview options
extern int g_editZoom, g_editBackground;  // zoom: 0 is one half, then 1, 2, 3, 4
extern const wchar_t* const kEditGridClass;
extern const wchar_t* const kEditCanvasClass;
const UINT WM_EDIT_SELECT = WM_APP + 3;  // the selection changed

// ---- editor.cpp
void buildEditorPage(HWND page);
void layoutEditorPage(int width, int height);
void editorTooltips();
void editorFillLists();
bool editorCommand(int id, int event);
void editorRefresh(int keepControl = 0);  // keepControl: a field the user is typing into
void editorShown();
bool editorOpen(const std::wstring& path);
bool editorMayDiscard();  // asks about unsaved changes of an opened DAT

// ---- main.cpp: helpers shared with the editor page
namespace ui {
HWND find(int id);
std::wstring text(int id);
void setText(int id, const std::wstring& s);
bool checked(int id);
void check(int id, bool on);
int combo(int id);
void select(int id, int i);
void add(int id, const wchar_t* s);
HWND make(HWND parent, const wchar_t* cls, const wchar_t* title, DWORD style, int x, int y, int w, int h, int id = 0, DWORD ex = 0);
HWND label(HWND p, const wchar_t* s, int x, int y, int w, int id = 0);
HWND group(HWND p, const wchar_t* s, int x, int y, int w, int h);
HWND button(HWND p, const wchar_t* s, int x, int y, int w, int id);
HWND checkbox(HWND p, const wchar_t* s, int x, int y, int w, int id);
HWND edit(HWND p, int x, int y, int w, int id, DWORD style = 0);
HWND dropdown(HWND p, int x, int y, int w, int id, DWORD style = CBS_DROPDOWNLIST);
void tip(int id, const wchar_t* s);
void logLine(fc::Level level, const std::string& s);
void message(const std::wstring& s, UINT icon = MB_ICONINFORMATION);
std::wstring fileFilter(const wchar_t* name, const wchar_t* pattern, bool all = true);
bool fileDialog(bool save, const wchar_t* filter, const wchar_t* extension, std::wstring& path);
std::wstring charText(int uni);
std::wstring hexText(int uni);
}
bool generateNow(bool interactive);
void applyProjectTweaks();           // g_base + g_state.tweaks -> g_preview
struct BaseSize {                    // the exported font before the corrections
    fc::GlyphDesc glyphs[256];
    float scale = 1;
};
extern std::vector<BaseSize> g_base;  // parallel to g_preview.sizes
extern bool g_dirty;                  // the preview is out of date

// Control ids of the editor page (the other ids are private to main.cpp).
enum EditorId {
    IDC_ED_PROJECT = 300, IDC_ED_FILE, IDC_ED_OPEN, IDC_ED_SIZE, IDC_ED_CODEPAGE, IDC_ED_STATUS,
    IDC_ED_SHIFT, IDC_ED_SPACING, IDC_ED_LINE, IDC_ED_SCALE, IDC_ED_SELTITLE, IDC_ED_CSHIFT, IDC_ED_CSPACING, IDC_ED_CINFO,
    IDC_ED_SELALL, IDC_ED_RESETSEL, IDC_ED_ALLSIZES, IDC_ED_RESETALL, IDC_ED_SAVE,
    IDC_ED_GRID, IDC_ED_SAMPLE, IDC_ED_GHOST, IDC_ED_GUIDES, IDC_ED_ZOOM, IDC_ED_BG, IDC_ED_CANVAS,
    IDC_ED_LAST
};
