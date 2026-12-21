#include "annotate.h"
#include <objidl.h>
#include <gdiplus.h>
#include <algorithm>
#include <cmath>

RECT NormalizePointRect(POINT a, POINT b) {
    RECT r;
    r.left = a.x < b.x ? a.x : b.x;
    r.top = a.y < b.y ? a.y : b.y;
    r.right = a.x > b.x ? a.x : b.x;
    r.bottom = a.y > b.y ? a.y : b.y;
    return r;
}

void ApplyMosaic(Bitmap32& bm, RECT local, int block) {
    if (bm.empty()) return;
    if (block < 2) block = 2;
    int x0 = local.left < 0 ? 0 : local.left;
    int y0 = local.top < 0 ? 0 : local.top;
    int x1 = local.right > bm.w ? bm.w : local.right;
    int y1 = local.bottom > bm.h ? bm.h : local.bottom;
    if (x1 - x0 < 2 || y1 - y0 < 2) return;

    for (int by = y0; by < y1; by += block) {
        for (int bx = x0; bx < x1; bx += block) {
            int ex = bx + block > x1 ? x1 : bx + block;
            int ey = by + block > y1 ? y1 : by + block;

            uint64_t r = 0, g = 0, b = 0;
            int n = 0;
            for (int y = by; y < ey; ++y) {
                const uint32_t* row = bm.row(y);
                for (int x = bx; x < ex; ++x) {
                    uint32_t c = row[x];
                    r += (c >> 16) & 0xFF;
                    g += (c >> 8) & 0xFF;
                    b += c & 0xFF;
                    ++n;
                }
            }
            if (!n) continue;
            uint32_t avg = 0xFF000000u | ((uint32_t)(r / n) << 16) | ((uint32_t)(g / n) << 8) |
                           (uint32_t)(b / n);
            for (int y = by; y < ey; ++y) {
                uint32_t* row = bm.row(y);
                for (int x = bx; x < ex; ++x) row[x] = avg;
            }
        }
    }
}

Bitmap32 MakeMosaicPatch(const Bitmap32& shot, POINT a, POINT b, int block) {
    RECT vs = GetVirtualScreenRect();
    RECT r = NormalizePointRect(a, b);
    Bitmap32 out;
    int x0 = r.left - vs.left, y0 = r.top - vs.top;
    int w = r.right - r.left, h = r.bottom - r.top;
    if (w <= 0 || h <= 0) return out;
    if (x0 < 0) { w += x0; x0 = 0; }
    if (y0 < 0) { h += y0; y0 = 0; }
    if (x0 + w > shot.w) w = shot.w - x0;
    if (y0 + h > shot.h) h = shot.h - y0;
    if (w <= 0 || h <= 0) return out;

    out.w = w;
    out.h = h;
    out.px.resize((size_t)w * h);
    for (int y = 0; y < h; ++y)
        memcpy(out.row(y), shot.row(y0 + y) + x0, (size_t)w * 4);

    RECT local{0, 0, w, h};
    ApplyMosaic(out, local, block);
    return out;
}

static inline int FloorDiv(int a, int b) {
    int q = a / b;
    int r = a % b;
    if (r != 0 && ((r < 0) != (b < 0))) --q;
    return q;
}

static inline uint64_t PackTileKey(int gx, int gy) {
    return ((uint64_t)(uint32_t)gx << 32) | (uint32_t)gy;
}

static COLORREF SampleTileAverage(RECT tileScreen, PixelSampler sampler, void* ctx) {
    if (!sampler || tileScreen.right <= tileScreen.left || tileScreen.bottom <= tileScreen.top) {
        return RGB(120, 120, 120);
    }
    uint64_t r = 0, g = 0, b = 0;
    int n = 0;
    for (int y = tileScreen.top; y < tileScreen.bottom; ++y) {
        for (int x = tileScreen.left; x < tileScreen.right; ++x) {
            uint32_t px = sampler(ctx, x, y);
            r += (px >> 16) & 0xFF;
            g += (px >> 8) & 0xFF;
            b += px & 0xFF;
            ++n;
        }
    }
    if (!n) return RGB(120, 120, 120);
    return RGB((BYTE)(r / n), (BYTE)(g / n), (BYTE)(b / n));
}

static float PointToSegmentDistSq(float px, float py, float ax, float ay, float bx, float by) {
    float dx = bx - ax;
    float dy = by - ay;
    float lenSq = dx * dx + dy * dy;
    if (lenSq < 1e-4f) {
        float ex = px - ax, ey = py - ay;
        return ex * ex + ey * ey;
    }
    float t = ((px - ax) * dx + (py - ay) * dy) / lenSq;
    if (t < 0.0f) t = 0.0f;
    else if (t > 1.0f) t = 1.0f;
    float cx = ax + dx * t;
    float cy = ay + dy * t;
    float ex = px - cx, ey = py - cy;
    return ex * ex + ey * ey;
}

RECT StampMosaicSegment(Ann& ann, POINT p0, POINT p1, std::unordered_set<uint64_t>& seenKeys,
                        PixelSampler sampler, void* samplerCtx) {
    RECT dirty{};
    int block = ann.block < 2 ? 2 : ann.block;
    int radius = ann.brushRadius < 2 ? 2 : ann.brushRadius;
    RECT clip = ann.mosaicClip;
    if (clip.right <= clip.left || clip.bottom <= clip.top) return dirty;

    int minX = std::max<int>(clip.left, std::min(p0.x, p1.x) - radius - block);
    int maxX = std::min<int>(clip.right - 1, std::max(p0.x, p1.x) + radius + block);
    int minY = std::max<int>(clip.top, std::min(p0.y, p1.y) - radius - block);
    int maxY = std::min<int>(clip.bottom - 1, std::max(p0.y, p1.y) + radius + block);
    if (minX > maxX || minY > maxY) return dirty;

    int gx0 = FloorDiv(minX, block);
    int gx1 = FloorDiv(maxX, block);
    int gy0 = FloorDiv(minY, block);
    int gy1 = FloorDiv(maxY, block);

    float hitR = (float)radius + (float)block * 0.25f;
    float hitRSq = hitR * hitR;
    bool hasDirty = false;

    for (int gy = gy0; gy <= gy1; ++gy) {
        float cy = (float)(gy * block) + (float)block * 0.5f;
        for (int gx = gx0; gx <= gx1; ++gx) {
            float cx = (float)(gx * block) + (float)block * 0.5f;
            if (PointToSegmentDistSq(cx, cy, (float)p0.x, (float)p0.y, (float)p1.x, (float)p1.y) >
                hitRSq) {
                continue;
            }
            RECT raw{gx * block, gy * block, (gx + 1) * block, (gy + 1) * block};
            RECT tr{};
            if (!IntersectRect(&tr, &raw, &clip)) continue;

            uint64_t key = PackTileKey(gx, gy);
            if (!seenKeys.insert(key).second) continue;

            MosaicTile tile;
            tile.gx = gx;
            tile.gy = gy;
            tile.color = SampleTileAverage(tr, sampler, samplerCtx);
            ann.mosaicTiles.push_back(tile);

            if (!hasDirty) {
                dirty = tr;
                hasDirty = true;
            } else {
                UnionRect(&dirty, &dirty, &tr);
            }
        }
    }
    return dirty;
}

void ResampleMosaicTiles(Ann& ann, PixelSampler sampler, void* samplerCtx) {
    if (ann.type != AnnType::Mosaic || ann.mosaicTiles.empty() || !sampler) return;
    int block = ann.block < 2 ? 2 : ann.block;
    RECT clip = ann.mosaicClip;
    bool hasClip = (clip.right > clip.left && clip.bottom > clip.top);
    for (auto& t : ann.mosaicTiles) {
        RECT raw{t.gx * block, t.gy * block, (t.gx + 1) * block, (t.gy + 1) * block};
        RECT tr = raw;
        if (hasClip && !IntersectRect(&tr, &raw, &clip)) continue;
        t.color = SampleTileAverage(tr, sampler, samplerCtx);
    }
}

void DrawMosaicBrushRing(HDC dc, POINT centerClient, int radius, bool active) {
    if (radius < 2) return;
    Gdiplus::Graphics g(dc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
    float cx = (float)centerClient.x;
    float cy = (float)centerClient.y;
    float r = (float)radius;

    Gdiplus::Pen outer(Gdiplus::Color(175, 20, 22, 26), 2.4f);
    g.DrawEllipse(&outer, cx - r, cy - r, r * 2.0f, r * 2.0f);

    Gdiplus::Color innerCol =
        active ? Gdiplus::Color(245, 240, 144, 21) : Gdiplus::Color(245, 255, 255, 255);
    Gdiplus::Pen inner(innerCol, 1.35f);
    g.DrawEllipse(&inner, cx - r, cy - r, r * 2.0f, r * 2.0f);
}

static Gdiplus::Color ToGdipColor(COLORREF c, BYTE a = 255) {
    return Gdiplus::Color(a, GetRValue(c), GetGValue(c), GetBValue(c));
}

static void DrawArrow(HDC dc, POINT a, POINT b, int width, COLORREF color) {
    float dx = (float)(b.x - a.x);
    float dy = (float)(b.y - a.y);
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 2.0f) return;

    float ux = dx / len;
    float uy = dy / len;
    float px = -uy;
    float py = ux;

    float w = (float)(width < 1 ? 1 : width);
    float headLen = std::min(len * 0.55f, 12.0f + w * 2.8f);
    float headHalf = headLen * 0.46f;
    float neckLen = headLen * 0.78f;
    float neckHalf = w * 0.62f;
    float tailHalf = std::max(0.9f, w * 0.24f);

    float wx = (float)b.x - ux * headLen;
    float wy = (float)b.y - uy * headLen;
    float nx = (float)b.x - ux * neckLen;
    float ny = (float)b.y - uy * neckLen;

    Gdiplus::PointF pts[7] = {
        {(float)a.x + px * tailHalf, (float)a.y + py * tailHalf},
        {nx + px * neckHalf, ny + py * neckHalf},
        {wx + px * headHalf, wy + py * headHalf},
        {(float)b.x, (float)b.y},
        {wx - px * headHalf, wy - py * headHalf},
        {nx - px * neckHalf, ny - py * neckHalf},
        {(float)a.x - px * tailHalf, (float)a.y - py * tailHalf},
    };

    Gdiplus::Graphics g(dc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
    Gdiplus::SolidBrush brush(ToGdipColor(color));
    g.FillPolygon(&brush, pts, 7);
}

ArrowHit HitTestArrow(const Ann& ann, POINT pt, float handleRadius, bool checkCenterGrip) {
    if (ann.type != AnnType::Arrow) return ArrowHit::None;
    float ax = (float)ann.a.x, ay = (float)ann.a.y;
    float bx = (float)ann.b.x, by = (float)ann.b.y;
    float px = (float)pt.x, py = (float)pt.y;
    float dx = bx - ax, dy = by - ay;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 2.0f) return ArrowHit::None;

    if (handleRadius > 0.0f) {
        float dA = std::hypot(px - ax, py - ay);
        float dB = std::hypot(px - bx, py - by);
        if (dA <= handleRadius && dA <= dB) return ArrowHit::Tail;
        if (dB <= handleRadius) return ArrowHit::Tip;
    }

    if (checkCenterGrip && len >= 44.0f) {
        float mx = ax + dx * 0.44f;
        float my = ay + dy * 0.44f;
        if (std::hypot(px - mx, py - my) <= 12.0f) return ArrowHit::Body;
    }

    float t = ((px - ax) * dx + (py - ay) * dy) / (len * len);
    if (t < -0.05f || t > 1.05f) return ArrowHit::None;
    float tc = std::max(0.0f, std::min(1.0f, t));
    float cx = ax + dx * tc;
    float cy = ay + dy * tc;
    float dist = std::hypot(px - cx, py - cy);

    float w = (float)(ann.width < 1 ? 1 : ann.width);
    float headLen = std::min(len * 0.55f, 12.0f + w * 2.8f);
    float headHalf = headLen * 0.46f;
    float fromTip = (1.0f - tc) * len;
    float tol = std::max(9.0f, w * 1.2f + 5.0f);
    if (fromTip <= headLen && headLen > 1.0f) {
        float headW = headHalf * (fromTip / headLen) + 6.0f;
        if (headW > tol) tol = headW;
    }
    return (dist <= tol) ? ArrowHit::Body : ArrowHit::None;
}

RECT ArrowDirtyRect(const Ann& ann, POINT offset, int pad) {
    RECT r = NormalizePointRect(POINT{ann.a.x + offset.x, ann.a.y + offset.y},
                                POINT{ann.b.x + offset.x, ann.b.y + offset.y});
    int extra = pad + (ann.width > 0 ? ann.width * 3 : 6);
    InflateRect(&r, extra, extra);
    return r;
}

void DrawArrowControls(HDC dc, const Ann& ann, POINT offset, ArrowHit hoverHit, ArrowHit activeHit,
                       bool selected) {
    if (ann.type != AnnType::Arrow) return;
    float ax = (float)(ann.a.x + offset.x);
    float ay = (float)(ann.a.y + offset.y);
    float bx = (float)(ann.b.x + offset.x);
    float by = (float)(ann.b.y + offset.y);
    float dx = bx - ax;
    float dy = by - ay;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len < 2.0f) return;

    Gdiplus::Graphics g(dc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);

    auto drawCircleHandle = [&](float cx, float cy, float r, Gdiplus::Color fill,
                                Gdiplus::Color stroke, float strokeW) {
        Gdiplus::SolidBrush sh(Gdiplus::Color(44, 15, 23, 42));
        g.FillEllipse(&sh, cx - r - 0.8f, cy - r + 0.6f, (r + 0.8f) * 2.0f, (r + 0.8f) * 2.0f);
        Gdiplus::SolidBrush fb(fill);
        g.FillEllipse(&fb, cx - r, cy - r, r * 2.0f, r * 2.0f);
        Gdiplus::Pen sp(stroke, strokeW);
        g.DrawEllipse(&sp, cx - r, cy - r, r * 2.0f, r * 2.0f);
    };

    const Gdiplus::Color colAmber(255, 240, 144, 21);
    const Gdiplus::Color colAmberDark(255, 214, 120, 8);
    const Gdiplus::Color colAmberTint(255, 255, 244, 230);
    const Gdiplus::Color colBlue(255, 59, 130, 246);
    const Gdiplus::Color colBlueTint(255, 239, 246, 255);
    const Gdiplus::Color colWhite(255, 255, 255, 255);
    const Gdiplus::Color colInk(255, 52, 56, 64);

    if (!selected) {
        // 未选中箭头的轻量悬停提示，一眼可见可移动/可旋转
        bool tailHot = (hoverHit == ArrowHit::Tail);
        bool tipHot = (hoverHit == ArrowHit::Tip);
        drawCircleHandle(ax, ay, tailHot ? 6.5f : 5.2f,
                         tailHot ? colAmberTint : Gdiplus::Color(225, 255, 255, 255),
                         Gdiplus::Color(220, 240, 144, 21), 1.5f);
        drawCircleHandle(bx, by, tipHot ? 6.0f : 4.8f,
                         tipHot ? colBlueTint : Gdiplus::Color(225, 255, 255, 255),
                         Gdiplus::Color(210, 59, 130, 246), 1.5f);
        if (hoverHit == ArrowHit::Body && len >= 44.0f) {
            float mx = ax + dx * 0.44f;
            float my = ay + dy * 0.44f;
            drawCircleHandle(mx, my, 8.2f, colAmberTint, colAmber, 1.5f);
            Gdiplus::Pen cp(colAmberDark, 1.6f);
            cp.SetStartCap(Gdiplus::LineCapRound);
            cp.SetEndCap(Gdiplus::LineCapRound);
            g.DrawLine(&cp, mx - 4.0f, my, mx + 4.0f, my);
            g.DrawLine(&cp, mx, my - 4.0f, mx, my + 4.0f);
        }
        return;
    }

    // 正在旋转底部时，围绕箭头尖端绘制淡橙色虚线旋转轨道提示
    if (activeHit == ArrowHit::Tail && len >= 12.0f) {
        Gdiplus::Pen orbit(Gdiplus::Color(115, 240, 144, 21), 1.2f);
        orbit.SetDashStyle(Gdiplus::DashStyleDash);
        g.DrawEllipse(&orbit, bx - len, by - len, len * 2.0f, len * 2.0f);
    }

    // 1) 中部「+」四向移动柄（长度足够时显示；长度较短时仍可直接拖动箭身移动）
    if (len >= 44.0f) {
        float mx = ax + dx * 0.44f;
        float my = ay + dy * 0.44f;
        bool bodyActive = (activeHit == ArrowHit::Body);
        bool bodyHot = (hoverHit == ArrowHit::Body || bodyActive);
        float mr = bodyHot ? 9.5f : 8.5f;
        drawCircleHandle(mx, my, mr,
                         bodyActive ? colAmber : (bodyHot ? colAmberTint : colWhite), colAmber,
                         1.7f);

        Gdiplus::Color iconCol = bodyActive ? colWhite : (bodyHot ? colAmberDark : colInk);
        Gdiplus::Pen cp(iconCol, 1.55f);
        cp.SetStartCap(Gdiplus::LineCapRound);
        cp.SetEndCap(Gdiplus::LineCapRound);
        const float arm = 4.6f;
        const float tip = 1.6f;
        g.DrawLine(&cp, mx - arm, my, mx + arm, my);
        g.DrawLine(&cp, mx, my - arm, mx, my + arm);
        // 四向微箭头尖端，明确标识可上下左右移动
        g.DrawLine(&cp, mx - arm, my, mx - arm + tip, my - tip);
        g.DrawLine(&cp, mx - arm, my, mx - arm + tip, my + tip);
        g.DrawLine(&cp, mx + arm, my, mx + arm - tip, my - tip);
        g.DrawLine(&cp, mx + arm, my, mx + arm - tip, my + tip);
        g.DrawLine(&cp, mx, my - arm, mx - tip, my - arm + tip);
        g.DrawLine(&cp, mx, my - arm, mx + tip, my - arm + tip);
        g.DrawLine(&cp, mx, my + arm, mx - tip, my + arm - tip);
        g.DrawLine(&cp, mx, my + arm, mx + tip, my + arm - tip);
    }

    // 2) 底部（起点 a）旋转/拉伸圆柄（内嵌环形旋转箭头图标）
    {
        bool tailActive = (activeHit == ArrowHit::Tail);
        bool tailHot = (hoverHit == ArrowHit::Tail || tailActive);
        float tr = tailHot ? 8.5f : 7.5f;
        drawCircleHandle(ax, ay, tr,
                         tailActive ? colAmber : (tailHot ? colAmberTint : colWhite), colAmber,
                         1.8f);
        Gdiplus::Color arcCol = tailActive ? colWhite : (tailHot ? colAmberDark : colInk);
        Gdiplus::Pen ap(arcCol, 1.45f);
        ap.SetStartCap(Gdiplus::LineCapRound);
        ap.SetEndCap(Gdiplus::LineCapRound);
        float ar = 3.5f;
        g.DrawArc(&ap, ax - ar, ay - ar, ar * 2.0f, ar * 2.0f, 40.0f, 275.0f);
        // 弧线末端（315° / 右上方）的旋转小箭翼
        float ex = ax + ar * 0.707f;
        float ey = ay - ar * 0.707f;
        g.DrawLine(&ap, ex, ey, ex - 2.3f, ey);
        g.DrawLine(&ap, ex, ey, ex, ey - 2.3f);
    }

    // 3) 尖端（终点 b）指向调节圆柄
    {
        bool tipActive = (activeHit == ArrowHit::Tip);
        bool tipHot = (hoverHit == ArrowHit::Tip || tipActive);
        float br = tipHot ? 6.8f : 5.8f;
        drawCircleHandle(bx, by, br,
                         tipActive ? colBlue : (tipHot ? colBlueTint : colWhite), colBlue, 1.7f);
        Gdiplus::SolidBrush dot(tipActive ? colWhite : colBlue);
        g.FillEllipse(&dot, bx - 1.8f, by - 1.8f, 3.6f, 3.6f);
    }
}

void DrawAnnotations(HDC dc, const std::vector<Ann>& items, POINT offset) {
    for (const auto& it : items) {
        switch (it.type) {
        case AnnType::Rect: {
            RECT r = NormalizePointRect(it.a, it.b);
            int x = r.left + offset.x;
            int y = r.top + offset.y;
            int rw = r.right - r.left;
            int rh = r.bottom - r.top;
            if (rw > 0 && rh > 0) {
                Gdiplus::Graphics g(dc);
                g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
                g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
                Gdiplus::Pen pen(ToGdipColor(it.color), (Gdiplus::REAL)(it.width > 0 ? it.width : 2));
                pen.SetLineJoin(Gdiplus::LineJoinRound);
                g.DrawRectangle(&pen, (Gdiplus::REAL)x, (Gdiplus::REAL)y, (Gdiplus::REAL)rw,
                                (Gdiplus::REAL)rh);
            }
            break;
        }
        case AnnType::Arrow:
            DrawArrow(dc, POINT{it.a.x + offset.x, it.a.y + offset.y},
                      POINT{it.b.x + offset.x, it.b.y + offset.y}, it.width, it.color);
            break;
        case AnnType::Text: {
            int fsz = it.fontSize > 8 ? it.fontSize : 22;
            HFONT font = CreateFontW(-fsz, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                     DEFAULT_CHARSET, OUT_TT_PRECIS, CLIP_DEFAULT_PRECIS,
                                     CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Microsoft YaHei UI");
            HGDIOBJ of = SelectObject(dc, font);
            SetBkMode(dc, TRANSPARENT);
            RECT r{it.a.x + offset.x, it.a.y + offset.y, it.a.x + offset.x + 1200,
                   it.a.y + offset.y + 600};
            // 按文字亮度自适应浅/深描边阴影，保证白/黄/黑/彩色在任意背景上都清晰可读
            int lum = (GetRValue(it.color) * 299 + GetGValue(it.color) * 587 +
                       GetBValue(it.color) * 114) /
                      1000;
            COLORREF shadowCol = (lum < 60) ? RGB(240, 240, 245) : RGB(20, 20, 24);
            SetTextColor(dc, shadowCol);
            RECT sh = r;
            sh.left += 1;
            sh.top += 1;
            DrawTextW(dc, it.text.c_str(), -1, &sh,
                      DT_LEFT | DT_TOP | DT_NOCLIP | DT_WORDBREAK | DT_NOPREFIX);
            SetTextColor(dc, it.color);
            DrawTextW(dc, it.text.c_str(), -1, &r,
                      DT_LEFT | DT_TOP | DT_NOCLIP | DT_WORDBREAK | DT_NOPREFIX);
            SelectObject(dc, of);
            DeleteObject(font);
            break;
        }
        case AnnType::Mosaic: {
            if (!it.mosaicTiles.empty()) {
                int block = it.block < 2 ? 2 : it.block;
                bool hasClip =
                    (it.mosaicClip.right > it.mosaicClip.left &&
                     it.mosaicClip.bottom > it.mosaicClip.top);
                HBRUSH dcBrush = (HBRUSH)GetStockObject(DC_BRUSH);
                COLORREF oldBrushCol = GetDCBrushColor(dc);
                for (const auto& t : it.mosaicTiles) {
                    RECT raw{t.gx * block, t.gy * block, (t.gx + 1) * block, (t.gy + 1) * block};
                    RECT tr = raw;
                    if (hasClip && !IntersectRect(&tr, &raw, &it.mosaicClip)) continue;
                    OffsetRect(&tr, offset.x, offset.y);
                    SetDCBrushColor(dc, t.color);
                    FillRect(dc, &tr, dcBrush);
                }
                SetDCBrushColor(dc, oldBrushCol);
            } else {
                RECT r = NormalizePointRect(it.a, it.b);
                if (it.cached && !it.patch.empty()) {
                    HBITMAP bmp = nullptr;
                    HGDIOBJ old = nullptr;
                    HDC src = CreateBitmapDC(it.patch, bmp, old);
                    BitBlt(dc, r.left + offset.x, r.top + offset.y, it.patch.w, it.patch.h, src, 0,
                           0, SRCCOPY);
                    SelectObject(src, old);
                    DeleteDC(src);
                    DeleteObject(bmp);
                } else {
                    OffsetRect(&r, offset.x, offset.y);
                    HBRUSH br = CreateSolidBrush(RGB(120, 120, 120));
                    FillRect(dc, &r, br);
                    DeleteObject(br);
                }
            }
            break;
        }
        }
    }
}

Bitmap32 RenderSelectionFromCrop(const Bitmap32& baseCrop, RECT sel, const std::vector<Ann>& items) {
    Bitmap32 out = baseCrop;
    if (out.empty()) return out;

    // 兼容旧矩形马赛克（若马赛克条目尚未预采样网格块，则直接作用在底图上）；
    // 新涂抹式马赛克自带 mosaicTiles，随 DrawAnnotations 按真实绘制层级一并合成
    for (const auto& it : items) {
        if (it.type != AnnType::Mosaic || !it.mosaicTiles.empty()) continue;
        RECT r = NormalizePointRect(it.a, it.b);
        RECT local{r.left - sel.left, r.top - sel.top, r.right - sel.left, r.bottom - sel.top};
        ApplyMosaic(out, local, it.block);
    }

    BITMAPINFO bi = {};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = out.w;
    bi.bmiHeader.biHeight = -out.h;
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    HDC screen = GetDC(NULL);
    HDC dc = CreateCompatibleDC(screen);
    void* bits = nullptr;
    HBITMAP dib = CreateDIBSection(screen, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    if (dib && bits) {
        memcpy(bits, out.px.data(), out.px.size() * 4);
        HGDIOBJ old = SelectObject(dc, dib);
        DrawAnnotations(dc, items, POINT{-sel.left, -sel.top});
        GdiFlush();
        memcpy(out.px.data(), bits, out.px.size() * 4);
        SelectObject(dc, old);
    }
    if (dib) DeleteObject(dib);
    DeleteDC(dc);
    ReleaseDC(NULL, screen);

    // 保 alpha 不透明
    for (auto& p : out.px) p |= 0xFF000000u;
    return out;
}

Bitmap32 RenderSelection(const Bitmap32& shot, RECT sel, const std::vector<Ann>& items) {
    return RenderSelectionFromCrop(CropBitmap(shot, sel), sel, items);
}