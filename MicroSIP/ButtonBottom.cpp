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
#include "ButtonBottom.h"   
#include "telrei_theme.h"
void TelreiPaintBackground(HDC hdc, HWND hwnd, const RECT& rc); // telrei_ui.cpp: navy with faint signal waves

 // CButtonBottom   
IMPLEMENT_DYNAMIC(CButtonBottom, CMFCButton)
CButtonBottom::CButtonBottom()
{
	m_nFlatStyle = CMFCButton::BUTTONSTYLE_NOBORDERS;
	m_bTransparent = FALSE;
	//m_bDrawFocus = FALSE;
	m_bHighlightChecked = FALSE;
	m_bGrayDisabled = FALSE; // Telrei: no white embossed shadow on disabled chips
	m_icon = 0;

    m_bEnableActiveAccessibility = FALSE;

	m_clrButton = RGB(22, 47, 100);
	m_clrButtonHover = RGB(32, 62, 126);
	m_clrButtonPushed = TELREI_BLUE;
	m_clrButtonText = TELREI_TEXT_MUTED;
	m_clrButtonTextPushed = TELREI_TEXT;
}

CButtonBottom::~CButtonBottom()
{
}

BEGIN_MESSAGE_MAP(CButtonBottom, CMFCButton)
	//{{AFX_MSG_MAP(CButtonBottom)
	ON_WM_KILLFOCUS()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

void CButtonBottom::OnKillFocus(CWnd* pNewWnd)
{
    // override CMFCButton::OnKillFocus with modified code
	CButton::OnKillFocus(pNewWnd);

	if (m_bCaptured)
	{
		ReleaseCapture();
		m_bCaptured = FALSE;
	}

	//m_bPushed = FALSE;
	//m_bClickiedInside = FALSE;
	//m_bHighlighted = FALSE;
	m_bHover = FALSE;

	Invalidate();
	UpdateWindow();
}


void CButtonBottom::DrawItem(LPDRAWITEMSTRUCT lpDIS)
{
	if (m_bCheckButton && m_bChecked) {
		m_clrFace = m_clrButtonPushed;
		m_clrRegular = m_clrButtonTextPushed;
	}
	else {
		if (m_bPushed) {
			m_clrFace = m_clrButtonPushed;
			m_clrRegular = m_clrButtonTextPushed;
		}
		else if (m_bHover) {
			m_clrFace = m_clrButtonHover;
			m_clrRegular = m_clrButtonText;
		}
		else {
			m_clrFace = m_clrButton;
			m_clrRegular = m_clrButtonText;
		}
	}
	CMFCButton::DrawItem(lpDIS);
}

void CButtonBottom::OnFillBackground(CDC* pDC, const CRect& /*rectClient*/)
{
	// Telrei: pill chip; lit blue when it is switched on
	CRect rc;
	GetClientRect(&rc);
	TelreiPaintBackground(pDC->m_hDC, m_hWnd, rc);
	TelreiGpStart();
	Gdiplus::Graphics g(pDC->m_hDC);
	g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
	g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
	bool enabled = IsWindowEnabled() != FALSE;
	bool on = enabled && ((m_bCheckButton && m_bChecked) || m_bPushed);
	float w = (float)rc.Width();
	float h = (float)rc.Height();
	if (on) {
		TelreiFillPillGradient(g, 0.0f, 0.0f, w, h, RGB(84, 182, 255), RGB(28, 124, 238));
	}
	else {
		COLORREF edge = enabled ? RGB(66, 100, 168) : RGB(34, 56, 102);
		COLORREF face = !enabled ? RGB(13, 28, 62) : (m_bHover ? RGB(32, 58, 116) : RGB(18, 38, 80));
		TelreiFillPill(g, 0.0f, 0.0f, w, h, edge);
		TelreiFillPill(g, 1.0f, 1.0f, w - 2.0f, h - 2.0f, face);
	}
}

void CButtonBottom::OnDrawBorder(CDC* /*pDC*/, CRect& /*rectClient*/, UINT /*uiState*/)
{
}

void CButtonBottom::OnDrawFocusRect(CDC* /*pDC*/, const CRect& /*rectClient*/)
{
}

// Telrei: crisp chip label with a small icon in front of it
void CButtonBottom::OnDrawText(CDC* pDC, const CRect& /*rect*/, const CString& strText, UINT /*uiDTFlags*/, UINT /*uiState*/)
{
	CRect rc;
	GetClientRect(&rc);
	int dpi = pDC->GetDeviceCaps(LOGPIXELSY);
	bool enabled = IsWindowEnabled() != FALSE;
	bool on = enabled && ((m_bCheckButton && m_bChecked) || m_bPushed);
	COLORREF c = !enabled ? RGB(104, 126, 172) : (on ? RGB(255, 255, 255) : RGB(222, 233, 252));
	HGDIOBJ oldFont = ::SelectObject(pDC->m_hDC, TelreiFont(MulDiv(11, dpi, 96), FW_SEMIBOLD));
	SIZE ts = { 0, 0 };
	::GetTextExtentPoint32(pDC->m_hDC, strText, strText.GetLength(), &ts);
	float iconSize = m_icon ? (float)MulDiv(10, dpi, 96) : 0.0f;
	float gap = m_icon ? (float)MulDiv(4, dpi, 96) : 0.0f;
	float total = iconSize + gap + (float)ts.cx;
	float x = ((float)rc.Width() - total) / 2.0f;
	if (x < 2.0f) x = 2.0f;
	if (m_icon) {
		TelreiGpStart();
		Gdiplus::Graphics g(pDC->m_hDC);
		g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
		g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
		float icx = x + iconSize / 2.0f;
		float icy = (float)rc.Height() / 2.0f;
		TelreiDrawSmallIcon(g, m_icon, icx, icy, iconSize, c);
		if (m_icon == TELREI_ICON_REC && enabled && !on) {
			// red record dot
			float r = iconSize * 0.22f;
			Gdiplus::SolidBrush red(TelreiGpColor(TELREI_RED));
			g.FillEllipse(&red, icx - r, icy - r, r * 2, r * 2);
		}
	}
	CRect rt((int)(x + iconSize + gap + 0.5f), rc.top, rc.right, rc.bottom);
	pDC->SetBkMode(TRANSPARENT);
	pDC->SetTextColor(c);
	pDC->DrawText(strText, rt, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
	::SelectObject(pDC->m_hDC, oldFont);
}
