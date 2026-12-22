/*
 * Copyright (C) 2011-2026 MicroSIP (http://www.microsip.org)
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#include "stdafx.h"
#include "StatusBar.h"   
#include "global.h"
#include "telrei_theme.h"

BEGIN_MESSAGE_MAP(StatusBar, CStatusBar)
    //{{AFX_MSG_MAP(StatusBar)   
    ON_MESSAGE(WM_IDLEUPDATECMDUI, OnIdleUpdateCmdUI)
    ON_WM_LBUTTONUP()
    ON_WM_MOUSEMOVE()
    ON_MESSAGE(SB_GETTEXTW, OnGetText)
    ON_WM_ERASEBKGND()
    //}}AFX_MSG_MAP   
END_MESSAGE_MAP()

LRESULT StatusBar::OnIdleUpdateCmdUI(WPARAM wParam, LPARAM lParam)
{
    if (IsWindowVisible())
    {
        CFrameWnd* pParent = (CFrameWnd*)GetParent();
        if (pParent)
            OnUpdateCmdUI(pParent, (BOOL)wParam);
    }
    return 0L;
}

void StatusBar::OnLButtonUp(UINT nFlags, CPoint point)
{
}

void StatusBar::OnMouseMove(UINT nFlags, CPoint point)
{
}

LRESULT StatusBar::OnGetText(WPARAM wParam, LPARAM lParam)
{
    return 0;
}

BOOL StatusBar::OnEraseBkgnd(CDC* pDC)
{
    CRect rect;
    GetClientRect(&rect);

    pDC->FillSolidRect(rect, RGB(4, 11, 27));

    pDC->FillSolidRect(
        rect.left,
        rect.top,
        rect.Width(),
        1,
        RGB(30, 50, 92)
    );

    return TRUE;
}

void StatusBar::DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct)
{
    CDC dc;
    dc.Attach(lpDrawItemStruct->hDC);

    const int savedDC = dc.SaveDC();

    CRect rect(lpDrawItemStruct->rcItem);

    // DPI scaling
    UINT dpi = dc.GetDeviceCaps(LOGPIXELSX);

    auto Scale = [dpi](int value) -> int
        {
            return MulDiv(value, dpi, 96);
        };

    const int padding = Scale(4);
    const int iconSize = Scale(16);
    const int iconTextGap = Scale(4);

    // Background (the top line of the bar is drawn by OnEraseBkgnd)
    {
        CRect fill(rect);
        if (fill.top < 1) {
            fill.top = 1;
        }
        dc.FillSolidRect(fill, RGB(4, 11, 27));
    }

    // Get icon from status bar
    HICON hIcon = GetStatusBarCtrl().GetIcon(
        lpDrawItemStruct->itemID);

    int x = rect.left + padding;

    if (lpDrawItemStruct->itemID == 0 && m_dot != CLR_NONE)
    {
        // Telrei: green / red / amber status light with a soft glow
        int d = Scale(8);
        float cx = (float)x + Scale(1) + d / 2.0f;
        float cy = (float)rect.top + rect.Height() / 2.0f;
        {
            TelreiGpStart();
            Gdiplus::Graphics g(dc.GetSafeHdc());
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
            float halo = d * 0.95f;
            Gdiplus::SolidBrush glow1(TelreiGpColor(m_dot, 34));
            g.FillEllipse(&glow1, cx - halo, cy - halo, halo * 2, halo * 2);
            float halo2 = d * 0.72f;
            Gdiplus::SolidBrush glow2(TelreiGpColor(m_dot, 60));
            g.FillEllipse(&glow2, cx - halo2, cy - halo2, halo2 * 2, halo2 * 2);
            Gdiplus::SolidBrush dot(TelreiGpColor(m_dot));
            g.FillEllipse(&dot, cx - d / 2.0f, cy - d / 2.0f, (float)d, (float)d);
        }
        rect.left = x + Scale(1) + d + Scale(7);
    }
    else if (hIcon)
    {
        int y = rect.top + (rect.Height() - iconSize) / 2;

        DrawIconEx(
            dc.GetSafeHdc(),
            x,
            y,
            hIcon,
            iconSize,
            iconSize,
            0,
            nullptr,
            DI_NORMAL
        );

        rect.left = x + iconSize + iconTextGap;
    }

    // Text
    CString text;
    GetPaneText(lpDrawItemStruct->itemID, text);

    dc.SetBkMode(TRANSPARENT);
    int space = text.Find(_T(' '));
    if (lpDrawItemStruct->itemID != 0 && space > 0) {
        // Telrei: "Ext" muted, the extension number bright and bold
        CString label = text.Left(space + 1);
        CString number = text.Mid(space + 1);
        dc.SetTextColor(RGB(140, 160, 200));
        dc.DrawText(label, rect, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_NOPREFIX);
        CSize labelSize = dc.GetTextExtent(label);
        CRect numberRect(rect);
        numberRect.left += labelSize.cx;
        LOGFONT lf;
        CFont bold;
        CFont* oldFont = NULL;
        CFont* current = dc.GetCurrentFont();
        if (current && current->GetLogFont(&lf)) {
            lf.lfWeight = FW_BOLD;
            if (bold.CreateFontIndirect(&lf)) {
                oldFont = dc.SelectObject(&bold);
            }
        }
        dc.SetTextColor(TELREI_TEXT);
        dc.DrawText(number, numberRect, DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS | DT_NOPREFIX);
        if (oldFont) {
            dc.SelectObject(oldFont);
        }
    }
    else {
        dc.SetTextColor(lpDrawItemStruct->itemID == 0 ? TELREI_TEXT : TELREI_TEXT_MUTED);
        dc.DrawText(
            text,
            rect,
            DT_SINGLELINE | DT_VCENTER | DT_LEFT | DT_END_ELLIPSIS
        );
    }

    dc.RestoreDC(savedDC);
    dc.Detach();
}

void StatusBar::SetTheme(const bool bDark)
{
    m_bDark = bDark;

    if (GetSafeHwnd())
        Invalidate();
}

void StatusBar::SetDot(COLORREF color)
{
    if (m_dot != color) {
        m_dot = color;
        if (GetSafeHwnd())
            Invalidate();
    }
}
