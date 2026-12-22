// Telrei: shared drawing helpers and themed controls for the Telrei softphone.
// Part of a modified MicroSIP (GPL v2).

#include "stdafx.h"
#include "telrei_theme.h"
#include <math.h>
#pragma comment(lib, "gdiplus.lib")

static HWND g_telreiRoot = NULL;   // main window
static HWND g_telreiLogo = NULL;   // logo strip above the tabs
static HWND g_telreiCall = NULL;   // call button (blue glow)
static HWND g_telreiEnd = NULL;    // end button (red glow)

void TelreiGpStart()
{
    static ULONG_PTR token = 0;
    if (!token) {
        Gdiplus::GdiplusStartupInput input;
        Gdiplus::GdiplusStartup(&token, &input, NULL);
    }
}

Gdiplus::Color TelreiGpColor(COLORREF c, BYTE alpha)
{
    return Gdiplus::Color(alpha, GetRValue(c), GetGValue(c), GetBValue(c));
}

HFONT TelreiFont(int pixelHeight, int weight)
{
    struct Entry { int px; int weight; HFONT font; };
    static Entry cache[16];
    static int count = 0;
    for (int i = 0; i < count; i++) {
        if (cache[i].px == pixelHeight && cache[i].weight == weight) {
            return cache[i].font;
        }
    }
    LOGFONT lf;
    memset(&lf, 0, sizeof(lf));
    lf.lfHeight = -pixelHeight;
    lf.lfWeight = weight;
    lf.lfCharSet = DEFAULT_CHARSET;
    lf.lfQuality = CLEARTYPE_QUALITY;
    _tcscpy_s(lf.lfFaceName, LF_FACESIZE, _T("Segoe UI"));
    HFONT font = ::CreateFontIndirect(&lf);
    if (count < 16) {
        cache[count].px = pixelHeight;
        cache[count].weight = weight;
        cache[count].font = font;
        count++;
    }
    return font;
}

void TelreiDrawGlyph(HDC hdc, const RECT& rc, wchar_t glyph, float sizePx, COLORREF color)
{
    TelreiGpStart();
    Gdiplus::Graphics g(hdc);
    g.SetTextRenderingHint(Gdiplus::TextRenderingHintAntiAliasGridFit);
    static const wchar_t* faces[] = { L"Segoe Fluent Icons", L"Segoe MDL2 Assets" };
    for (int i = 0; i < 2; i++) {
        Gdiplus::FontFamily family(faces[i]);
        if (family.GetLastStatus() != Gdiplus::Ok) {
            continue;
        }
        Gdiplus::Font font(&family, sizePx, Gdiplus::FontStyleRegular, Gdiplus::UnitPixel);
        if (font.GetLastStatus() != Gdiplus::Ok) {
            continue;
        }
        Gdiplus::StringFormat fmt;
        fmt.SetAlignment(Gdiplus::StringAlignmentCenter);
        fmt.SetLineAlignment(Gdiplus::StringAlignmentCenter);
        Gdiplus::SolidBrush brush(TelreiGpColor(color));
        Gdiplus::RectF r((Gdiplus::REAL)rc.left, (Gdiplus::REAL)rc.top, (Gdiplus::REAL)(rc.right - rc.left), (Gdiplus::REAL)(rc.bottom - rc.top));
        wchar_t text[2] = { glyph, 0 };
        g.DrawString(text, 1, &font, r, &fmt, &brush);
        return;
    }
}

static void TelreiPillPath(Gdiplus::GraphicsPath& path, float x, float y, float w, float h)
{
    float d = h;
    if (d > w) d = w;
    path.AddArc(x, y, d, d, 90, 180);
    path.AddArc(x + w - d, y, d, d, 270, 180);
    path.CloseFigure();
}

void TelreiFillPill(Gdiplus::Graphics& g, float x, float y, float w, float h, COLORREF color)
{
    Gdiplus::GraphicsPath path;
    TelreiPillPath(path, x, y, w, h);
    Gdiplus::SolidBrush brush(TelreiGpColor(color));
    g.FillPath(&brush, &path);
}

void TelreiFillPillGradient(Gdiplus::Graphics& g, float x, float y, float w, float h, COLORREF top, COLORREF bottom)
{
    Gdiplus::GraphicsPath path;
    TelreiPillPath(path, x, y, w, h);
    Gdiplus::LinearGradientBrush brush(Gdiplus::PointF(0.0f, y - 1.0f), Gdiplus::PointF(0.0f, y + h + 1.0f), TelreiGpColor(top), TelreiGpColor(bottom));
    g.FillPath(&brush, &path);
}

// Small line icons, centered on (cx, cy), about "size" pixels wide
void TelreiDrawSmallIcon(Gdiplus::Graphics& g, UINT icon, float cx, float cy, float size, COLORREF color)
{
    float stroke = size / 8.5f;
    if (stroke < 1.2f) stroke = 1.2f;
    Gdiplus::Pen pen(TelreiGpColor(color), stroke);
    pen.SetStartCap(Gdiplus::LineCapRound);
    pen.SetEndCap(Gdiplus::LineCapRound);
    pen.SetLineJoin(Gdiplus::LineJoinRound);
    float s = size;
    switch (icon) {
    case TELREI_ICON_VOICEMAIL: {
        // two rings joined by a line
        float r = s * 0.22f;
        float lx = cx - s / 2 + r;
        float rx = cx + s / 2 - r;
        g.DrawEllipse(&pen, lx - r, cy - r, r * 2, r * 2);
        g.DrawEllipse(&pen, rx - r, cy - r, r * 2, r * 2);
        g.DrawLine(&pen, lx, cy + r, rx, cy + r);
        break;
    }
    case TELREI_ICON_TRANSFER: {
        // two arrows, one each way
        float hw = s / 2, dy = s * 0.27f, ah = s * 0.19f;
        g.DrawLine(&pen, cx - hw, cy - dy, cx + hw, cy - dy);
        g.DrawLine(&pen, cx + hw - ah, cy - dy - ah, cx + hw, cy - dy);
        g.DrawLine(&pen, cx + hw - ah, cy - dy + ah, cx + hw, cy - dy);
        g.DrawLine(&pen, cx - hw, cy + dy, cx + hw, cy + dy);
        g.DrawLine(&pen, cx - hw + ah, cy + dy - ah, cx - hw, cy + dy);
        g.DrawLine(&pen, cx - hw + ah, cy + dy + ah, cx - hw, cy + dy);
        break;
    }
    case TELREI_ICON_DND: {
        // circle with a bar
        g.DrawEllipse(&pen, cx - s / 2, cy - s / 2, s, s);
        g.DrawLine(&pen, cx - s * 0.24f, cy, cx + s * 0.24f, cy);
        break;
    }
    case TELREI_ICON_CONF: {
        // two people
        float hr = s * 0.16f;
        float x1 = cx - s * 0.24f, x2 = cx + s * 0.24f;
        float hy = cy - s * 0.22f;
        g.DrawEllipse(&pen, x1 - hr, hy - hr, hr * 2, hr * 2);
        g.DrawEllipse(&pen, x2 - hr, hy - hr, hr * 2, hr * 2);
        float bw = s * 0.46f;
        g.DrawArc(&pen, x1 - bw / 2, cy + s * 0.10f, bw, bw, 180.0f, 180.0f);
        g.DrawArc(&pen, x2 - bw / 2, cy + s * 0.10f, bw, bw, 180.0f, 180.0f);
        break;
    }
    case TELREI_ICON_REC: {
        // ring with a dot
        g.DrawEllipse(&pen, cx - s / 2, cy - s / 2, s, s);
        Gdiplus::SolidBrush dot(TelreiGpColor(color));
        float r = s * 0.22f;
        g.FillEllipse(&dot, cx - r, cy - r, r * 2, r * 2);
        break;
    }
    case TELREI_ICON_MSG: {
        // chat bubble
        float w = s, h = s * 0.70f, r = h * 0.30f;
        float bx = cx - w / 2, by = cy - h / 2 - s * 0.08f;
        Gdiplus::GraphicsPath path;
        path.AddArc(bx, by, r * 2, r * 2, 180.0f, 90.0f);
        path.AddArc(bx + w - r * 2, by, r * 2, r * 2, 270.0f, 90.0f);
        path.AddArc(bx + w - r * 2, by + h - r * 2, r * 2, r * 2, 0.0f, 90.0f);
        path.AddLine(bx + w * 0.46f, by + h, bx + w * 0.22f, by + h + s * 0.22f);
        path.AddLine(bx + w * 0.22f, by + h + s * 0.22f, bx + w * 0.26f, by + h);
        path.AddArc(bx, by + h - r * 2, r * 2, r * 2, 90.0f, 90.0f);
        path.CloseFigure();
        g.DrawPath(&pen, &path);
        break;
    }
    }
}

void TelreiDrawVoicemail(HDC hdc, const RECT& rc, float size, COLORREF color)
{
    TelreiGpStart();
    Gdiplus::Graphics g(hdc);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
    TelreiDrawSmallIcon(g, TELREI_ICON_VOICEMAIL, (rc.left + rc.right) / 2.0f, (rc.top + rc.bottom) / 2.0f, size, color);
}

//------------------------------------------------------------------ main window background
void TelreiSetRoot(HWND root)
{
    g_telreiRoot = root;
}

void TelreiSetGlowButtons(HWND call, HWND end)
{
    g_telreiCall = call;
    g_telreiEnd = end;
}

static void TelreiRadial(Gdiplus::Graphics& g, float cx, float cy, float r, COLORREF color, BYTE alpha)
{
    Gdiplus::GraphicsPath path;
    path.AddEllipse(cx - r, cy - r, r * 2, r * 2);
    Gdiplus::PathGradientBrush brush(&path);
    brush.SetCenterPoint(Gdiplus::PointF(cx, cy));
    brush.SetCenterColor(TelreiGpColor(color, alpha));
    Gdiplus::Color edge[1] = { TelreiGpColor(color, 0) };
    INT count = 1;
    brush.SetSurroundColors(edge, &count);
    g.FillPath(&brush, &path);
}

// Where the glow around the call / end button goes, in main window coordinates
static bool TelreiGlow(HWND root, float& cx, float& cy, float& radius, COLORREF& color, BYTE& alpha)
{
    HWND btn = NULL;
    if (g_telreiEnd && ::IsWindow(g_telreiEnd) && ::IsWindowVisible(g_telreiEnd)) {
        btn = g_telreiEnd;
        color = TELREI_END;
    }
    else if (g_telreiCall && ::IsWindow(g_telreiCall) && ::IsWindowVisible(g_telreiCall)) {
        btn = g_telreiCall;
        color = TELREI_BLUE;
    }
    if (!btn) {
        return false;
    }
    RECT rb;
    ::GetClientRect(btn, &rb);
    POINT c = { rb.right / 2, rb.bottom / 2 };
    ::MapWindowPoints(btn, root, &c, 1);
    float d = (float)(rb.right < rb.bottom ? rb.right : rb.bottom);
    cx = (float)c.x;
    cy = (float)c.y;
    radius = d * 0.92f;
    if (btn == g_telreiEnd) {
        alpha = 150;
    }
    else {
        alpha = ::IsWindowEnabled(btn) ? 205 : 100;
    }
    return true;
}

// Background of the main window: navy that gets darker toward the bottom, a soft light
// behind the logo and a glow around the call button. Every control of the main window
// paints its own background with this, so the pieces line up.
void TelreiPaintBackground(HDC hdc, HWND hwnd, const RECT& rc)
{
    HWND root = hwnd ? ::GetAncestor(hwnd, GA_ROOT) : NULL;
    RECT rr = { 0, 0, 0, 0 };
    if (root) {
        ::GetClientRect(root, &rr);
    }
    if (!root || root != g_telreiRoot || rr.right < 2 || rr.bottom < 2) {
        COLORREF old = ::SetBkColor(hdc, TELREI_NAVY);
        ::ExtTextOut(hdc, 0, 0, ETO_OPAQUE, &rc, NULL, 0, NULL);
        ::SetBkColor(hdc, old);
        return;
    }
    POINT off = { 0, 0 };
    if (hwnd != root) {
        ::MapWindowPoints(hwnd, root, &off, 1);
    }
    float W = (float)rr.right;
    float H = (float)rr.bottom;
    float ox = (float)off.x;
    float oy = (float)off.y;
    int dpi = ::GetDeviceCaps(hdc, LOGPIXELSY);
    TelreiGpStart();
    Gdiplus::Graphics g(hdc);
    Gdiplus::RectF area((Gdiplus::REAL)rc.left, (Gdiplus::REAL)rc.top, (Gdiplus::REAL)(rc.right - rc.left), (Gdiplus::REAL)(rc.bottom - rc.top));
    g.SetClip(area);
    {
        Gdiplus::LinearGradientBrush fade(Gdiplus::PointF(0.0f, -oy - 1.0f), Gdiplus::PointF(0.0f, H - oy + 1.0f), TelreiGpColor(TELREI_NAVY), TelreiGpColor(TELREI_BG_BOTTOM));
        g.FillRectangle(&fade, area.X - 1.0f, area.Y - 1.0f, area.Width + 2.0f, area.Height + 2.0f);
    }
    // soft light behind the logo
    {
        float r = (float)MulDiv(150, dpi, 96);
        float lx = W / 2.0f - ox;
        float ly = (float)MulDiv(38, dpi, 96) - oy;
        if (ly + r > area.Y && ly - r < area.Y + area.Height) {
            TelreiRadial(g, lx, ly, r, TELREI_BLUE, 36);
        }
    }
    // glow around the call button
    {
        float cx = 0, cy = 0, r = 0;
        COLORREF color = TELREI_BLUE;
        BYTE alpha = 0;
        if (TelreiGlow(root, cx, cy, r, color, alpha)) {
            cx -= ox;
            cy -= oy;
            if (cy + r > area.Y && cy - r < area.Y + area.Height && cx + r > area.X && cx - r < area.X + area.Width) {
                TelreiRadial(g, cx, cy, r, color, alpha);
            }
        }
    }
}

void TelreiGlowChanged()
{
    if (!g_telreiCall || !::IsWindow(g_telreiCall)) {
        return;
    }
    HWND parent = ::GetParent(g_telreiCall);
    if (!parent) {
        return;
    }
    RECT rb;
    ::GetWindowRect(g_telreiCall, &rb);
    int grow = rb.bottom - rb.top;
    ::InflateRect(&rb, grow, grow);
    ::MapWindowPoints(NULL, parent, (LPPOINT)&rb, 2);
    ::RedrawWindow(parent, &rb, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

void TelreiLayoutChanged()
{
    if (!g_telreiRoot || !::IsWindow(g_telreiRoot)) {
        return;
    }
    if (g_telreiLogo && ::IsWindow(g_telreiLogo)) {
        RECT rr, lr;
        ::GetClientRect(g_telreiRoot, &rr);
        ::GetWindowRect(g_telreiLogo, &lr);
        if (rr.right > 0) {
            ::SetWindowPos(g_telreiLogo, NULL, 0, 0, rr.right, lr.bottom - lr.top, SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
        }
    }
    ::RedrawWindow(g_telreiRoot, NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

//------------------------------------------------------------------ round buttons
// The lit navy circle used by the keypad and the round buttons: soft shadow, face that
// is lighter at the top, and a thin rim.
void TelreiDrawKeyFace(Gdiplus::Graphics& g, float cx, float cy, float d, UINT state)
{
    float r = d / 2.0f;
    bool disabled = (state & TELREI_BS_DISABLED) != 0;
    bool blue = !disabled && (state & (TELREI_BS_PRESSED | TELREI_BS_ACTIVE)) != 0;
    bool hot = !disabled && (state & TELREI_BS_HOT) != 0;
    float k = d / 54.0f;
    if (k < 0.6f) k = 0.6f;
    if (!disabled) {
        static const BYTE alphas[3] = { 46, 26, 12 };
        for (int i = 0; i < 3; i++) {
            float grow = (0.4f + 0.5f * i) * k;
            float dy = (1.4f + 1.0f * i) * k;
            Gdiplus::SolidBrush shadow(Gdiplus::Color(alphas[i], 0, 0, 0));
            g.FillEllipse(&shadow, cx - r - grow, cy - r - grow + dy, d + grow * 2, d + grow * 2);
        }
    }
    COLORREF top, bottom;
    if (blue) {
        top = RGB(88, 186, 255);
        bottom = RGB(26, 122, 236);
    }
    else if (hot) {
        top = RGB(54, 84, 146);
        bottom = RGB(25, 46, 98);
    }
    else if (disabled) {
        top = RGB(24, 42, 82);
        bottom = RGB(14, 28, 62);
    }
    else {
        top = RGB(40, 64, 116);
        bottom = RGB(17, 33, 72);
    }
    {
        Gdiplus::LinearGradientBrush face(Gdiplus::PointF(0.0f, cy - r - 1.0f), Gdiplus::PointF(0.0f, cy + r + 1.0f), TelreiGpColor(top), TelreiGpColor(bottom));
        g.FillEllipse(&face, cx - r, cy - r, d, d);
    }
    {
        BYTE a1 = (BYTE)(blue ? 210 : (disabled ? 70 : 150));
        BYTE a2 = (BYTE)(blue ? 110 : (disabled ? 40 : 80));
        COLORREF c1 = blue ? RGB(200, 232, 255) : RGB(130, 170, 240);
        COLORREF c2 = blue ? RGB(70, 160, 250) : RGB(52, 84, 146);
        Gdiplus::LinearGradientBrush rim(Gdiplus::PointF(0.0f, cy - r - 1.0f), Gdiplus::PointF(0.0f, cy + r + 1.0f), TelreiGpColor(c1, a1), TelreiGpColor(c2, a2));
        Gdiplus::Pen pen(&rim, 1.0f);
        g.DrawEllipse(&pen, cx - r + 0.5f, cy - r + 0.5f, d - 1.0f, d - 1.0f);
    }
}

// A complete round button (background, face, icon), drawn off screen first so it never flickers.
// icon: TELREI_ICON_* or a glyph code from the Windows icon font. badge: small red dot (new voicemail).
void TelreiDrawRoundButton(HDC hdcTarget, HWND hwnd, const RECT& rcItem, UINT state, UINT icon, bool badge)
{
    int w = rcItem.right - rcItem.left;
    int h = rcItem.bottom - rcItem.top;
    if (w <= 0 || h <= 0) {
        return;
    }
    HDC hdc = ::CreateCompatibleDC(hdcTarget);
    HBITMAP bmp = ::CreateCompatibleBitmap(hdcTarget, w, h);
    HGDIOBJ oldBmp = ::SelectObject(hdc, bmp);
    RECT rc = { 0, 0, w, h };
    TelreiPaintBackground(hdc, hwnd, rc);
    int dpi = ::GetDeviceCaps(hdc, LOGPIXELSY);
    float gap = (float)MulDiv(2, dpi, 96);
    float d = (float)(w < h ? w : h) - gap * 2;
    float cx = w / 2.0f;
    float cy = h / 2.0f - (float)MulDiv(1, dpi, 96);
    COLORREF fg = (state & TELREI_BS_DISABLED) ? RGB(104, 124, 168) : RGB(234, 240, 252);
    if (d > 4) {
        {
            Gdiplus::Graphics g(hdc);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
            TelreiDrawKeyFace(g, cx, cy, d, state);
            if (icon == TELREI_ICON_VOICEMAIL) {
                TelreiDrawSmallIcon(g, icon, cx, cy, d * 0.50f, fg);
            }
            else if (icon > TELREI_ICON_NONE && icon < 0x100) {
                TelreiDrawSmallIcon(g, icon, cx, cy, d * 0.40f, fg);
            }
            if (badge) {
                float br = d * 0.13f;
                Gdiplus::SolidBrush red(TelreiGpColor(TELREI_RED));
                g.FillEllipse(&red, cx + d * 0.30f - br, cy - d * 0.30f - br, br * 2, br * 2);
            }
        }
        if (icon >= 0x100) {
            RECT rg = { (LONG)(cx - d / 2), (LONG)(cy - d / 2), (LONG)(cx + d / 2), (LONG)(cy + d / 2) };
            TelreiDrawGlyph(hdc, rg, (wchar_t)icon, d * 0.42f, fg);
        }
    }
    ::BitBlt(hdcTarget, rcItem.left, rcItem.top, w, h, hdc, 0, 0, SRCCOPY);
    ::SelectObject(hdc, oldBmp);
    ::DeleteObject(bmp);
    ::DeleteDC(hdc);
}

//------------------------------------------------------------------ gear button
void CTelreiMenuButton::DrawItem(LPDRAWITEMSTRUCT d)
{
    CRect r(d->rcItem);
    bool pressed = (d->itemState & ODS_SELECTED) != 0;
    TelreiPaintBackground(d->hDC, d->hwndItem, r);
    if (pressed) {
        TelreiGpStart();
        Gdiplus::Graphics g(d->hDC);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        float s = (float)min(r.Width(), r.Height());
        Gdiplus::SolidBrush b(TelreiGpColor(TELREI_KEY_HOVER));
        g.FillEllipse(&b, r.left + (r.Width() - s) / 2.0f, r.top + (r.Height() - s) / 2.0f, s - 1, s - 1);
    }
    TelreiDrawGlyph(d->hDC, r, TELREI_GLYPH_GEAR, r.Height() * 0.64f, RGB(206, 219, 242));
}

//------------------------------------------------------------------ pill tabs
BEGIN_MESSAGE_MAP(CTelreiTabCtrl, CTabCtrl)
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

BOOL CTelreiTabCtrl::OnEraseBkgnd(CDC* /*pDC*/)
{
    return TRUE;
}

void CTelreiTabCtrl::OnPaint()
{
    CPaintDC pdc(this);
    CRect rc;
    GetClientRect(&rc);
    if (rc.IsRectEmpty()) {
        return;
    }
    CDC mem;
    mem.CreateCompatibleDC(&pdc);
    CBitmap bmp;
    bmp.CreateCompatibleBitmap(&pdc, rc.Width(), rc.Height());
    CBitmap* oldBmp = mem.SelectObject(&bmp);
    TelreiPaintBackground(mem.m_hDC, m_hWnd, rc);

    int n = GetItemCount();
    int sel = GetCurSel();
    if (n > 0) {
        int dpi = mem.GetDeviceCaps(LOGPIXELSY);
        int pad = MulDiv(3, dpi, 96);
        float top = (float)(rc.top + pad);
        float h = (float)(rc.Height() - pad * 2);
        float gapx = (float)MulDiv(6, dpi, 96);
        {
            // each tab is a pill; the selected one is lit blue
            Gdiplus::Graphics g(mem.m_hDC);
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
            for (int i = 0; i < n; i++) {
                CRect it;
                GetItemRect(i, &it);
                float x = (float)it.left + gapx / 2;
                float w = (float)it.Width() - gapx;
                if (i == sel) {
                    TelreiFillPillGradient(g, x, top, w, h, RGB(84, 182, 255), RGB(28, 124, 238));
                    Gdiplus::Pen shine(Gdiplus::Color(70, 255, 255, 255), 1.0f);
                    g.DrawLine(&shine, x + h / 2, top + 1.0f, x + w - h / 2, top + 1.0f);
                }
                else {
                    TelreiFillPill(g, x, top, w, h, RGB(60, 92, 156));
                    TelreiFillPill(g, x + 1.0f, top + 1.0f, w - 2.0f, h - 2.0f, RGB(18, 38, 80));
                }
            }
        }
        mem.SetBkMode(TRANSPARENT);
        for (int i = 0; i < n; i++) {
            TCHAR label[128] = { 0 };
            TCITEM tci;
            memset(&tci, 0, sizeof(tci));
            tci.mask = TCIF_TEXT;
            tci.pszText = label;
            tci.cchTextMax = _countof(label);
            if (!GetItem(i, &tci)) {
                continue;
            }
            CRect it;
            GetItemRect(i, &it);
            it.top = (LONG)top;
            it.bottom = (LONG)(top + h);
            HGDIOBJ oldFont = ::SelectObject(mem.m_hDC, TelreiFont(MulDiv(12, dpi, 96), i == sel ? FW_SEMIBOLD : FW_NORMAL));
            mem.SetTextColor(i == sel ? RGB(255, 255, 255) : RGB(206, 219, 242));
            mem.DrawText(label, -1, &it, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS | DT_NOPREFIX);
            ::SelectObject(mem.m_hDC, oldFont);
        }
    }
    pdc.BitBlt(0, 0, rc.Width(), rc.Height(), &mem, 0, 0, SRCCOPY);
    mem.SelectObject(oldBmp);
}

//------------------------------------------------------------------ number display
BEGIN_MESSAGE_MAP(CTelreiNumberCombo, CComboBox)
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

BOOL CTelreiNumberCombo::OnEraseBkgnd(CDC* /*pDC*/)
{
    return TRUE;
}

void CTelreiNumberCombo::OnPaint()
{
    CPaintDC dc(this);
    CRect rc;
    GetClientRect(&rc);
    // keep the typed number (edit box) untouched
    CWnd* edit = GetWindow(GW_CHILD);
    if (edit && edit->IsWindowVisible()) {
        CRect re;
        edit->GetWindowRect(&re);
        ScreenToClient(&re);
        dc.ExcludeClipRect(&re);
    }
    TelreiPaintBackground(dc.m_hDC, m_hWnd, rc);
    int dpi = dc.GetDeviceCaps(LOGPIXELSY);
    TelreiGpStart();
    Gdiplus::Graphics g(dc.m_hDC);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
    // glass panel behind the number
    {
        float r = (float)MulDiv(8, dpi, 96);
        float x = 0.5f, y = 0.5f, w = rc.Width() - 1.0f, h = rc.Height() - 1.0f;
        Gdiplus::GraphicsPath path;
        path.AddArc(x, y, r * 2, r * 2, 180.0f, 90.0f);
        path.AddArc(x + w - r * 2, y, r * 2, r * 2, 270.0f, 90.0f);
        path.AddArc(x + w - r * 2, y + h - r * 2, r * 2, r * 2, 0.0f, 90.0f);
        path.AddArc(x, y + h - r * 2, r * 2, r * 2, 90.0f, 90.0f);
        path.CloseFigure();
        Gdiplus::SolidBrush glass(TelreiGpColor(TELREI_GLASS));
        g.FillPath(&glass, &path);
        Gdiplus::Pen edge(TelreiGpColor(TELREI_GLASS_EDGE, 170), 1.0f);
        g.DrawPath(&edge, &path);
        Gdiplus::Pen shine(Gdiplus::Color(40, 255, 255, 255), 1.0f);
        g.DrawLine(&shine, x + r, y + 1.0f, x + w - r, y + 1.0f);
    }
    // small chevron where the dropdown arrow was (call history)
    {
        int aw = GetSystemMetrics(SM_CXVSCROLL);
        float cx = rc.right - aw / 2.0f - (float)MulDiv(3, dpi, 96);
        float cy = rc.top + rc.Height() / 2.0f;
        float s = (float)MulDiv(4, dpi, 96);
        Gdiplus::Pen pen(TelreiGpColor(TELREI_LETTERS), 1.5f);
        pen.SetLineJoin(Gdiplus::LineJoinRound);
        Gdiplus::PointF pts[3] = { Gdiplus::PointF(cx - s, cy - s / 2), Gdiplus::PointF(cx, cy + s / 2), Gdiplus::PointF(cx + s, cy - s / 2) };
        g.DrawLines(&pen, pts, 3);
    }
}

//------------------------------------------------------------------ logo above the tabs
// The logo bitmap has the navy color baked in. Turn that navy into transparency once,
// so the logo sits cleanly on the faded background.
static Gdiplus::Bitmap* TelreiLogoBitmap()
{
    static Gdiplus::Bitmap* logo = NULL;
    static bool tried = false;
    if (tried) {
        return logo;
    }
    tried = true;
    TelreiGpStart();
    HBITMAP hBmp = (HBITMAP)::LoadImage(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDB_TELREI_LOGO_200), IMAGE_BITMAP, 0, 0, LR_CREATEDIBSECTION);
    if (!hBmp) {
        return NULL;
    }
    BITMAP bm;
    memset(&bm, 0, sizeof(bm));
    ::GetObject(hBmp, sizeof(bm), &bm);
    int w = bm.bmWidth;
    int h = bm.bmHeight;
    if (w > 0 && h > 0) {
        BITMAPINFO bi;
        memset(&bi, 0, sizeof(bi));
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = w;
        bi.bmiHeader.biHeight = -h; // top down
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        DWORD* px = new DWORD[(size_t)w * (size_t)h];
        HDC screen = ::GetDC(NULL);
        int got = ::GetDIBits(screen, hBmp, 0, (UINT)h, px, &bi, DIB_RGB_COLORS);
        ::ReleaseDC(NULL, screen);
        if (got == h) {
            Gdiplus::Bitmap* bmp = new Gdiplus::Bitmap(w, h, PixelFormat32bppARGB);
            Gdiplus::BitmapData data;
            Gdiplus::Rect lock(0, 0, w, h);
            if (bmp->LockBits(&lock, Gdiplus::ImageLockModeWrite, PixelFormat32bppARGB, &data) == Gdiplus::Ok) {
                const float nr = (float)GetRValue(TELREI_NAVY), ng = (float)GetGValue(TELREI_NAVY), nb = (float)GetBValue(TELREI_NAVY);
                for (int y = 0; y < h; y++) {
                    DWORD* row = (DWORD*)((BYTE*)data.Scan0 + y * data.Stride);
                    for (int x = 0; x < w; x++) {
                        DWORD p = px[y * w + x];
                        float b = (float)(p & 0xFF);
                        float gch = (float)((p >> 8) & 0xFF);
                        float r = (float)((p >> 16) & 0xFF);
                        float dist = sqrtf((r - nr) * (r - nr) + (gch - ng) * (gch - ng) + (b - nb) * (b - nb));
                        float a = dist / 140.0f;
                        if (a > 1.0f) a = 1.0f;
                        if (a < 0.02f) {
                            row[x] = 0;
                            continue;
                        }
                        float fr = (r - nr * (1.0f - a)) / a;
                        float fg = (gch - ng * (1.0f - a)) / a;
                        float fb = (b - nb * (1.0f - a)) / a;
                        if (fr < 0) fr = 0;
                        if (fr > 255) fr = 255;
                        if (fg < 0) fg = 0;
                        if (fg > 255) fg = 255;
                        if (fb < 0) fb = 0;
                        if (fb > 255) fb = 255;
                        row[x] = ((DWORD)(a * 255.0f) << 24) | ((DWORD)fr << 16) | ((DWORD)fg << 8) | (DWORD)fb;
                    }
                }
                bmp->UnlockBits(&data);
                logo = bmp;
            }
            else {
                delete bmp;
            }
        }
        delete[] px;
    }
    ::DeleteObject(hBmp);
    return logo;
}

class CTelreiLogoWnd : public CWnd
{
protected:
    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC*) { return TRUE; }
    virtual void PostNcDestroy() { delete this; }
    DECLARE_MESSAGE_MAP()
};

BEGIN_MESSAGE_MAP(CTelreiLogoWnd, CWnd)
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()

void CTelreiLogoWnd::OnPaint()
{
    CPaintDC dc(this);
    CRect cr;
    GetClientRect(&cr);
    if (cr.IsRectEmpty()) {
        return;
    }
    CDC mem;
    mem.CreateCompatibleDC(&dc);
    CBitmap bmp;
    bmp.CreateCompatibleBitmap(&dc, cr.Width(), cr.Height());
    CBitmap* oldBmp = mem.SelectObject(&bmp);
    TelreiPaintBackground(mem.m_hDC, m_hWnd, cr);
    Gdiplus::Bitmap* logo = TelreiLogoBitmap();
    if (logo && logo->GetHeight() > 0) {
        int dpi = mem.GetDeviceCaps(LOGPIXELSY);
        // space above and below the logo
        int padTop = MulDiv(13, dpi, 96);
        int padBottom = MulDiv(11, dpi, 96);
        int room = cr.Height() - padTop - padBottom;
        int h = room;
        int maxH = MulDiv(56, dpi, 96);
        if (h > maxH) h = maxH;
        if (h >= 8) {
            int w = MulDiv((int)logo->GetWidth(), h, (int)logo->GetHeight());
            int x = (cr.Width() - w) / 2;
            int y = padTop + (room - h) / 2;
            Gdiplus::Graphics g(mem.m_hDC);
            g.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
            g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
            Gdiplus::ImageAttributes attr;
            attr.SetWrapMode(Gdiplus::WrapModeTileFlipXY);
            g.DrawImage(logo, Gdiplus::Rect(x, y, w, h), 0, 0, (INT)logo->GetWidth(), (INT)logo->GetHeight(), Gdiplus::UnitPixel, &attr);
        }
    }
    dc.BitBlt(0, 0, cr.Width(), cr.Height(), &mem, 0, 0, SRCCOPY);
    mem.SelectObject(oldBmp);
}

// Creates the logo strip at the top of the main window (above the tabs)
HWND TelreiCreateLogo(CWnd* parent, const RECT& rc)
{
    CTelreiLogoWnd* wnd = new CTelreiLogoWnd();
    LPCTSTR cls = AfxRegisterWndClass(CS_HREDRAW | CS_VREDRAW, ::LoadCursor(NULL, IDC_ARROW));
    if (!wnd->CreateEx(0, cls, _T(""), WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS, rc, parent, 0)) {
        return NULL;
    }
    g_telreiLogo = wnd->m_hWnd;
    return wnd->m_hWnd;
}
