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
#include "ButtonEx.h"   
#include "telrei_theme.h"
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")
void TelreiPaintBackground(HDC hdc, HWND hwnd, const RECT& rc); // telrei_ui.cpp: navy with faint signal waves
static void TelreiGdiplusStart()
{
	static ULONG_PTR token = 0;
	if (!token) {
		Gdiplus::GdiplusStartupInput input;
		Gdiplus::GdiplusStartup(&token, &input, NULL);
	}
}
static Gdiplus::Color TelreiColor(COLORREF c)
{
	return Gdiplus::Color(255, GetRValue(c), GetGValue(c), GetBValue(c));
}

 // CButtonEx   
IMPLEMENT_DYNAMIC(CButtonEx, CMFCButton)
CButtonEx::CButtonEx()
{
    m_nFlatStyle = CMFCButton::BUTTONSTYLE_NOBORDERS;
    m_bTransparent = false;
    m_glyph = 0;
}

CButtonEx::~CButtonEx()
{
}

BEGIN_MESSAGE_MAP(CButtonEx, CMFCButton)
    //{{AFX_MSG_MAP(CButtonEx)
    ON_WM_MOUSEMOVE()
    //}}AFX_MSG_MAP
END_MESSAGE_MAP()

void CButtonEx::OnMouseMove(UINT nFlags, CPoint point)
{
    CButton::OnMouseMove(nFlags, point);
}

BOOL CButtonEx::EnableWindow(BOOL bEnable)
{
    BOOL wasEnabled = IsWindowEnabled();
    if (bEnable) {
        SetTextColor(m_TextColor);
        SetFaceColor(m_FaceColor, FALSE);
        Invalidate();
    }
    else {
        SetTextColor(RGB(200, 220, 245));
        SetFaceColor(RGB(31, 94, 170), FALSE);
        Invalidate();
    }
    BOOL result = CMFCButton::EnableWindow(bEnable);
    if ((wasEnabled != FALSE) != (bEnable != FALSE)) {
        TelreiGlowChanged(); // Telrei: the glow around the call button follows its state
    }
    return result;
}

void CButtonEx::OnFillBackground(CDC* pDC, const CRect& /*rectClient*/)
{
    // Telrei: smooth round button, lit from the top (a pill when the button is wide)
    CRect rc;
    GetClientRect(&rc);
    TelreiPaintBackground(pDC->m_hDC, m_hWnd, rc);
    TelreiGdiplusStart();
    Gdiplus::Graphics g(pDC->m_hDC);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
    COLORREF c = m_clrFace;
    COLORREF top = RGB(min(255, GetRValue(c) + 44), min(255, GetGValue(c) + 36), min(255, GetBValue(c) + 30));
    COLORREF bottom = RGB(GetRValue(c) * 80 / 100, GetGValue(c) * 82 / 100, GetBValue(c) * 92 / 100);
    if (m_bPushed) {
        top = c;
        bottom = RGB(GetRValue(c) * 66 / 100, GetGValue(c) * 68 / 100, GetBValue(c) * 78 / 100);
    }
    if (rc.Width() > rc.Height() * 14 / 10) {
        TelreiFillPillGradient(g, 0.5f, 0.5f, (float)rc.Width() - 1.0f, (float)rc.Height() - 1.0f, top, bottom);
        return;
    }
    float d = (float)(min(rc.Width(), rc.Height()) - 2);
    if (d < 4) {
        return;
    }
    float x = ((float)rc.Width() - d) / 2.0f;
    float y = ((float)rc.Height() - d) / 2.0f;
    {
        Gdiplus::LinearGradientBrush face(Gdiplus::PointF(0.0f, y - 1.0f), Gdiplus::PointF(0.0f, y + d + 1.0f), TelreiColor(top), TelreiColor(bottom));
        g.FillEllipse(&face, x, y, d, d);
    }
    // light catching the top edge
    Gdiplus::Pen shine(Gdiplus::Color((BYTE)(IsWindowEnabled() ? 120 : 50), 255, 255, 255), 1.0f);
    g.DrawArc(&shine, x + 0.5f, y + 0.5f, d - 1.0f, d - 1.0f, 200.0f, 140.0f);
}

void CButtonEx::OnDrawBorder(CDC* /*pDC*/, CRect& /*rectClient*/, UINT /*uiState*/)
{
}

void CButtonEx::OnDrawFocusRect(CDC* /*pDC*/, const CRect& /*rectClient*/)
{
}

void CButtonEx::OnDrawText(CDC* pDC, const CRect& rect, const CString& strText, UINT uiDTFlags, UINT uiState)
{
    if (!m_glyph) {
        CMFCButton::OnDrawText(pDC, rect, strText, uiDTFlags, uiState);
        return;
    }
    // Telrei: phone / hang up icon centered in the round button
    CRect rc;
    GetClientRect(&rc);
    int d = min(rc.Width(), rc.Height());
    COLORREF fg = IsWindowEnabled() ? m_TextColor : RGB(200, 220, 245);
    TelreiDrawGlyph(pDC->m_hDC, rc, m_glyph, d * 0.46f, fg);
}
