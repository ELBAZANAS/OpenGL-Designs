// 2D painting on the CPU with GDI+ (part of the Windows SDK). Used for the font
// atlas, for posters, book covers and boards, and for saving PNG files.
#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <objidl.h>
#include <algorithm>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>
#include <string>
#include <vector>
#include <cstdint>
#include <cmath>
#undef near
#undef far
#undef DrawText

namespace paint {
namespace gp = Gdiplus;

inline void init() {
    static ULONG_PTR token = 0;
    if (token) return;
    gp::GdiplusStartupInput in;
    gp::GdiplusStartup(&token, &in, nullptr);
}
inline std::wstring widen(const std::string& s) {
    int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w(n, 0);
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), &w[0], n);
    return w;
}
inline bool savePNG(const std::string& path, const uint8_t* rgb, int w, int h) {   // top row first
    init();
    gp::Bitmap bmp(w, h, PixelFormat24bppRGB);
    gp::BitmapData d; gp::Rect r(0, 0, w, h);
    bmp.LockBits(&r, gp::ImageLockModeWrite, PixelFormat24bppRGB, &d);
    for (int y = 0; y < h; y++) {
        uint8_t* o = (uint8_t*)d.Scan0 + (ptrdiff_t)y * d.Stride;
        const uint8_t* i = rgb + (size_t)y * w * 3;
        for (int x = 0; x < w; x++, o += 3, i += 3) { o[0] = i[2]; o[1] = i[1]; o[2] = i[0]; }
    }
    bmp.UnlockBits(&d);
    CLSID png; CLSIDFromString(L"{557CF406-1A04-11D3-9A73-0000F81EF32E}", &png);
    return bmp.Save(widen(path).c_str(), &png, nullptr) == gp::Ok;
}

struct Col { uint8_t r, g, b, a; };
inline Col hex(uint32_t v, float a = 1) { return { uint8_t(v >> 16), uint8_t(v >> 8), uint8_t(v), uint8_t(a * 255 + .5f) }; }

enum Align { Left, Center, Right };
typedef std::vector<std::pair<float, float>> Pts;

// A canvas in its own units; `scale` sets how many pixels one unit takes.
class Canvas {
public:
    int w, h; float s;
    gp::Bitmap bmp; gp::Graphics g;
    Canvas(int W, int H, float scale = 1)
        : w((init(), int(W * scale + .5f))), h(int(H * scale + .5f)), s(scale), bmp(w, h, PixelFormat32bppARGB), g(&bmp) {
        g.SetSmoothingMode(gp::SmoothingModeAntiAlias);
        g.SetTextRenderingHint(gp::TextRenderingHintAntiAlias);
        g.SetPixelOffsetMode(gp::PixelOffsetModeHalf);
        g.ScaleTransform(s, s);
    }
    static gp::Color c(Col k) { return gp::Color(k.a, k.r, k.g, k.b); }
    void clear(Col k) { g.Clear(c(k)); }
    void rect(float x, float y, float W, float H, Col k) { gp::SolidBrush b(c(k)); g.FillRectangle(&b, x, y, W, H); }
    void gradV(float x, float y, float W, float H, Col a, Col b) {
        gp::LinearGradientBrush br(gp::PointF(x, y - .5f), gp::PointF(x, y + H + .5f), c(a), c(b));
        g.FillRectangle(&br, x, y, W, H);
    }
    void frame(float x, float y, float W, float H, float t, Col k) { gp::Pen p(c(k), t); g.DrawRectangle(&p, x, y, W, H); }
    void round(float x, float y, float W, float H, float r, Col k) {
        gp::GraphicsPath p; float d = 2 * r;
        p.AddArc(x, y, d, d, 180, 90); p.AddArc(x + W - d, y, d, d, 270, 90);
        p.AddArc(x + W - d, y + H - d, d, d, 0, 90); p.AddArc(x, y + H - d, d, d, 90, 90); p.CloseFigure();
        gp::SolidBrush b(c(k)); g.FillPath(&b, &p);
    }
    void disc(float x, float y, float rx, float ry, Col k) { gp::SolidBrush b(c(k)); g.FillEllipse(&b, x - rx, y - ry, 2 * rx, 2 * ry); }
    void ring(float x, float y, float rx, float ry, float t, Col k) { gp::Pen p(c(k), t); g.DrawEllipse(&p, x - rx, y - ry, 2 * rx, 2 * ry); }
    void line(float x0, float y0, float x1, float y1, float t, Col k) {
        gp::Pen p(c(k), t); p.SetStartCap(gp::LineCapRound); p.SetEndCap(gp::LineCapRound); g.DrawLine(&p, x0, y0, x1, y1);
    }
    static std::vector<gp::PointF> pts(const Pts& v) { std::vector<gp::PointF> q; for (auto& a : v) q.push_back({ a.first, a.second }); return q; }
    void path(const Pts& v, float t, Col k, bool closed = false) {
        auto q = pts(v);
        gp::Pen p(c(k), t); p.SetLineJoin(gp::LineJoinRound); p.SetStartCap(gp::LineCapRound); p.SetEndCap(gp::LineCapRound);
        if (closed) g.DrawPolygon(&p, q.data(), (INT)q.size()); else g.DrawLines(&p, q.data(), (INT)q.size());
    }
    void poly(const Pts& v, Col k) { auto q = pts(v); gp::SolidBrush b(c(k)); g.FillPolygon(&b, q.data(), (INT)q.size()); }
    void blob(const Pts& v, Col k) { auto q = pts(v); gp::SolidBrush b(c(k)); g.FillClosedCurve(&b, q.data(), (INT)q.size()); }
    float textW(const std::string& t, float size, const wchar_t* font = L"Segoe UI", int style = 0) {
        gp::FontFamily ff(font); gp::Font f(&ff, size, style, gp::UnitPixel);
        gp::RectF box; auto W = widen(t);
        gp::StringFormat sf(gp::StringFormat::GenericTypographic()); sf.SetFormatFlags(sf.GetFormatFlags() | gp::StringFormatFlagsMeasureTrailingSpaces);
        g.MeasureString(W.c_str(), (INT)W.size(), &f, gp::PointF(0, 0), &sf, &box);
        return box.Width;
    }
    void text(const std::string& t, float x, float y, float size, Col k, Align al = Left, const wchar_t* font = L"Segoe UI", int style = 0) {
        gp::FontFamily ff(font); gp::Font f(&ff, size, style, gp::UnitPixel);
        auto W = widen(t); gp::SolidBrush b(c(k));
        gp::StringFormat sf(gp::StringFormat::GenericTypographic());
        if (al != Left) { float tw = textW(t, size, font, style); x -= al == Center ? tw / 2 : tw; }
        g.DrawString(W.c_str(), (INT)W.size(), &f, gp::PointF(x, y), &sf, &b);
    }
    // Straight-alpha RGBA, bottom row first as OpenGL expects.
    std::vector<uint8_t> rgba() {
        std::vector<uint8_t> out((size_t)w * h * 4);
        gp::BitmapData d; gp::Rect r(0, 0, w, h);
        g.Flush(gp::FlushIntentionSync);
        bmp.LockBits(&r, gp::ImageLockModeRead, PixelFormat32bppARGB, &d);
        for (int y = 0; y < h; y++) {
            const uint8_t* i = (const uint8_t*)d.Scan0 + (ptrdiff_t)y * d.Stride;
            uint8_t* o = &out[(size_t)(h - 1 - y) * w * 4];
            for (int x = 0; x < w; x++, o += 4, i += 4) { o[0] = i[2]; o[1] = i[1]; o[2] = i[0]; o[3] = i[3]; }
        }
        bmp.UnlockBits(&d);
        return out;
    }
};
} // namespace paint
