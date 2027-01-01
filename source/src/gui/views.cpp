// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 D3 Font Studio authors
//
// This file is part of D3 Font Studio, free software under the GNU General
// Public License, version 3 or any later version. See LICENSE for details.

// The custom drawn views: the 16x16 character table, the preview canvas and the two views of the DAT editor.
#include <algorithm>
#include <cmath>

#include "app.h"

const wchar_t* const kGridClass = L"D3FontGrid";
const wchar_t* const kCanvasClass = L"D3FontCanvas";
CanvasSettings g_canvas;
const wchar_t* const kEditGridClass = L"D3FontEditGrid";
const wchar_t* const kEditCanvasClass = L"D3FontEditCanvas";
EditView g_edit;
EditSelection g_selection;
bool g_ghost = false, g_guides = true;
int g_editZoom = 1, g_editBackground = 0;

int EditSelection::count() const {
    int n = 0;
    for (bool b : on) n += b;
    return n;
}

namespace {

// A top-down 32 bit surface drawn in memory and copied to the window in one go.
struct Surface {
    HDC dc = nullptr;
    HBITMAP bitmap = nullptr;
    HGDIOBJ old = nullptr;
    uint32_t* pixels = nullptr;
    int w, h;
    RECT clip = {0, 0, 1 << 30, 1 << 30};  // for blend()

    Surface(HDC ref, int width, int height) : w(std::max(width, 1)), h(std::max(height, 1)) {
        BITMAPINFO bi = {};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = w;
        bi.bmiHeader.biHeight = -h;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        dc = CreateCompatibleDC(ref);
        bitmap = CreateDIBSection(ref, &bi, DIB_RGB_COLORS, (void**)&pixels, nullptr, 0);
        old = SelectObject(dc, bitmap);
    }
    ~Surface() {
        SelectObject(dc, old);
        DeleteObject(bitmap);
        DeleteDC(dc);
    }
    // Colours are 0xRRGGBB.
    void fill(int x, int y, int rw, int rh, uint32_t c) {
        if (!pixels) return;
        GdiFlush();
        for (int j = std::max(y, 0); j < std::min(y + rh, h); ++j)
            for (int i = std::max(x, 0); i < std::min(x + rw, w); ++i) pixels[(size_t)j * w + i] = c;
    }
    void frame(int x, int y, int rw, int rh, uint32_t c) {
        fill(x, y, rw, 1, c);
        fill(x, y + rh - 1, rw, 1, c);
        fill(x, y, 1, rh, c);
        fill(x + rw - 1, y, 1, rh, c);
    }
    void blend(int x, int y, uint32_t c, int alpha) {
        if (!pixels || x < 0 || y < 0 || x >= w || y >= h || alpha <= 0) return;
        if (x < clip.left || y < clip.top || x >= clip.right || y >= clip.bottom) return;
        uint32_t& d = pixels[(size_t)y * w + x];
        uint32_t out = 0;
        for (int shift = 0; shift < 24; shift += 8) {
            const int a = (c >> shift) & 255, b = (d >> shift) & 255;
            out |= (uint32_t)((a * alpha + b * (255 - alpha)) / 255) << shift;
        }
        d = out;
    }
    void text(int x, int y, const std::wstring& s, COLORREF colour) {
        SelectObject(dc, g_uiFont);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, colour);
        TextOutW(dc, x, y, s.c_str(), (int)s.size());
        GdiFlush();
    }
};

// ================================================================ character table
struct Grid {
    int selected = 0xC0;
};

struct Cells {
    int headW, headH, cw, ch;
};

Cells cellsFor(HWND hwnd) {
    RECT r;
    GetClientRect(hwnd, &r);
    Cells c;
    c.headW = S(30);
    c.headH = S(20);
    c.cw = std::max((int)(r.right - c.headW - 1) / 16, 8);
    c.ch = std::max((int)(r.bottom - c.headH - 1) / 16, 8);
    return c;
}

void drawGlyph(Surface& s, uint32_t unicode, int cx, int cy, int cw, int ch, uint32_t colour) {
    std::vector<uint8_t> grey;
    int w, h, left, top, advance;
    const int px = std::max(ch * 62 / 100, 8);
    if (!g_font.renderChar(unicode, px, grey, w, h, left, top, advance)) return;
    const int ox = cx + (cw - w) / 2;
    const int oy = cy + ch * 74 / 100 - top;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x)
            if (ox + x >= cx && ox + x < cx + cw && oy + y >= cy && oy + y < cy + ch) s.blend(ox + x, oy + y, colour, grey[(size_t)y * w + x]);
}

void paintGrid(HWND hwnd, Grid& grid) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT r;
    GetClientRect(hwnd, &r);
    Surface s(hdc, r.right, r.bottom);
    s.fill(0, 0, r.right, r.bottom, 0xF0F0F0);
    const Cells c = cellsFor(hwnd);
    const fc::CodePage* base = fc::findCodePage(g_state.codepage);
    wchar_t buf[16];
    for (int i = 0; i < 16; ++i) {
        swprintf(buf, 16, L"_%X", i);
        s.text(c.headW + i * c.cw + c.cw / 2 - S(7), S(2), buf, RGB(90, 90, 90));
        swprintf(buf, 16, L"%X_", i);
        s.text(S(6), c.headH + i * c.ch + c.ch / 2 - S(8), buf, RGB(90, 90, 90));
    }
    for (int code = 0; code < 256; ++code) {
        const int x = c.headW + (code % 16) * c.cw, y = c.headH + (code / 16) * c.ch;
        const int uni = g_state.opt.map.uni[code];
        const bool control = uni >= 0 && (uni < 32 || (uni >= 127 && uni < 160));
        uint32_t bg = 0xFFFFFF;
        if (uni < 0 || control) bg = 0xDCDCDC;
        else if (g_font.loaded() && !g_font.hasChar(uni)) bg = 0xF6B4B4;
        if (base && base->table[code] != uni) bg = (bg == 0xF6B4B4) ? 0xF39C6B : 0xFFE58A;
        s.fill(x, y, c.cw, c.ch, bg);
        s.frame(x, y, c.cw + 1, c.ch + 1, 0xC0C0C0);
        if (uni >= 0 && !control) {
            if (g_font.loaded() && g_font.hasChar(uni)) {
                drawGlyph(s, uni, x, y, c.cw, c.ch, 0x101010);
            } else {
                // Missing in the chosen font: show it with the interface font.
                wchar_t w[3] = {0, 0, 0};
                if (uni < 0x10000) w[0] = (wchar_t)uni;
                else w[0] = (wchar_t)(0xD800 + ((uni - 0x10000) >> 10)), w[1] = (wchar_t)(0xDC00 + ((uni - 0x10000) & 0x3FF));
                s.text(x + c.cw / 2 - S(4), y + c.ch / 2 - S(8), w, RGB(150, 40, 40));
            }
        }
    }
    const int x = c.headW + (grid.selected % 16) * c.cw, y = c.headH + (grid.selected / 16) * c.ch;
    const uint32_t mark = GetFocus() == hwnd ? 0x0066CC : 0x555555;
    s.frame(x, y, c.cw + 1, c.ch + 1, mark);
    s.frame(x + 1, y + 1, c.cw - 1, c.ch - 1, mark);
    BitBlt(hdc, 0, 0, r.right, r.bottom, s.dc, 0, 0, SRCCOPY);
    EndPaint(hwnd, &ps);
}

void selectCell(HWND hwnd, Grid& g, int code) {
    g.selected = std::min(std::max(code, 0), 255);
    InvalidateRect(hwnd, nullptr, FALSE);
    SendMessageW(GetParent(hwnd), WM_GRID_SELECT, g.selected, 0);
}

LRESULT CALLBACK gridProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    Grid* g = (Grid*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (msg) {
        case WM_NCCREATE:
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR) new Grid);
            break;
        case WM_NCDESTROY:
            delete g;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            break;
        case WM_PAINT: paintGrid(hwnd, *g); return 0;
        case WM_ERASEBKGND: return 1;
        case WM_SETFOCUS:
        case WM_KILLFOCUS: InvalidateRect(hwnd, nullptr, FALSE); break;
        case WM_GETDLGCODE: return DLGC_WANTARROWS;
        case WM_LBUTTONDOWN: {
            SetFocus(hwnd);
            const Cells c = cellsFor(hwnd);
            const int cx = (GET_X_LPARAM(lp) - c.headW) / c.cw, cy = (GET_Y_LPARAM(lp) - c.headH) / c.ch;
            if (GET_X_LPARAM(lp) >= c.headW && GET_Y_LPARAM(lp) >= c.headH && cx < 16 && cy < 16) selectCell(hwnd, *g, cy * 16 + cx);
            return 0;
        }
        case WM_KEYDOWN:
            if (wp == VK_LEFT) selectCell(hwnd, *g, g->selected - 1);
            else if (wp == VK_RIGHT) selectCell(hwnd, *g, g->selected + 1);
            else if (wp == VK_UP) selectCell(hwnd, *g, g->selected - 16);
            else if (wp == VK_DOWN) selectCell(hwnd, *g, g->selected + 16);
            else if (wp == VK_DELETE) SendMessageW(GetParent(hwnd), WM_GRID_SELECT, g->selected, 1);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

// ================================================================ preview canvas
struct Box {
    RECT r;
    int code;
};

struct Canvas {
    int scrollX = 0, scrollY = 0;
    int contentW = 0, contentH = 0;
    std::vector<Box> boxes;  // content coordinates, for hovering
    int hover = -1;
};

const fc::SizeResult* currentSize() {
    if (g_preview.sizes.empty()) return nullptr;
    const int i = std::min(std::max(g_canvas.sizeIndex, 0), (int)g_preview.sizes.size() - 1);
    return &g_preview.sizes[i];
}

const fc::Page* pageFor(const std::vector<fc::Page>& pages, const std::string& shader) {
    if (shader.size() <= 10) return nullptr;
    const std::string name = shader.substr(6, shader.size() - 10);
    for (const fc::Page& p : pages)
        if (p.name == name) return &p;
    return nullptr;
}

// Draws the texture rectangle (u0,v0)-(u1,v1), in texels, into a screen rectangle with bilinear filtering.
void stretchGlyph(Surface& s, const fc::Page& page, double u0, double v0, double u1, double v1,
                  int dx, int dy, int dw, int dh, uint32_t colour) {
    if (dw <= 0 || dh <= 0) return;
    auto alpha = [&page](int x, int y) {
        x = std::min(std::max(x, 0), page.width - 1);
        y = std::min(std::max(y, 0), page.height - 1);
        return (int)page.rgba[((size_t)y * page.width + x) * 4 + 3];
    };
    for (int y = std::max(0, -dy); y < dh && dy + y < s.h; ++y) {
        const double v = v0 + (y + 0.5) * (v1 - v0) / dh - 0.5;
        const int iv = (int)std::floor(v);
        const double fy = v - iv;
        for (int x = std::max(0, -dx); x < dw && dx + x < s.w; ++x) {
            const double u = u0 + (x + 0.5) * (u1 - u0) / dw - 0.5;
            const int iu = (int)std::floor(u);
            const double fx = u - iu;
            const double a = alpha(iu, iv) * (1 - fx) * (1 - fy) + alpha(iu + 1, iv) * fx * (1 - fy) +
                             alpha(iu, iv + 1) * (1 - fx) * fy + alpha(iu + 1, iv + 1) * fx * fy;
            s.blend(dx + x, dy + y, colour, (int)(a + 0.5));
        }
    }
}

void background(Surface& s, int kind) {
    const uint32_t flat = kind == 1 ? 0xD8D2C4 : 0x202024;
    s.fill(0, 0, s.w, s.h, flat);
    if (kind == 2) {
        const int q = S(8);
        for (int y = 0; y < s.h; y += q)
            for (int x = 0; x < s.w; x += q) s.fill(x, y, q, q, ((x / q + y / q) & 1) ? 0x808088 : 0x606068);
    }
}

uint32_t inkColour(int kind) { return kind == 1 ? 0x141414 : 0xFFFFFF; }

// Text laid out the way idDeviceContext::DrawText does it: the baseline of the first line is one line
// height below the top of the window, every next line that height plus 5 units lower, each glyph is put
// "top" above the baseline and the pen advances by xSkip. One unit is taken to be one font pixel.
struct TextLayout {
    const fc::GlyphDesc* glyphs = nullptr;
    const std::vector<fc::Page>* pages = nullptr;
    double zoom = 2;   // screen pixels per font pixel at the original glyphScale
    double scale = 1;  // glyphScale relative to the original
    int size = 12;
    int background = 0;
};

// Byte codes of one line of the sample; -1 - unicode for characters that are not in the code page.
std::vector<std::vector<int>> sampleLines(const fc::GlyphDesc* glyphs, int size, double z, int wrapWidth) {
    std::vector<std::vector<int>> lines(1);
    const std::wstring& t = g_state.sample;
    double width = 0;
    size_t space = 0;  // glyphs of the current line up to and including its last space
    for (size_t i = 0; i < t.size(); ++i) {
        uint32_t uni = t[i];
        if (uni == L'\r') continue;
        if (uni == L'\n') {
            lines.push_back({});
            width = 0;
            space = 0;
            continue;
        }
        if (uni >= 0xD800 && uni < 0xDC00 && i + 1 < t.size()) uni = 0x10000 + ((uni - 0xD800) << 10) + (t[++i] - 0xDC00);
        const int code = g_state.opt.map.byteFor(uni);
        const int item = code >= 0 ? code : -1 - (int)uni;
        const double missing = (int)(size / 2 * z) + z;  // the width of a red frame
        const double advance = code >= 0 ? glyphs[code].xSkip * z : missing;
        std::vector<int>& line = lines.back();
        // the picture of a letter can be wider than its xSkip, it has to fit into the window as well
        const double extent = code >= 0 ? std::max(advance, glyphs[code].imageWidth * z) : missing;
        if (wrapWidth > 0 && width + extent > wrapWidth - 1 && !line.empty() && uni != L' ') {
            std::vector<int> rest;
            if (space > 0) {
                rest.assign(line.begin() + space, line.end());
                line.resize(space);
            }
            width = 0;
            for (int k : rest) width += k >= 0 ? glyphs[k].xSkip * z : missing;
            lines.push_back(rest);
            space = 0;
        }
        lines.back().push_back(item);
        width += advance;
        if (uni == L' ') space = lines.back().size();
    }
    return lines;
}

void drawText(Surface& s, Canvas& c, const TextLayout& l, const std::vector<std::vector<int>>& lines, uint32_t colour,
              bool main, bool guides) {
    const double z = l.zoom * l.scale;
    const int margin = S(12), top = S(22);
    int maxHeight = 0;
    for (int i = 0; i < 255; ++i) maxHeight = std::max(maxHeight, l.glyphs[i].height);
    const double lineStep = maxHeight * z + 5 * l.zoom;
    double baseline = top + maxHeight * z;
    int widest = 0;
    bool unmapped = false;
    RECT client = {0, 0, s.w, s.h};
    if (guides) {  // the top edge of the text window
        const int y = top - c.scrollY;
        for (int x = 0; x < client.right; x += S(8)) s.fill(x, y, S(4), 1, 0xE08A30);
    }
    for (const std::vector<int>& line : lines) {
        double pen = margin;
        const int base = (int)std::lround(baseline);
        if (guides) s.fill(0, base - c.scrollY, s.w, 1, l.background == 1 ? 0xA8B8D8 : 0x3A4A6A);
        for (int item : line) {
            const int x = (int)std::lround(pen) - c.scrollX;
            if (item < 0) {  // not in the character table at all
                const int w = (int)(l.size / 2 * z);
                if (main) s.frame(x, base - w * 3 / 2 - c.scrollY, w, w * 3 / 2, 0xE04040);
                pen += w + z;
                widest = std::max(widest, (int)pen);
                unmapped = true;
            } else {
                const fc::GlyphDesc& g = l.glyphs[item];
                const fc::Page* page = pageFor(*l.pages, g.shader);
                const int y = (int)std::lround(baseline - g.top * z);
                const int w = (int)std::lround(g.imageWidth * z), h = (int)std::lround(g.imageHeight * z);
                if (page)
                    stretchGlyph(s, *page, g.s * page->width, g.t * page->height, g.s2 * page->width, g.t2 * page->height,
                                 x, y - c.scrollY, w, h, colour);
                if (main && w > 0 && (g_canvas.boxes || (!page && g.imageWidth > 0)))
                    s.frame(x, y - c.scrollY, w, h, 0x3C8CDC);
                const int advance = (int)std::lround(g.xSkip * z);
                if (main) {
                    c.boxes.push_back({{(int)std::lround(pen), base - (int)(l.size * z),
                                        (int)std::lround(pen) + std::max(advance, 4), base + (int)(l.size * z / 3)},
                                       item});
                }
                pen += g.xSkip * z;
                if (w > 0 && h > 0) widest = std::max(widest, x + c.scrollX + w);  // trailing spaces do not scroll
            }
        }
        baseline += lineStep;
    }
    if (!main) return;
    c.contentW = widest + margin;
    c.contentH = (int)baseline + S(8);
    if (unmapped) {  // not scrolled sideways, so that it stays readable
        s.text(margin, (int)baseline - (int)(maxHeight * z) + S(4) - c.scrollY,
               T(L"Красные рамки — символы, которых нет в выбранной кодировке.",
                 L"Red frames: characters that are not in the selected code page."),
               l.background == 1 ? RGB(150, 30, 30) : RGB(240, 120, 120));
        c.contentH += S(24);
    }
}

void drawSample(Surface& s, Canvas& c, const fc::SizeResult& size) {
    TextLayout l;
    l.glyphs = size.glyphs;
    l.pages = &size.pages;
    l.zoom = g_canvas.zoom;
    l.size = size.size;
    l.background = g_canvas.background;
    const auto t = g_state.tweaks.find(size.size);
    if (t != g_state.tweaks.end()) l.scale = t->second.scale / 100.0;
    drawText(s, c, l, sampleLines(l.glyphs, l.size, l.zoom * l.scale, 0), inkColour(l.background), true, false);
}

void drawTexture(Surface& s, Canvas& c, const fc::SizeResult& size) {
    if (size.pages.empty()) return;
    const int index = std::min(std::max(g_canvas.page, 0), (int)size.pages.size() - 1);
    const fc::Page& page = size.pages[index];
    const int z = g_canvas.zoom, margin = S(12);
    const int ox = margin - c.scrollX, oy = margin - c.scrollY;
    const int pw = page.width * z, ph = page.height * z;
    for (int y = std::max(0, -oy); y < ph && oy + y < s.h; ++y)
        for (int x = std::max(0, -ox); x < pw && ox + x < s.w; ++x)
            s.blend(ox + x, oy + y, inkColour(g_canvas.background), page.rgba[((size_t)(y / z) * page.width + x / z) * 4 + 3]);
    s.frame(ox - 1, oy - 1, pw + 2, ph + 2, 0x909090);
    for (int code = 0; code < 256; ++code) {
        const fc::GlyphDesc& g = size.glyphs[code];
        if (pageFor(size.pages, g.shader) != &page || g.s2 <= g.s || g.t2 <= g.t) continue;
        const int x0 = (int)(g.s * pw), y0 = (int)(g.t * ph), x1 = (int)(g.s2 * pw), y1 = (int)(g.t2 * ph);
        c.boxes.push_back({{margin + x0, margin + y0, margin + x1, margin + y1}, code});
        if (g_canvas.boxes) s.frame(ox + x0, oy + y0, x1 - x0, y1 - y0, 0x3C8CDC);
    }
    c.contentW = pw + 2 * margin;
    c.contentH = ph + 2 * margin;
}

void updateScroll(HWND hwnd, Canvas& c) {
    RECT r;
    GetClientRect(hwnd, &r);
    for (int bar : {SB_HORZ, SB_VERT}) {
        SCROLLINFO si = {sizeof si, SIF_RANGE | SIF_PAGE | SIF_POS, 0, 0, 0, 0, 0};
        si.nMax = std::max((bar == SB_HORZ ? c.contentW : c.contentH) - 1, 0);
        si.nPage = bar == SB_HORZ ? r.right : r.bottom;
        int& pos = bar == SB_HORZ ? c.scrollX : c.scrollY;
        pos = std::max(0, std::min(pos, si.nMax - (int)si.nPage + 1));
        si.nPos = pos;
        SetScrollInfo(hwnd, bar, &si, TRUE);
    }
}

void paintCanvas(HWND hwnd, Canvas& c) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT r;
    GetClientRect(hwnd, &r);
    Surface s(hdc, r.right, r.bottom);
    background(s, g_canvas.background);
    c.boxes.clear();
    c.contentW = c.contentH = 0;
    if (const fc::SizeResult* size = currentSize()) {
        if (g_canvas.textures) drawTexture(s, c, *size);
        else drawSample(s, c, *size);
    } else {
        s.text(S(12), S(12), T(L"Нет данных для предпросмотра. Выберите шрифт и нажмите «Предпросмотр».",
                               L"Nothing to preview. Choose a font and press “Preview”."),
               g_canvas.background == 1 ? RGB(30, 30, 30) : RGB(220, 220, 220));
    }
    BitBlt(hdc, 0, 0, r.right, r.bottom, s.dc, 0, 0, SRCCOPY);
    EndPaint(hwnd, &ps);
    updateScroll(hwnd, c);
}

// ================================================================ DAT editor: preview
void paintEditCanvas(HWND hwnd, Canvas& c) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT r;
    GetClientRect(hwnd, &r);
    Surface s(hdc, r.right, r.bottom);
    background(s, g_editBackground);
    c.boxes.clear();
    c.contentW = c.contentH = 0;
    if (g_edit.pages) {
        TextLayout l;
        l.glyphs = g_edit.glyphs;
        l.pages = g_edit.pages;
        l.zoom = g_editZoom ? g_editZoom : 0.5;
        l.scale = g_edit.scale;
        l.size = g_edit.size;
        l.background = g_editBackground;
        const auto lines = sampleLines(l.glyphs, l.size, l.zoom * l.scale, std::max((int)r.right - S(24), S(40)));
        if (g_ghost) {  // the font as it was, underneath
            TextLayout before = l;
            before.glyphs = g_edit.base;
            before.scale = 1;
            drawText(s, c, before, lines, 0xD04848, false, false);
        }
        drawText(s, c, l, lines, inkColour(g_editBackground), true, g_guides);
        // the selected characters are underlined: the width of the line is their xSkip
        const int chosen = g_selection.count();
        if (chosen > 0 && chosen < 32)
            for (const Box& b : c.boxes)
                if (g_selection.on[b.code]) {
                    const int w = (int)std::lround(g_edit.glyphs[b.code].xSkip * l.zoom * l.scale);
                    const int y = b.r.top + (int)(l.size * l.zoom * l.scale) + S(3);
                    s.fill(b.r.left - c.scrollX, y - c.scrollY, std::max(w - 1, 1), S(2), 0x3C8CDC);
                }
    } else {
        RECT area = {S(12), S(12), r.right - S(12), r.bottom - S(12)};
        SelectObject(s.dc, g_uiFont);
        SetBkMode(s.dc, TRANSPARENT);
        SetTextColor(s.dc, g_editBackground == 1 ? RGB(30, 30, 30) : RGB(220, 220, 220));
        DrawTextW(s.dc, g_edit.empty, -1, &area, DT_WORDBREAK | DT_NOPREFIX);
        GdiFlush();
    }
    BitBlt(hdc, 0, 0, r.right, r.bottom, s.dc, 0, 0, SRCCOPY);
    EndPaint(hwnd, &ps);
    updateScroll(hwnd, c);
}

// ================================================================ DAT editor: glyphs
struct EditGrid {
    int anchor = 'A';
};

void paintEditGrid(HWND hwnd) {
    PAINTSTRUCT ps;
    HDC hdc = BeginPaint(hwnd, &ps);
    RECT r;
    GetClientRect(hwnd, &r);
    Surface s(hdc, r.right, r.bottom);
    s.fill(0, 0, r.right, r.bottom, 0xF0F0F0);
    const Cells c = cellsFor(hwnd);
    wchar_t buf[16];
    for (int i = 0; i < 16; ++i) {
        swprintf(buf, 16, L"_%X", i);
        s.text(c.headW + i * c.cw + c.cw / 2 - S(7), S(2), buf, RGB(90, 90, 90));
        swprintf(buf, 16, L"%X_", i);
        s.text(S(6), c.headH + i * c.ch + c.ch / 2 - S(8), buf, RGB(90, 90, 90));
    }
    int maxHeight = 1;
    if (g_edit.pages)
        for (int i = 0; i < 255; ++i) maxHeight = std::max(maxHeight, g_edit.glyphs[i].height);
    const double z = c.ch * 0.62 / maxHeight;
    for (int code = 0; code < 256; ++code) {
        const int x = c.headW + (code % 16) * c.cw, y = c.headH + (code / 16) * c.ch;
        const bool on = g_selection.on[code];
        uint32_t bg = on ? 0xBBD8FF : 0xFFFFFF;
        if (g_edit.pages && g_edit.corrected[code]) bg = on ? 0xC8D8A0 : 0xFFE58A;
        s.fill(x, y, c.cw, c.ch, bg);
        s.frame(x, y, c.cw + 1, c.ch + 1, 0xC0C0C0);
        if (!g_edit.pages) continue;
        // every glyph stands on the same line, so that a wrong height is seen at once
        const int baseline = y + c.ch * 74 / 100;
        s.fill(x + 2, baseline, c.cw - 3, 1, on ? 0x80A8E0 : 0xD0D8E8);
        const fc::GlyphDesc& g = g_edit.glyphs[code];
        const fc::Page* page = pageFor(*g_edit.pages, g.shader);
        if (!page) continue;
        const int w = (int)std::lround(g.imageWidth * z), h = (int)std::lround(g.imageHeight * z);
        s.clip = {x + 1, y + 1, x + c.cw, y + c.ch};
        stretchGlyph(s, *page, g.s * page->width, g.t * page->height, g.s2 * page->width, g.t2 * page->height,
                     x + std::max((c.cw - w) / 2, 1), (int)std::lround(baseline - g.top * z), w, h, 0x101010);
        s.clip = {0, 0, 1 << 30, 1 << 30};
    }
    const int p = g_selection.primary;
    const int x = c.headW + (p % 16) * c.cw, y = c.headH + (p / 16) * c.ch;
    const uint32_t mark = GetFocus() == hwnd ? 0x0066CC : 0x555555;
    s.frame(x, y, c.cw + 1, c.ch + 1, mark);
    s.frame(x + 1, y + 1, c.cw - 1, c.ch - 1, mark);
    BitBlt(hdc, 0, 0, r.right, r.bottom, s.dc, 0, 0, SRCCOPY);
    EndPaint(hwnd, &ps);
}

// Click: one cell; Ctrl adds or removes; Shift selects the rectangle from the previous cell.
void pick(HWND hwnd, EditGrid& g, int code, bool ctrl, bool shift) {
    code = std::min(std::max(code, 0), 255);
    if (shift) {
        if (!ctrl) std::fill(std::begin(g_selection.on), std::end(g_selection.on), false);
        const int r0 = std::min(g.anchor / 16, code / 16), r1 = std::max(g.anchor / 16, code / 16);
        const int c0 = std::min(g.anchor % 16, code % 16), c1 = std::max(g.anchor % 16, code % 16);
        for (int row = r0; row <= r1; ++row)
            for (int col = c0; col <= c1; ++col) g_selection.on[row * 16 + col] = true;
    } else if (ctrl) {
        g_selection.on[code] = !g_selection.on[code];
        g.anchor = code;
    } else {
        std::fill(std::begin(g_selection.on), std::end(g_selection.on), false);
        g_selection.on[code] = true;
        g.anchor = code;
    }
    g_selection.primary = code;
    InvalidateRect(hwnd, nullptr, FALSE);
    SendMessageW(GetParent(hwnd), WM_EDIT_SELECT, 0, 0);
}

// A whole row or column, or everything (-1 means any).
void pickLine(HWND hwnd, int row, int column, bool ctrl) {
    if (!ctrl) std::fill(std::begin(g_selection.on), std::end(g_selection.on), false);
    for (int code = 0; code < 256; ++code)
        if ((row < 0 || code / 16 == row) && (column < 0 || code % 16 == column)) g_selection.on[code] = true;
    g_selection.primary = (row < 0 ? 0 : row) * 16 + (column < 0 ? 0 : column);
    InvalidateRect(hwnd, nullptr, FALSE);
    SendMessageW(GetParent(hwnd), WM_EDIT_SELECT, 0, 0);
}

LRESULT CALLBACK editGridProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    EditGrid* g = (EditGrid*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (msg) {
        case WM_NCCREATE:
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR) new EditGrid);
            break;
        case WM_NCDESTROY:
            delete g;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            break;
        case WM_PAINT: paintEditGrid(hwnd); return 0;
        case WM_ERASEBKGND: return 1;
        case WM_SETFOCUS:
        case WM_KILLFOCUS: InvalidateRect(hwnd, nullptr, FALSE); break;
        case WM_GETDLGCODE: return DLGC_WANTARROWS;
        case WM_LBUTTONDOWN: {
            SetFocus(hwnd);
            const Cells c = cellsFor(hwnd);
            const int px = GET_X_LPARAM(lp), py = GET_Y_LPARAM(lp);
            const int cx = px < c.headW ? -1 : (px - c.headW) / c.cw, cy = py < c.headH ? -1 : (py - c.headH) / c.ch;
            const bool ctrl = wp & MK_CONTROL, shift = wp & MK_SHIFT;
            if (cx >= 16 || cy >= 16) return 0;
            if (cx < 0 || cy < 0) pickLine(hwnd, cy, cx, ctrl);
            else pick(hwnd, *g, cy * 16 + cx, ctrl, shift);
            return 0;
        }
        case WM_KEYDOWN: {
            const bool shift = GetKeyState(VK_SHIFT) < 0;
            if (wp == 'A' && GetKeyState(VK_CONTROL) < 0) pickLine(hwnd, -1, -1, false);
            else if (wp == VK_LEFT) pick(hwnd, *g, g_selection.primary - 1, false, shift);
            else if (wp == VK_RIGHT) pick(hwnd, *g, g_selection.primary + 1, false, shift);
            else if (wp == VK_UP) pick(hwnd, *g, g_selection.primary - 16, false, shift);
            else if (wp == VK_DOWN) pick(hwnd, *g, g_selection.primary + 16, false, shift);
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

void onScroll(HWND hwnd, Canvas& c, int bar, int request) {
    SCROLLINFO si = {sizeof si, SIF_ALL, 0, 0, 0, 0, 0};
    GetScrollInfo(hwnd, bar, &si);
    int pos = si.nPos;
    switch (request) {
        case SB_LINEUP: pos -= S(30); break;
        case SB_LINEDOWN: pos += S(30); break;
        case SB_PAGEUP: pos -= si.nPage; break;
        case SB_PAGEDOWN: pos += si.nPage; break;
        case SB_THUMBTRACK:
        case SB_THUMBPOSITION: pos = si.nTrackPos; break;
    }
    pos = std::max(0, std::min(pos, si.nMax - (int)si.nPage + 1));
    (bar == SB_HORZ ? c.scrollX : c.scrollY) = pos;
    InvalidateRect(hwnd, nullptr, FALSE);
}

LRESULT CALLBACK canvasProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    Canvas* c = (Canvas*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    switch (msg) {
        case WM_NCCREATE:
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR) new Canvas);
            break;
        case WM_NCDESTROY:
            delete c;
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, 0);
            break;
        case WM_PAINT:
            if (GetDlgCtrlID(hwnd) == IDC_ED_CANVAS) paintEditCanvas(hwnd, *c);
            else paintCanvas(hwnd, *c);
            return 0;
        case WM_ERASEBKGND: return 1;
        case WM_SIZE: InvalidateRect(hwnd, nullptr, FALSE); break;
        case WM_HSCROLL: onScroll(hwnd, *c, SB_HORZ, LOWORD(wp)); return 0;
        case WM_VSCROLL: onScroll(hwnd, *c, SB_VERT, LOWORD(wp)); return 0;
        case WM_MOUSEWHEEL: {
            const bool horizontal = GET_KEYSTATE_WPARAM(wp) & MK_SHIFT;
            (horizontal ? c->scrollX : c->scrollY) -= GET_WHEEL_DELTA_WPARAM(wp) / 2;
            updateScroll(hwnd, *c);
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }
        case WM_LBUTTONDOWN:
            SetFocus(hwnd);
            if (GetDlgCtrlID(hwnd) == IDC_ED_CANVAS) {  // a click on a letter selects its glyph
                const POINT p = {GET_X_LPARAM(lp) + c->scrollX, GET_Y_LPARAM(lp) + c->scrollY};
                for (const Box& b : c->boxes)
                    if (PtInRect(&b.r, p)) {
                        if (!(wp & MK_CONTROL)) std::fill(std::begin(g_selection.on), std::end(g_selection.on), false);
                        g_selection.on[b.code] = true;
                        g_selection.primary = b.code;
                        SendMessageW(GetParent(hwnd), WM_EDIT_SELECT, 0, 0);
                        break;
                    }
            }
            return 0;
        case WM_MOUSEMOVE: {
            if (GetDlgCtrlID(hwnd) == IDC_ED_CANVAS) return 0;
            const POINT p = {GET_X_LPARAM(lp) + c->scrollX, GET_Y_LPARAM(lp) + c->scrollY};
            int code = -1;
            for (const Box& b : c->boxes)
                if (PtInRect(&b.r, p)) code = b.code;
            if (code != c->hover) {
                c->hover = code;
                SendMessageW(GetParent(hwnd), WM_CANVAS_HOVER, (WPARAM)code, 0);
            }
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wp, lp);
}

}  // namespace

int gridSelection(HWND grid) { return ((Grid*)GetWindowLongPtrW(grid, GWLP_USERDATA))->selected; }

void canvasRefresh(HWND canvas) { InvalidateRect(canvas, nullptr, FALSE); }

void registerViews() {
    WNDCLASSW wc = {};
    wc.hInstance = g_instance;
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    wc.style = CS_HREDRAW | CS_VREDRAW;
    wc.lpfnWndProc = gridProc;
    wc.lpszClassName = kGridClass;
    RegisterClassW(&wc);
    wc.lpfnWndProc = canvasProc;
    wc.lpszClassName = kCanvasClass;
    RegisterClassW(&wc);
    wc.lpszClassName = kEditCanvasClass;
    RegisterClassW(&wc);
    wc.lpfnWndProc = editGridProc;
    wc.lpszClassName = kEditGridClass;
    RegisterClassW(&wc);
}
