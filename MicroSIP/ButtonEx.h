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

#pragma once 

#include "const.h"
#include "afxbutton.h"

class CButtonEx : public CMFCButton 
{ 
	DECLARE_DYNAMIC(CButtonEx) 
public: 
	CButtonEx();
	virtual ~CButtonEx();
	COLORREF        m_FaceColor; 
	COLORREF        m_TextColor;
	wchar_t         m_glyph; // Telrei: icon glyph drawn instead of the caption (0 = caption)
private:
protected: 
	DECLARE_MESSAGE_MAP()
public: 
	void OnMouseMove(UINT nFlags, CPoint point);
	BOOL EnableWindow(BOOL bEnable = TRUE);
	// Telrei: round call / end button
	virtual void OnFillBackground(CDC* pDC, const CRect& rectClient);
	virtual void OnDrawBorder(CDC* pDC, CRect& rectClient, UINT uiState);
	virtual void OnDrawFocusRect(CDC* pDC, const CRect& rectClient);
	virtual void OnDrawText(CDC* pDC, const CRect& rect, const CString& strText, UINT uiDTFlags, UINT uiState);
};
