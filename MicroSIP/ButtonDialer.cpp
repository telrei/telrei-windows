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
#include "ButtonDialer.h"
#include "Strsafe.h"
#include "const.h"
#include "telrei_theme.h"
#include <gdiplus.h>
#include <math.h>
#pragma comment(lib, "gdiplus.lib")
void TelreiPaintBackground(HDC hdc, HWND hwnd, const RECT& rc); // telrei_ui.cpp: navy with faint signal waves

// Telrei: start GDI+ once (used for smooth round keys)
static void TelreiGdiplusInit()
{
	static ULONG_PTR token = 0;
	if (!token) {
		Gdiplus::GdiplusStartupInput input;
		Gdiplus::GdiplusStartup(&token, &input, NULL);
	}
}

/////////////////////////////////////////////////////////////////////////////
// CButtonDialer

CButtonDialer::CButtonDialer()
{
	forceNumeric = false;
	m_map.SetAt(_T("1"), _T(""));
	m_map.SetAt(_T("2"), _T("ABC"));
	m_map.SetAt(_T("3"), _T("DEF"));
	m_map.SetAt(_T("4"), _T("GHI"));
	m_map.SetAt(_T("5"), _T("JKL"));
	m_map.SetAt(_T("6"), _T("MNO"));
	m_map.SetAt(_T("7"), _T("PQRS"));
	m_map.SetAt(_T("8"), _T("TUV"));
	m_map.SetAt(_T("9"), _T("WXYZ"));
	m_map.SetAt(_T("0"), _T(""));
	m_map.SetAt(_T("*"), _T(""));
	m_map.SetAt(_T("#"), _T(""));
}

CButtonDialer::~CButtonDialer()
{
	CloseTheme();
}


BEGIN_MESSAGE_MAP(CButtonDialer, CButton)
	ON_WM_THEMECHANGED()
	ON_WM_MOUSEMOVE()
	ON_WM_SIZE()
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CButtonDialer message handlers

void CButtonDialer::PreSubclassWindow()
{
	OpenTheme();

	HFONT hFont = (HFONT)GetStockObject(DEFAULT_GUI_FONT);
	LOGFONT lf;
	GetObject(hFont, sizeof(LOGFONT), &lf);
	lf.lfHeight = 12;
	CDC *pDC = GetDC();
	if (pDC) {
		dpiY = GetDeviceCaps(pDC->m_hDC, LOGPIXELSY);
		lf.lfHeight = MulDiv(lf.lfHeight, dpiY, 96);
		ReleaseDC(pDC);
	}
	else {
		dpiY = 96;
	}
	StringCchCopy(lf.lfFaceName, LF_FACESIZE, _T("Microsoft Sans Serif"));
	m_FontLetters.CreateFontIndirect(&lf);

	DWORD dwStyle = ::GetClassLong(m_hWnd, GCL_STYLE);
	dwStyle &= ~CS_DBLCLKS;
	::SetClassLong(m_hWnd, GCL_STYLE, dwStyle);
}

LRESULT CButtonDialer::OnThemeChanged()
{
	CloseTheme();
	OpenTheme();
	return 0L;
}

void CButtonDialer::OnSize(UINT type, int w, int h)
{
	CButton::OnSize(type, w, h);
}

void CButtonDialer::OnMouseMove(UINT nFlags, CPoint point)
{
	CRect rect;
	GetClientRect(&rect);
	if (rect.PtInRect(point)) {
		if (GetCapture() != this) {
			SetCapture();
			Invalidate();
		}
	}
	else {
		ReleaseCapture();
		Invalidate();
	}
}

void CButtonDialer::DrawItem(LPDRAWITEMSTRUCT lpDrawItemStruct)
{
	// Telrei: round keys lit from the top, drawn off screen first so they never flicker
	CRect rt = lpDrawItemStruct->rcItem;
	if (rt.Width() <= 0 || rt.Height() <= 0) {
		return;
	}
	UINT itemState = lpDrawItemStruct->itemState;
	bool pressed = (itemState & ODS_SELECTED) != 0;
	bool hot = GetCapture() == this;

	CString strTemp;
	GetWindowText(strTemp);
	bool isBackspace = strTemp == _T("<");
	bool isRedial = strTemp == _T("R");
	if (isBackspace || isRedial) {
		// Telrei: backspace / redial, same look as the other round buttons
		UINT st = (pressed ? TELREI_BS_PRESSED : 0) | (hot ? TELREI_BS_HOT : 0);
		TelreiDrawRoundButton(lpDrawItemStruct->hDC, m_hWnd, rt, st, isBackspace ? TELREI_GLYPH_BACKSPACE : TELREI_GLYPH_REDIAL, false);
		return;
	}

	int w = rt.Width();
	int h = rt.Height();
	HDC hdcScreen = lpDrawItemStruct->hDC;
	HDC hdc = ::CreateCompatibleDC(hdcScreen);
	HBITMAP hbmp = ::CreateCompatibleBitmap(hdcScreen, w, h);
	HGDIOBJ oldBmp = ::SelectObject(hdc, hbmp);
	RECT rc = { 0, 0, w, h };
	TelreiPaintBackground(hdc, m_hWnd, rc);

	int gap = MulDiv(3, dpiY, 96);
	float d = (float)(min(w, h) - gap * 2);
	float cx = w / 2.0f;
	float cy = h / 2.0f - (float)MulDiv(1, dpiY, 96);

	CString letters;
	bool known = m_map.Lookup(strTemp, letters) != 0;
	bool isStar = strTemp == _T("*");
	bool isOne = strTemp == _T("1");
	bool isZero = strTemp == _T("0");
	bool twoLines = known && !forceNumeric && d >= (float)MulDiv(40, dpiY, 96) && (!letters.IsEmpty() || isOne || isZero);
	COLORREF subColor = pressed ? RGB(255, 255, 255) : RGB(146, 168, 212);

	int emDigit = (int)(d * 0.43f + 0.5f);
	int emLetters = (int)(d * 0.185f + 0.5f);
	if (emLetters < 8) emLetters = 8;
	float capDigit = emDigit * 0.70f;
	float capLetters = emLetters * 0.70f;
	float lineGap = d * 0.095f;
	float block = capDigit + lineGap + capLetters;
	float digitBase = twoLines ? (cy - block / 2 + capDigit) : (cy + capDigit / 2);
	float subBase = cy + block / 2;

	if (d > 4) {
		TelreiGdiplusInit();
		Gdiplus::Graphics g(hdc);
		g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
		g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
		TelreiDrawKeyFace(g, cx, cy, d, (pressed ? TELREI_BS_PRESSED : 0) | (hot ? TELREI_BS_HOT : 0));
		if (isStar) {
			// six arm star, always centered
			float arm = d * 0.135f;
			Gdiplus::Pen pen(Gdiplus::Color(255, 255, 255, 255), d * 0.042f < 1.6f ? 1.6f : d * 0.042f);
			pen.SetStartCap(Gdiplus::LineCapRound);
			pen.SetEndCap(Gdiplus::LineCapRound);
			for (int i = 0; i < 3; i++) {
				float a = 3.14159265f * (float)i / 3.0f + 3.14159265f / 2.0f;
				float dx = arm * cosf(a);
				float dy = arm * sinf(a);
				g.DrawLine(&pen, cx - dx, cy - dy, cx + dx, cy + dy);
			}
		}
		if (twoLines && isOne) {
			// voicemail symbol under the 1, like a real phone
			TelreiDrawSmallIcon(g, TELREI_ICON_VOICEMAIL, cx, subBase - capLetters / 2, d * 0.22f, subColor);
		}
	}

	::SetBkMode(hdc, TRANSPARENT);
	UINT oldAlign = ::SetTextAlign(hdc, TA_CENTER | TA_BASELINE);
	if (!isStar) {
		HGDIOBJ oldFont = ::SelectObject(hdc, TelreiFont(emDigit, FW_NORMAL));
		::SetTextColor(hdc, RGB(255, 255, 255));
		::ExtTextOut(hdc, (int)(cx + 0.5f), (int)(digitBase + 0.5f), 0, NULL, strTemp, strTemp.GetLength(), NULL);
		::SelectObject(hdc, oldFont);
	}
	if (twoLines && !isOne) {
		CString sub = isZero ? CString(_T("+")) : letters;
		HGDIOBJ oldFont = ::SelectObject(hdc, TelreiFont(emLetters, FW_SEMIBOLD));
		int extra = MulDiv(1, dpiY, 96);
		int oldExtra = ::SetTextCharacterExtra(hdc, sub.GetLength() > 1 ? extra : 0);
		::SetTextColor(hdc, subColor);
		::ExtTextOut(hdc, (int)(cx + 0.5f) + (sub.GetLength() > 1 ? extra / 2 : 0), (int)(subBase + 0.5f), 0, NULL, sub, sub.GetLength(), NULL);
		::SetTextCharacterExtra(hdc, oldExtra);
		::SelectObject(hdc, oldFont);
	}
	::SetTextAlign(hdc, oldAlign);

	::BitBlt(hdcScreen, rt.left, rt.top, w, h, hdc, 0, 0, SRCCOPY);
	::SelectObject(hdc, oldBmp);
	::DeleteObject(hbmp);
	::DeleteDC(hdc);
}
