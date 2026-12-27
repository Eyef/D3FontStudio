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

#include "../core/fontcore.h"

// Everything the user can set. Controls are filled from it and write back into it.
struct State {
    fc::Options opt;
    fc::Output out;
    std::string codepage = "cp1251";  // built-in id the map is based on
    bool size12 = true, size24 = true, size48 = true;
    std::wstring otherSizes;
    std::wstring sample;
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
