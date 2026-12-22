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
#include "Dialer.h"
#include "global.h"
#include "settings.h"
#include "MainDlg.h"
#include "microsip.h"
#include "Strsafe.h"
#include "langpack.h"
#include "Hid.h"
#include "ButtonSafe.h"
#include "telrei_theme.h"
void TelreiPaintBackground(HDC hdc, HWND hwnd, const RECT& rc); // telrei_ui.cpp: navy with faint signal waves
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")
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

static CString digitsDTMFDelayed;

static UINT_PTR blinkTimer = NULL;
static bool blinkState = false;

Dialer::Dialer(CWnd* pParent /*=NULL*/)
    : CBaseDialog(Dialer::IDD, pParent)
{
    delayedDTMF = false;
    m_hasVoicemail = false;
    m_isButtonVoicemailVisible = false;
    Create(IDD, pParent);
}

Dialer::~Dialer(void)
{
}

void Dialer::DoDataExchange(CDataExchange* pDX)
{
    CDialog::DoDataExchange(pDX);
    DDX_Control(pDX, IDC_DIALER_VOICEMAIL, m_ButtonVoicemail);
    DDX_Control(pDX, IDC_DIALER_VOICEMAIL_DISABLED, m_ButtonVoicemailDisabled);
    DDX_Control(pDX, IDC_VOLUME_INPUT, m_SliderCtrlInput);
    DDX_Control(pDX, IDC_VOLUME_OUTPUT, m_SliderCtrlOutput);
    DDX_Control(pDX, IDC_BUTTON_MINUS_INPUT, m_ButtonMinusInput);
    DDX_Control(pDX, IDC_BUTTON_MINUS_OUTPUT, m_ButtonMinusOutput);
    DDX_Control(pDX, IDC_BUTTON_PLUS_INPUT, m_ButtonPlusInput);
    DDX_Control(pDX, IDC_BUTTON_PLUS_OUTPUT, m_ButtonPlusOutput);

    DDX_Control(pDX, IDC_KEY_1, m_ButtonDialer1);
    DDX_Control(pDX, IDC_KEY_2, m_ButtonDialer2);
    DDX_Control(pDX, IDC_KEY_3, m_ButtonDialer3);
    DDX_Control(pDX, IDC_KEY_4, m_ButtonDialer4);
    DDX_Control(pDX, IDC_KEY_5, m_ButtonDialer5);
    DDX_Control(pDX, IDC_KEY_6, m_ButtonDialer6);
    DDX_Control(pDX, IDC_KEY_7, m_ButtonDialer7);
    DDX_Control(pDX, IDC_KEY_8, m_ButtonDialer8);
    DDX_Control(pDX, IDC_KEY_9, m_ButtonDialer9);
    DDX_Control(pDX, IDC_KEY_0, m_ButtonDialer0);
    DDX_Control(pDX, IDC_KEY_STAR, m_ButtonDialerStar);
    DDX_Control(pDX, IDC_KEY_GRATE, m_ButtonDialerGrate);
    DDX_Control(pDX, IDC_REDIAL, m_ButtonDialerRedial);
    DDX_Control(pDX, IDC_DELETE, m_ButtonDialerDelete);
    DDX_Control(pDX, IDC_KEY_PLUS, m_ButtonDialerPlus);
    DDX_Control(pDX, IDC_CLEAR, m_ButtonDialerClear);
    DDX_Control(pDX, IDC_CALL, m_ButtonCall);
    DDX_Control(pDX, IDC_END, m_ButtonEnd);
    DDX_Control(pDX, IDC_HOLD, m_ButtonHold);
    DDX_Control(pDX, IDC_TRANSFER, m_ButtonTransfer);
}

void Dialer::RebuildButtons(bool init)
{

    if (accountSettings.accountId && !accountSettings.account.voicemailNumber.IsEmpty()) {
        m_isButtonVoicemailVisible = true;
        UpdateVoicemailButton(m_hasVoicemail);
    }
    else {
        m_isButtonVoicemailVisible = false;
        UpdateVoicemailButton(m_hasVoicemail);
    }
    if (::IsWindow(m_ButtonDND.m_hWnd)) {
        m_ButtonDND.DestroyWindow();
    }
    if (::IsWindow(m_ButtonFWD.m_hWnd)) {
        m_ButtonFWD.DestroyWindow();
    }
    if (::IsWindow(m_ButtonAA.m_hWnd)) {
        m_ButtonAA.DestroyWindow();
    }
    if (::IsWindow(m_ButtonAC.m_hWnd)) {
        m_ButtonAC.DestroyWindow();
    }
    if (::IsWindow(m_ButtonConf.m_hWnd)) {
        m_ButtonConf.DestroyWindow();
    }
    if (::IsWindow(m_ButtonRec.m_hWnd)) {
        m_ButtonRec.DestroyWindow();
    }
    if (::IsWindow(m_ButtonMsg.m_hWnd)) {
        m_ButtonMsg.DestroyWindow();
    }
    bool addDND = accountSettings.denyIncoming == _T("button");
    bool addFWD = accountSettings.forwarding == _T("button") && !accountSettings.forwardingNumber.IsEmpty();
    bool addAA = accountSettings.autoAnswer == _T("button");
    bool addAC = accountSettings.buttonAC && !accountSettings.singleMode;
    bool addConf = accountSettings.buttonCONF;

    bool addRec = accountSettings.recordingButton;
    bool addMsg = !accountSettings.disableMessaging; // Telrei: Message chip
    if (addDND || addFWD || addAC || addAA || addConf || addRec || addMsg) {
        CRect windowRect;
        if (!init) {
            GetWindowRect(windowRect);
            SetWindowPos(NULL, 0, 0, windowSize.x, windowSize.y, SWP_NOZORDER | SWP_NOMOVE);
        }

        // Telrei: one centered row of pill chips  DND  FWD  AA  AC  CONF  REC  MSG
        CRect rect;
        m_ButtonVoicemail.GetWindowRect(&rect);
        ScreenToClient(rect);
        CRect mapRect(0, 0, 34, 3); // chip width, gap (dialog units)
        MapDialogRect(&mapRect);
        CRect chipRow(0, 0, 4, 12);
        MapDialogRect(&chipRow);
        CRect client;
        GetClientRect(&client);
        int chipH = chipRow.bottom;
        int chipTop = rect.top + (rect.Height() - chipH) / 2;
        int chipCount = addDND + addFWD + addAA + addAC + addConf + addRec + addMsg;
        int gapPx = mapRect.bottom;
        int chipW = mapRect.right;
        int avail = client.Width() - chipRow.right * 2;
        if (chipCount * chipW + (chipCount - 1) * gapPx > avail) {
            chipW = (avail - (chipCount - 1) * gapPx) / chipCount;
        }
        int rowLeft = (client.Width() - (chipCount * chipW + (chipCount - 1) * gapPx)) / 2;
        int slot = 0;
        int slotDND = addDND ? slot++ : -1;
        int slotFWD = addFWD ? slot++ : -1;
        int slotAA = addAA ? slot++ : -1;
        int slotAC = addAC ? slot++ : -1;
        int slotConf = addConf ? slot++ : -1;
        int slotRec = addRec ? slot++ : -1;
        int slotMsg = addMsg ? slot++ : -1;
        auto slotRect = [&](int i) { return CRect(rowLeft + i * (chipW + gapPx), chipTop, rowLeft + i * (chipW + gapPx) + chipW, chipTop + chipH); };
        if (addMsg) {
            rect = slotRect(slotMsg);
            m_ButtonMsg.Create(Translate(_T("Msg")), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHLIKE, rect, this, IDC_TELREI_MSG);
            m_ButtonMsg.m_icon = TELREI_ICON_MSG;
            m_ButtonMsg.SetFont(GetFont());
            AutoMove(m_ButtonMsg.m_hWnd, 50, 100, 0, 0);
            m_ButtonMsg.SetTooltip(Translate(_T("Message")));
        }
        if (addRec) {
            rect = slotRect(slotRec);
            m_ButtonRec.Create(Translate(_T("Rec")), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_CHECKBOX | BS_PUSHLIKE | WS_DISABLED, rect, this, IDC_DIALER_REC);
            m_ButtonRec.m_icon = TELREI_ICON_REC;
            m_ButtonRec.SetFont(GetFont());
#if 1 // Telrei: chips stay centered
            AutoMove(m_ButtonRec.m_hWnd, 50, 100, 0, 0);
#else 
            AutoMove(m_ButtonRec.m_hWnd, 100, 100, 0, 0);
#endif
            m_ButtonRec.SetTooltip(Translate(_T("Call Recording")));
        }
        if (addConf) {
            rect = slotRect(slotConf);
            m_ButtonConf.Create(Translate(_T("Conf")), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHLIKE | WS_DISABLED, rect, this, IDC_DIALER_CONF);
            m_ButtonConf.m_icon = TELREI_ICON_CONF;
            m_ButtonConf.SetFont(GetFont());
#if 1 // Telrei: chips stay centered
            AutoMove(m_ButtonConf.m_hWnd, 50, 100, 0, 0);
#else 
            AutoMove(m_ButtonConf.m_hWnd, 100, 100, 0, 0);
#endif
            m_ButtonConf.SetTooltip(Translate(_T("Conference")));
        }
        if (addAA) {
            rect = slotRect(slotAA);
            m_ButtonAA.Create(Translate(_T("AA")), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX | BS_PUSHLIKE, rect, this, IDC_DIALER_AA);
            m_ButtonAA.SetFont(GetFont());
            m_ButtonAA.SetCheck(accountSettings.AA ? BST_CHECKED : BST_UNCHECKED);
#if 1 // Telrei: chips stay centered
            AutoMove(m_ButtonAA.m_hWnd, 50, 100, 0, 0);
#else 
            AutoMove(m_ButtonAA.m_hWnd, 100, 100, 0, 0);
#endif
            m_ButtonAA.SetTooltip(Translate(_T("Auto Answer")));
        }
        if (addAC) {
            rect = slotRect(slotAC);
            m_ButtonAC.Create(Translate(_T("AC")), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX | BS_PUSHLIKE, rect, this, IDC_DIALER_AC);
            m_ButtonAC.SetFont(GetFont());
            m_ButtonAC.SetCheck(accountSettings.AC ? BST_CHECKED : BST_UNCHECKED);
#if 1 // Telrei: chips stay centered
            AutoMove(m_ButtonAC.m_hWnd, 50, 100, 0, 0);
#else 
            AutoMove(m_ButtonAC.m_hWnd, 100, 100, 0, 0);
#endif
            m_ButtonAC.SetTooltip(Translate(_T("Auto Conference")));
        }
        if (addFWD) {
            rect = slotRect(slotFWD);
            m_ButtonFWD.Create(Translate(_T("FWD")), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX | BS_PUSHLIKE, rect, this, IDC_DIALER_FWD);
            m_ButtonFWD.SetFont(GetFont());
            m_ButtonFWD.SetCheck(accountSettings.FWD ? BST_CHECKED : BST_UNCHECKED);
#if 1 // Telrei: chips stay centered
            AutoMove(m_ButtonFWD.m_hWnd, 50, 100, 0, 0);
#else 
            AutoMove(m_ButtonFWD.m_hWnd, 100, 100, 0, 0);
#endif
            m_ButtonFWD.SetTooltip(Translate(_T("Call Forwarding")));
        }
        if (addDND) {
            rect = slotRect(slotDND);
            m_ButtonDND.Create(Translate(_T("DND")), WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_CHECKBOX | BS_PUSHLIKE, rect, this, IDC_DIALER_DND);
            m_ButtonDND.m_icon = TELREI_ICON_DND;
            m_ButtonDND.SetFont(GetFont());
            m_ButtonDND.SetCheck(accountSettings.DND ? BST_CHECKED : BST_UNCHECKED);
#if 1 // Telrei: chips stay centered
            AutoMove(m_ButtonDND.m_hWnd, 50, 100, 0, 0);
#else 
            AutoMove(m_ButtonDND.m_hWnd, 100, 100, 0, 0);
#endif
            m_ButtonDND.SetTooltip(Translate(_T("Do Not Disturb")));
        }
        if (!init) {
            SetWindowPos(NULL, 0, 0, windowRect.Width(), windowRect.Height(), SWP_NOZORDER | SWP_NOMOVE);
        }
    }

    RebuildShortcuts(init);
}


void Dialer::RebuildShortcutsRestart()
{
    if (accountSettings.enableShortcuts || mainDlg->shortcutsEnabled) {
        if (mainDlg->shortcutsEnabled != accountSettings.enableShortcuts
            ||
            mainDlg->shortcutsBottom != accountSettings.shortcutsBottom
            ||
            (!accountSettings.shortcutsBottom && (int)((shortcuts.GetCount() + _GLOBAL_SHORTCUTS_ROWS - 1) / _GLOBAL_SHORTCUTS_ROWS) != (int)((mainDlg->shortcutsCount + _GLOBAL_SHORTCUTS_ROWS - 1) / _GLOBAL_SHORTCUTS_ROWS))
            || (accountSettings.shortcutsBottom && shortcuts.GetCount() != mainDlg->shortcutsCount)
            ) {
            if (accountSettings.enableShortcuts != mainDlg->shortcutsEnabled || accountSettings.shortcutsBottom != mainDlg->shortcutsBottom) {
                accountSettings.SettingsSave();
            }
            mainDlg->PostMessage(UM_RESTART, 0, 0);
        }
        else {
            RebuildShortcuts();
        }
    }
}

void Dialer::RebuildShortcuts(bool init)
{
    if (!init) {
        POSITION pos = shortcutButtons.GetHeadPosition();
        while (pos) {
            POSITION posKey = pos;
            CButton* button = shortcutButtons.GetNext(pos);
            shortcutButtons.RemoveAt(posKey);
            AutoUnmove(button->m_hWnd);
            button->DestroyWindow();
            delete button;
        };
    }
    if (!mainDlg->shortcutsEnabled) {
        return;
    }
    CRect windowRect;
    if (!init) {
        GetWindowRect(windowRect);
        SetWindowPos(NULL, 0, 0, windowSize.x, windowSize.y, SWP_NOZORDER | SWP_NOMOVE);
    }
    if (shortcuts.GetCount()) {
        CRect shortcutsRect;
        GetWindowRect(shortcutsRect);
        ScreenToClient(shortcutsRect);
        CRect rectLast;
        GetDlgItem(IDC_DIALER_LAST)->GetWindowRect(&rectLast);
        ScreenToClient(rectLast);
        CRect mapRect;
        int buttonWidth;
        int buttonHeight;
        int moveFactor;
        if (mainDlg->shortcutsBottom) {
            mapRect.left = 4;
            MapDialogRect(&mapRect);
            shortcutsRect.top = rectLast.bottom;
            shortcutsRect.left += mapRect.left;
            shortcutsRect.right -= mapRect.left;
            buttonHeight = MulDiv(25, dpiY, 96);
            moveFactor = 0;
        }
        else {
            mapRect.left = 4;
            mapRect.top = 2;
            mapRect.bottom = 1;
            MapDialogRect(&mapRect);
            shortcutsRect.top += mapRect.top;
            shortcutsRect.bottom -= mapRect.bottom;
            shortcutsRect.left = shortcutsRect.right - mainDlg->widthAdd;
            shortcutsRect.right -= mapRect.left;
            moveFactor = 100;
            buttonHeight = shortcutsRect.Height() / shortcuts.GetCount();
            shortcutsRect.top = shortcutsRect.top + (shortcutsRect.Height() - buttonHeight * shortcuts.GetCount()) / 2;
            moveFactor = moveFactor / shortcuts.GetCount();
        }
        for (int i = 0; i < shortcuts.GetCount(); i++) {
            Shortcut shortcut = shortcuts.GetAt(i);
            CButtonSafe* button = new CButtonSafe();
            //CButton* button = new CButton();
            int style = WS_CHILD | WS_VISIBLE | WS_TABSTOP | DS_SETFONT;
            if (!shortcut.number2.IsEmpty()) {
                style |= BS_AUTOCHECKBOX;
            }
            else {
                //style |= BS_CHECKBOX;
            }
            if (mainDlg->shortcutsBottom) {
                CRect buttonRect;
                if (
                    shortcuts.GetCount() > _GLOBAL_SHORTCUTS_QTY / 2 || shortcuts.GetCount() > 6
                    ) {
                    int row = i % 2;
                    buttonRect = CRect(shortcutsRect.left + row * shortcutsRect.Width() / 2, shortcutsRect.top, shortcutsRect.right - (1 - row) * shortcutsRect.Width() / 2, shortcutsRect.top + buttonHeight);
                    button->Create(Translate(shortcut.label), style, buttonRect, this, IDC_SHORTCUT_RANGE + i);
                    if (!row) {
                        AutoMove(button->m_hWnd, 0, 100, 50, 0);
                    }
                    else {
                        AutoMove(button->m_hWnd, 50, 100, 50, 0);
                        shortcutsRect.top += buttonHeight;
                    }
                }
                else {
                    buttonRect = CRect(shortcutsRect.left, shortcutsRect.top, shortcutsRect.right, shortcutsRect.top + buttonHeight);
                    button->Create(Translate(shortcut.label), style, buttonRect, this, IDC_SHORTCUT_RANGE + i);
                    AutoMove(button->m_hWnd, 0, 100, 100, 0);

                    shortcutsRect.top += buttonHeight;
                }
            }
            else {
                CRect buttonRect;
                buttonRect = CRect(shortcutsRect.left, shortcutsRect.top, shortcutsRect.right, shortcutsRect.top + buttonHeight);
                button->Create(Translate(shortcut.label), style, buttonRect, this, IDC_SHORTCUT_RANGE + i);
                AutoMove(button->m_hWnd, 100, i * moveFactor, 0, moveFactor);
                shortcutsRect.top += buttonHeight;
            }
            if (shortcut.presence) {
                shortcut.image = MSIP_CONTACT_ICON_DEFAULT;
                button->SetIcon(
                    mainDlg->imageListStatus.ExtractIcon(shortcut.image)
                );
            }
            button->SetFont(&m_font_shortcuts);
            shortcutButtons.AddTail(button);
        }
        PresenceSubscribe();
    }
    if (!init) {
        SetWindowPos(NULL, 0, 0, windowRect.Width(), windowRect.Height(), SWP_NOZORDER | SWP_NOMOVE);
    }
}

void Dialer::PresenceSubscribe()
{
    if (shortcuts.GetCount() == shortcutButtons.GetCount()) {
        for (int i = 0; i < shortcuts.GetCount(); i++) {
            Shortcut* shortcut = &shortcuts.GetAt(i);
            if (shortcut->presence) {
                CString number = shortcut->number;
                mainDlg->SubsribeNumber(number);
            }
        }
    }
}

void Dialer::PresenceReset()
{
    if (!::IsWindow(this->m_hWnd)) {
        return;
    }
    if (shortcuts.GetCount() == shortcutButtons.GetCount()) {
        for (int i = 0; i < shortcuts.GetCount(); i++) {
            Shortcut* shortcut = &shortcuts.GetAt(i);
            if (shortcut->presence) {
                shortcut->image = MSIP_CONTACT_ICON_DEFAULT;
                shortcut->ringing = false;
                POSITION pos = shortcutButtons.FindIndex(i);
                CButton* button = shortcutButtons.GetAt(pos);
                if (::IsWindow(button->m_hWnd)) {
                    button->SetIcon(mainDlg->imageListStatus.ExtractIcon(shortcut->image));
                    button->Invalidate();
                }
            }
        }
    }
}

void Dialer::PresenceReceived(CString * buddyNumber, int image, bool ringing, bool fromUsersDirectory)
{
    if (shortcuts.GetCount() == shortcutButtons.GetCount()) {
        bool blink = false;
        for (int i = 0; i < shortcuts.GetCount(); i++) {
            Shortcut* shortcut = &shortcuts.GetAt(i);
            if (shortcut->presence || fromUsersDirectory) {
                CString numberFormated = shortcut->number;
                if (!fromUsersDirectory) {
                    CString commands;
                    numberFormated = FormatNumber(numberFormated, &commands, true);
                }
                if (*buddyNumber == numberFormated) {
                    if (ringing) {
                        blink = true;
                    }
                    shortcut->image = image;
                    shortcut->ringing = ringing;
                    POSITION pos = shortcutButtons.FindIndex(i);
                    CButton* button = shortcutButtons.GetAt(pos);
                    if (::IsWindow(button->m_hWnd)) {
                        button->SetIcon(mainDlg->imageListStatus.ExtractIcon(shortcut->image));
                        //button->RedrawWindow(); causes freezing
                        button->Invalidate();
                    }
                }
            }
        }
        if (blink) {
            if (!blinkTimer) {
                blinkTimer = SetTimer(IDT_TIMER_SHORTCUTS_BLINK, 500, NULL);
                OnTimerShortcutsBlink();
            }
        }
    }
}

void Dialer::OnTimerShortcutsBlink()
{
    if (!blinkTimer) {
        return;
    }
    bool ringing = false;
    if (shortcuts.GetCount() == shortcutButtons.GetCount()) {
        for (int i = 0; i < shortcuts.GetCount(); i++) {
            Shortcut* shortcut = &shortcuts.GetAt(i);
            if (shortcut->ringing) {
                ringing = true;
                POSITION pos = shortcutButtons.FindIndex(i);
                CButton* button = shortcutButtons.GetAt(pos);
                if (::IsWindow(button->m_hWnd)) {
                    button->SetIcon(mainDlg->imageListStatus.ExtractIcon(blinkState ? shortcut->image : MSIP_CONTACT_ICON_BLANK));
                    //button->RedrawWindow();// crash on VM ?
                    button->Invalidate();
                }
            }
        }
    }
    if (!ringing) {
        blinkTimer = NULL;
        KillTimer(IDT_TIMER_CONTACTS_BLINK);
        blinkState = false;
    }
    else {
        blinkState = !blinkState;
    }
}

BOOL Dialer::OnInitDialog()
{
    CBaseDialog::OnInitDialog();
    m_ComboNumber.SubclassDlgItem(IDC_NUMBER, this); // Telrei: clean number display
    TelreiSetGlowButtons(m_ButtonCall.m_hWnd, m_ButtonEnd.m_hWnd); // Telrei: soft glow around Call / End

    if (langPack.rtl) {
        m_SliderCtrlOutput.ModifyStyleEx(0, WS_EX_LAYOUTRTL);
        m_SliderCtrlInput.ModifyStyleEx(0, WS_EX_LAYOUTRTL);
        GetDlgItem(IDC_NUMBER)->ModifyStyleEx(0, WS_EX_LAYOUTRTL);
    }

    CRect windowRect;
    GetWindowRect(windowRect);
    windowSize.x = windowRect.Width();
    windowSize.y = windowRect.Height();

    m_hCursorHand = ::LoadCursor(NULL, IDC_HAND);
    CFont* font = this->GetFont();
    LOGFONT lf;
    font->GetLogFont(&lf);

    lf.lfHeight = -MulDiv(11, dpiY, 96);
    m_font_shortcuts.CreateFontIndirect(&lf);

    TranslateDialog(this->m_hWnd);

    int a = MulDiv(100, dpiY, 96);
    if (a < 125) {
        m_ButtonVoicemail.LoadBitmaps(IDB_VMAIL_100, IDB_VMAIL_DOWN_100, IDB_VMAIL_FOCUS_100);
        m_ButtonVoicemailDisabled.LoadBitmaps(IDB_VMAIL_GREY_100, IDB_VMAIL_GREY_DOWN_100, IDB_VMAIL_GREY_FOCUS_100);
    }
    else if (a < 150) {
        m_ButtonVoicemail.LoadBitmaps(IDB_VMAIL_125, IDB_VMAIL_DOWN_125, IDB_VMAIL_FOCUS_125);
        m_ButtonVoicemailDisabled.LoadBitmaps(IDB_VMAIL_GREY_125, IDB_VMAIL_GREY_DOWN_125, IDB_VMAIL_GREY_FOCUS_125);
    }
    else if (a < 175) {
        m_ButtonVoicemail.LoadBitmaps(IDB_VMAIL_150, IDB_VMAIL_DOWN_150, IDB_VMAIL_FOCUS_150);
        m_ButtonVoicemailDisabled.LoadBitmaps(IDB_VMAIL_GREY_150, IDB_VMAIL_GREY_DOWN_150, IDB_VMAIL_GREY_FOCUS_150);
    }
    else {
        m_ButtonVoicemail.LoadBitmaps(IDB_VMAIL_175, IDB_VMAIL_DOWN_175, IDB_VMAIL_FOCUS_175);
        m_ButtonVoicemailDisabled.LoadBitmaps(IDB_VMAIL_GREY_175, IDB_VMAIL_GREY_DOWN_175, IDB_VMAIL_GREY_FOCUS_175);
    }
    m_ButtonVoicemail.SizeToContent();
    m_ButtonVoicemailDisabled.SizeToContent();

    m_ToolTip.Create(this);
    m_ToolTip.AddTool(&m_ButtonDialerRedial, Translate(_T("Redial")));
    m_ToolTip.AddTool(&m_ButtonDialerDelete, Translate(_T("Backspace")));
    m_ToolTip.AddTool(&m_ButtonDialerClear, Translate(_T("Clear")));
    LPCTSTR p = Translate(_T("Voicemail Number"));
    m_ToolTip.AddTool(&m_ButtonVoicemail, p);
    m_ToolTip.AddTool(&m_ButtonVoicemailDisabled, p);
    m_ToolTip.AddTool(GetDlgItem(IDC_TELREI_VM), Translate(_T("Voicemail")));
    m_ToolTip.Activate(TRUE);

    RebuildButtons(true);

    AutoMove(IDC_NUMBER, 0, 0, 100, 0);
    AutoMove(IDC_DIALER_DTMF, 100, 0, 0, 0);

    // Telrei: 4 rows of round keys, then the call row
    int height = 21;
    int height2 = height * 2;
    int height3 = height * 3;
    AutoMove(IDC_KEY_1, 0, 0, 33, height);
    AutoMove(IDC_KEY_4, 0, height, 33, height);
    AutoMove(IDC_KEY_7, 0, height2, 33, height);
    AutoMove(IDC_KEY_STAR, 0, height3, 33, height);
    AutoMove(IDC_KEY_2, 33, 0, 34, height);
    AutoMove(IDC_KEY_5, 33, height, 34, height);
    AutoMove(IDC_KEY_8, 33, height2, 34, height);
    AutoMove(IDC_KEY_0, 33, height3, 34, height);
    AutoMove(IDC_KEY_3, 67, 0, 33, height);
    AutoMove(IDC_KEY_6, 67, height, 33, height);
    AutoMove(IDC_KEY_9, 67, height2, 33, height);
    AutoMove(IDC_KEY_GRATE, 67, height3, 33, height);

    AutoMove(IDC_CALL, 50, 84, 0, 0);
    AutoMove(IDC_END, 50, 84, 0, 0);
    AutoMove(IDC_MESSAGE, 50, 84, 0, 0);
    // Telrei: the side buttons stay under the first and third key columns
    AutoMove(IDC_HOLD, 16.5, 84, 0, 0);
    AutoMove(IDC_REDIAL, 83.5, 84, 0, 0);
    AutoMove(IDC_DELETE, 83.5, 84, 0, 0);
    AutoMove(IDC_TRANSFER, 83.5, 84, 0, 0);
    AutoMove(IDC_TELREI_VM, 16.5, 84, 0, 0);

    AutoMove(IDC_BUTTON_MUTE_OUTPUT, 0, 100, 0, 0);
    AutoMove(IDC_BUTTON_MUTE_INPUT, 0, 100, 0, 0);
    AutoMove(IDC_VOLUME_INPUT, 0, 100, 100, 0);
    AutoMove(IDC_VOLUME_OUTPUT, 0, 100, 100, 0);
    AutoMove(IDC_BUTTON_MINUS_INPUT, 0, 100, 0, 0);
    AutoMove(IDC_BUTTON_MINUS_OUTPUT, 0, 100, 0, 0);
    AutoMove(IDC_BUTTON_PLUS_INPUT, 100, 100, 0, 0);
    AutoMove(IDC_BUTTON_PLUS_OUTPUT, 100, 100, 0, 0);
    AutoMove(IDC_DIALER_VOICEMAIL, 100, 100, 0, 0);
    AutoMove(IDC_DIALER_VOICEMAIL_DISABLED, 100, 100, 0, 0);

    DialedLoad();

    //--
    lf.lfHeight = -MulDiv(13, dpiY, 96);
    m_font_call.CreateFontIndirect(&lf);
    //--
    lf.lfHeight = -MulDiv(19, dpiY, 96);
    m_font.CreateFontIndirect(&lf);
    //--
    // Telrei: big number display
    {
        LOGFONT lfn = lf;
        lfn.lfHeight = -MulDiv(26, dpiY, 96);
        lfn.lfWeight = FW_NORMAL;
        StringCchCopy(lfn.lfFaceName, LF_FACESIZE, _T("Segoe UI"));
        m_font_number.CreateFontIndirect(&lfn);
    }
    //--
    CComboBox* combobox = (CComboBox*)GetDlgItem(IDC_NUMBER);
    combobox->SetWindowPos(NULL, 0, 0, combobox->GetDroppedWidth(), MulDiv(400, dpiY, 96), SWP_NOZORDER | SWP_NOMOVE);
    combobox->SetFont(&m_font_number);
    {
        CWnd* edit = combobox->GetWindow(GW_CHILD);
        if (edit) {
            edit->ModifyStyle(0, ES_CENTER);
        }
    }
    GetDlgItem(IDC_KEY_1)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_2)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_3)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_4)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_5)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_6)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_7)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_8)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_9)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_0)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_STAR)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_GRATE)->SetFont(&m_font);
    GetDlgItem(IDC_KEY_PLUS)->SetFont(&m_font);
    GetDlgItem(IDC_CLEAR)->SetFont(&m_font);
    GetDlgItem(IDC_REDIAL)->SetFont(&m_font);
    GetDlgItem(IDC_DELETE)->SetFont(&m_font);

    m_ButtonCall.m_FaceColor = _GLOBAL_DIALER_CALL_COLOR;
    m_ButtonCall.m_TextColor = RGB(255, 255, 255);
    m_ButtonEnd.m_FaceColor = _GLOBAL_DIALER_END_COLOR;
    m_ButtonEnd.m_TextColor = RGB(255, 255, 255);
    m_ButtonEnd.EnableWindow(m_ButtonEnd.IsWindowEnabled());
    m_ButtonCall.SetFont(&m_font_call);
    m_ButtonEnd.SetFont(&m_font_call);
    m_ButtonCall.m_glyph = TELREI_GLYPH_PHONE; // Telrei: phone icon instead of the word Call
    m_ButtonEnd.m_glyph = TELREI_GLYPH_HANGUP;
    m_ButtonEnd.ShowWindow(SW_HIDE);
    m_ButtonEnd.EnableWindow(TRUE);

    muteOutput = FALSE;
    muteInput = FALSE;

    //    m_SliderCtrlInput.IsDark = lastDark == 1;
    //    m_SliderCtrlOutput.IsDark = m_SliderCtrlInput.IsDark;

    m_SliderCtrlOutput.SetRange(0, 100);
    m_SliderCtrlOutput.SetPos(accountSettings.volumeOutput);

    m_SliderCtrlInput.SetRange(0, 100);
    m_SliderCtrlInput.SetPos(accountSettings.volumeInput);

    m_hIconMuteOutput = LoadImageIcon(IDI_MUTE_OUTPUT, 16, 16);
    ((CButton*)GetDlgItem(IDC_BUTTON_MUTE_OUTPUT))->SetIcon(m_hIconMuteOutput);
    m_hIconMutedOutput = LoadImageIcon(IDI_MUTED_OUTPUT, 16, 16);

    m_hIconMuteInput = LoadImageIcon(IDI_MUTE_INPUT, 16, 16);
    ((CButton*)GetDlgItem(IDC_BUTTON_MUTE_INPUT))->SetIcon(m_hIconMuteInput);
    m_hIconMutedInput = LoadImageIcon(IDI_MUTED_INPUT, 16, 16);

    m_hIconHold = LoadImageIcon(IDI_HOLD, 16, 16);
    m_hIconResume = LoadImageIcon(IDI_RESUME, 16, 16);
    ((CButton*)GetDlgItem(IDC_HOLD))->SetIcon(m_hIconHold);
    m_hIconTransfer = LoadImageIcon(IDI_TRANSFER, 16, 16);
    m_ButtonTransfer.SetIcon(m_hIconTransfer);
#ifdef _GLOBAL_VIDEO
    m_hIconVideo = LoadImageIcon(IDI_VIDEO, 16, 16);
    ((CButton*)GetDlgItem(IDC_VIDEO_CALL))->SetIcon(m_hIconVideo);
#endif
    m_hIconMessage = LoadImageIcon(IDI_MESSAGE, 16, 16);
    ((CButton*)GetDlgItem(IDC_MESSAGE))->SetIcon(m_hIconMessage);

    UpdateCallButton();

    return TRUE;
}

int Dialer::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (mainDlg->widthAdd || mainDlg->heightAdd) {
        SetWindowPos(NULL, 0, 0, lpCreateStruct->cx + mainDlg->widthAdd, lpCreateStruct->cy + mainDlg->heightAdd, SWP_NOMOVE | SWP_NOZORDER);
    }
    if (langPack.rtl) {
        ModifyStyleEx(WS_EX_LAYOUTRTL, 0);
    }
    return CBaseDialog::OnCreate(lpCreateStruct);
}

void Dialer::OnDestroy()
{
    KillTimer(IDT_TIMER_VU_METER);
    CBaseDialog::OnDestroy();
}

void Dialer::PostNcDestroy()
{
    CBaseDialog::PostNcDestroy();
}

BEGIN_MESSAGE_MAP(Dialer, CBaseDialog)
    ON_BN_CLICKED(IDOK, OnBnClickedOk)
    ON_BN_CLICKED(IDCANCEL, OnBnClickedCancel)
    ON_WM_SETCURSOR()
    ON_WM_CTLCOLOR()
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
    ON_WM_DRAWITEM()
    ON_NOTIFY(NM_CUSTOMDRAW, IDC_HOLD, &Dialer::OnCustomDrawRound)
    ON_NOTIFY(NM_CUSTOMDRAW, IDC_TRANSFER, &Dialer::OnCustomDrawRound)
    ON_BN_CLICKED(IDC_DIALER_DND, &Dialer::OnBnClickedDND)
    ON_BN_CLICKED(IDC_DIALER_FWD, &Dialer::OnBnClickedFWD)
    ON_BN_CLICKED(IDC_DIALER_AA, &Dialer::OnBnClickedAA)
    ON_BN_CLICKED(IDC_DIALER_AC, &Dialer::OnBnClickedAC)
    ON_BN_CLICKED(IDC_DIALER_CONF, &Dialer::OnBnClickedConf)
    ON_BN_CLICKED(IDC_DIALER_REC, &Dialer::OnBnClickedRec)
    ON_BN_CLICKED(IDC_DIALER_VOICEMAIL, OnBnClickedVoicemail)
    ON_BN_CLICKED(IDC_TELREI_VM, OnBnClickedVoicemail)
    ON_BN_CLICKED(IDC_TELREI_MSG, OnBnClickedMessage)
    ON_BN_CLICKED(IDC_DIALER_VOICEMAIL_DISABLED, OnBnClickedVoicemail)
    ON_BN_CLICKED(IDC_BUTTON_PLUS_INPUT, &Dialer::OnBnClickedPlusInput)
    ON_BN_CLICKED(IDC_BUTTON_MINUS_INPUT, &Dialer::OnBnClickedMinusInput)
    ON_BN_CLICKED(IDC_BUTTON_PLUS_OUTPUT, &Dialer::OnBnClickedPlusOutput)
    ON_BN_CLICKED(IDC_BUTTON_MINUS_OUTPUT, &Dialer::OnBnClickedMinusOutput)
    ON_BN_CLICKED(IDC_BUTTON_MUTE_OUTPUT, &Dialer::OnBnClickedMuteOutput)
    ON_BN_CLICKED(IDC_BUTTON_MUTE_INPUT, &Dialer::OnBnClickedMuteInput)
    ON_COMMAND_RANGE(IDC_SHORTCUT_RANGE, IDC_SHORTCUT_RANGE + 99, &Dialer::OnBnClickedShortcut)
    ON_WM_RBUTTONUP()
    ON_WM_LBUTTONUP()
    ON_WM_MOUSEMOVE()

    ON_BN_CLICKED(IDC_CALL, OnBnClickedCall)
    ON_BN_CLICKED(IDC_DIALER_DTMF, OnBnClickedDTMF)
#ifdef _GLOBAL_VIDEO
    ON_BN_CLICKED(IDC_VIDEO_CALL, OnBnClickedVideoCall)
#endif
    ON_BN_CLICKED(IDC_MESSAGE, OnBnClickedMessage)
    ON_BN_CLICKED(IDC_HOLD, OnBnClickedHold)
    ON_BN_CLICKED(IDC_TRANSFER, OnBnClickedTransfer)
    ON_BN_CLICKED(IDC_END, OnBnClickedEnd)
    ON_CBN_EDITCHANGE(IDC_NUMBER, &Dialer::OnCbnEditchangeComboAddr)
    ON_CBN_SELCHANGE(IDC_NUMBER, &Dialer::OnCbnSelchangeComboAddr)

    ON_BN_CLICKED(IDC_KEY_1, &Dialer::OnBnClickedKey1)
    ON_BN_CLICKED(IDC_KEY_2, &Dialer::OnBnClickedKey2)
    ON_BN_CLICKED(IDC_KEY_3, &Dialer::OnBnClickedKey3)
    ON_BN_CLICKED(IDC_KEY_4, &Dialer::OnBnClickedKey4)
    ON_BN_CLICKED(IDC_KEY_5, &Dialer::OnBnClickedKey5)
    ON_BN_CLICKED(IDC_KEY_6, &Dialer::OnBnClickedKey6)
    ON_BN_CLICKED(IDC_KEY_7, &Dialer::OnBnClickedKey7)
    ON_BN_CLICKED(IDC_KEY_8, &Dialer::OnBnClickedKey8)
    ON_BN_CLICKED(IDC_KEY_9, &Dialer::OnBnClickedKey9)
    ON_BN_CLICKED(IDC_KEY_STAR, &Dialer::OnBnClickedKeyStar)
    ON_BN_CLICKED(IDC_KEY_0, &Dialer::OnBnClickedKey0)
    ON_BN_CLICKED(IDC_KEY_GRATE, &Dialer::OnBnClickedKeyGrate)
    ON_BN_CLICKED(IDC_REDIAL, &Dialer::OnBnClickedRedial)
    ON_BN_CLICKED(IDC_DELETE, &Dialer::OnBnClickedDelete)
    ON_BN_CLICKED(IDC_KEY_PLUS, &Dialer::OnBnClickedKeyPlus)
    ON_BN_CLICKED(IDC_CLEAR, &Dialer::OnBnClickedClear)
    ON_WM_HSCROLL()
    ON_WM_CREATE()
    ON_WM_DESTROY()
    ON_WM_TIMER()
END_MESSAGE_MAP()

void Dialer::SetName(CString str)
{
}

void Dialer::UpdateVoicemailButton(bool hasMail)
{
    if (m_hasVoicemail != hasMail) {
        m_hasVoicemail = hasMail;
    }
    // Telrei: voicemail is the round button left of Call; the old bitmaps stay hidden
    if (m_ButtonVoicemail.m_hWnd) m_ButtonVoicemail.ShowWindow(SW_HIDE);
    if (m_ButtonVoicemailDisabled.m_hWnd) m_ButtonVoicemailDisabled.ShowWindow(SW_HIDE);
    if (::IsWindow(m_hWnd) && GetDlgItem(IDC_TELREI_VM)) GetDlgItem(IDC_TELREI_VM)->Invalidate();
    if (false) {
        if (hasMail) {
            m_ButtonVoicemailDisabled.ShowWindow(SW_HIDE);
            m_ButtonVoicemail.ShowWindow(SW_SHOW);
        }
        else {
            m_ButtonVoicemail.ShowWindow(SW_HIDE);
            m_ButtonVoicemailDisabled.ShowWindow(SW_SHOW);
        }
    }
    else {
        m_ButtonVoicemail.ShowWindow(SW_HIDE);
        m_ButtonVoicemailDisabled.ShowWindow(SW_HIDE);
    }
}

void Dialer::OnTimer(UINT_PTR TimerVal)
{
    if (TimerVal == IDT_TIMER_VU_METER) {
        TimerVuMeter();
    }
    if (TimerVal == IDT_TIMER_DTMF) {
        KillTimer(IDT_TIMER_DTMF);
        DTMF(digitsDTMFDelayed);
        digitsDTMFDelayed.Empty();
    }
    if (TimerVal == IDT_TIMER_SHORTCUTS_BLINK) {
        OnTimerShortcutsBlink();
    }
}

BOOL Dialer::PreTranslateMessage(MSG * pMsg)
{
    if (m_ToolTip) {
        m_ToolTip.RelayEvent(pMsg);
    }

    BOOL catched = FALSE;
    BOOL isEdit = FALSE;
    CEdit* edit = NULL;
    if (pMsg->message == WM_CHAR || (pMsg->message == WM_KEYDOWN && pMsg->wParam == VK_ESCAPE)) {
        CComboBox* combobox = (CComboBox*)GetDlgItem(IDC_NUMBER);
        edit = (CEdit*)FindWindowEx(combobox->m_hWnd, NULL, _T("EDIT"), NULL);
        isEdit = !edit || edit == GetFocus();
    }
    if (pMsg->message == WM_CHAR)
    {
        if (pMsg->wParam == 48)
        {
            if (!isEdit) {
                GotoDlgCtrl(GetDlgItem(IDC_KEY_0));
                OnBnClickedKey0();
                catched = TRUE;
            }
            else {
                DTMF(_T("0"));
            }
        }
        else if (pMsg->wParam == 49)
        {
            if (!isEdit) {
                GotoDlgCtrl(GetDlgItem(IDC_KEY_1));
                OnBnClickedKey1();
                catched = TRUE;
            }
            else {
                DTMF(_T("1"));
            }
        }
        else if (pMsg->wParam == 50)
        {
            if (!isEdit) {
                GotoDlgCtrl(GetDlgItem(IDC_KEY_2));
                OnBnClickedKey2();
                catched = TRUE;
            }
            else {
                DTMF(_T("2"));
            }
        }
        else if (pMsg->wParam == 51)
        {
            if (!isEdit) {
                GotoDlgCtrl(GetDlgItem(IDC_KEY_3));
                OnBnClickedKey3();
                catched = TRUE;
            }
            else {
                DTMF(_T("3"));
            }
        }
        else if (pMsg->wParam == 52)
        {
            if (!isEdit) {
                GotoDlgCtrl(GetDlgItem(IDC_KEY_4));
                OnBnClickedKey4();
                catched = TRUE;
            }
            else {
                DTMF(_T("4"));
            }
        }
        else if (pMsg->wParam == 53)
        {
            if (!isEdit) {
                GotoDlgCtrl(GetDlgItem(IDC_KEY_5));
                OnBnClickedKey5();
                catched = TRUE;
            }
            else {
                DTMF(_T("5"));
            }
        }
        else if (pMsg->wParam == 54)
        {
            if (!isEdit) {
                GotoDlgCtrl(GetDlgItem(IDC_KEY_6));
                OnBnClickedKey6();
                catched = TRUE;
            }
            else {
                DTMF(_T("6"));
            }
        }
        else if (pMsg->wParam == 55)
        {
            if (!isEdit) {
                GotoDlgCtrl(GetDlgItem(IDC_KEY_7));
                OnBnClickedKey7();
                catched = TRUE;
            }
            else {
                DTMF(_T("7"));
            }
        }
        else if (pMsg->wParam == 56)
        {
            if (!isEdit) {
                GotoDlgCtrl(GetDlgItem(IDC_KEY_8));
                OnBnClickedKey8();
                catched = TRUE;
            }
            else {
                DTMF(_T("8"));
            }
        }
        else if (pMsg->wParam == 57)
        {
            if (!isEdit) {
                GotoDlgCtrl(GetDlgItem(IDC_KEY_9));
                OnBnClickedKey9();
                catched = TRUE;
            }
            else {
                DTMF(_T("9"));
            }
        }
        else if (pMsg->wParam == 35 || pMsg->wParam == 47)
        {
            if (!isEdit) {
                GotoDlgCtrl(GetDlgItem(IDC_KEY_GRATE));
                OnBnClickedKeyGrate();
                catched = TRUE;
            }
            else {
                DTMF(_T("#"));
            }
        }
        else if (pMsg->wParam == 42)
        {
            if (!isEdit) {
                GotoDlgCtrl(GetDlgItem(IDC_KEY_STAR));
                OnBnClickedKeyStar();
                catched = TRUE;
            }
            else {
                DTMF(_T("*"));
            }
        }
        else if (pMsg->wParam == 43)
        {
            if (!isEdit) {
                GotoDlgCtrl(GetDlgItem(IDC_KEY_PLUS));
                OnBnClickedKeyPlus();
                catched = TRUE;
            }
        }
        else if (pMsg->wParam == 8 || pMsg->wParam == 45)
        {
            if (!isEdit)
            {
                GotoDlgCtrl(GetDlgItem(IDC_DELETE));
                OnBnClickedDelete();
                catched = TRUE;
            }
        }
        else if (pMsg->wParam == 46)
        {
            if (!isEdit)
            {
                Input(_T("."), TRUE);
                catched = TRUE;
            }
        }
    }
    else if (pMsg->message == WM_KEYDOWN) {
        if (pMsg->wParam == VK_ESCAPE) {
            WINDOWINFO wndInfo;
            m_ButtonEnd.GetWindowInfo(&wndInfo);
            bool isEndVisisble = wndInfo.dwStyle & WS_VISIBLE;
            if (accountSettings.singleMode && isEndVisisble) {
                OnBnClickedEnd();
                catched = TRUE;
            }
            else {
                if (!isEdit) {
                    GotoDlgCtrl(GetDlgItem(IDC_NUMBER));
                    catched = TRUE;
                }
                if (edit) {
                    CString str;
                    edit->GetWindowText(str);
                    if (!str.IsEmpty()) {
                        Clear();
                        catched = TRUE;
                    }
                }
            }
        }
    }
    if (!catched)
    {
        return CBaseDialog::PreTranslateMessage(pMsg);
    }
    else {
        return TRUE;
    }
}

void Dialer::OnDrawItem(int nIDCtl, LPDRAWITEMSTRUCT d)
{
    if (nIDCtl == IDC_TELREI_VM) {
        // Telrei: round voicemail button, red dot when there is new voicemail
        UINT st = (d->itemState & ODS_SELECTED) ? TELREI_BS_PRESSED : 0;
        TelreiDrawRoundButton(d->hDC, d->hwndItem, d->rcItem, st, TELREI_ICON_VOICEMAIL, m_hasVoicemail);
        return;
    }
    if (nIDCtl != IDC_MESSAGE) {
        CBaseDialog::OnDrawItem(nIDCtl, d);
        return;
    }
    // Telrei: round message button with a chat bubble
    CDC* dc = CDC::FromHandle(d->hDC);
    CRect rt(d->rcItem);
    TelreiPaintBackground(d->hDC, d->hwndItem, rt);
    bool enabled = (d->itemState & ODS_DISABLED) == 0;
    bool pressed = (d->itemState & ODS_SELECTED) != 0;
    COLORREF face = pressed ? TELREI_BLUE : TELREI_KEY;
    COLORREF fg = enabled ? TELREI_TEXT : TELREI_LETTERS;
    TelreiGdiplusStart();
    Gdiplus::Graphics g(d->hDC);
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHighQuality);
    int gap = MulDiv(3, dpiY, 96);
    float dia = (float)(min(rt.Width(), rt.Height()) - gap * 2);
    float cx = rt.left + rt.Width() / 2.0f;
    float cy = rt.top + rt.Height() / 2.0f;
    Gdiplus::SolidBrush fill(TelreiColor(face));
    Gdiplus::Pen ring(TelreiColor(pressed ? TELREI_BLUE : TELREI_BORDER), 1.0f);
    g.FillEllipse(&fill, cx - dia / 2, cy - dia / 2, dia, dia);
    g.DrawEllipse(&ring, cx - dia / 2, cy - dia / 2, dia - 1, dia - 1);
    float w = dia * 0.46f, h = dia * 0.32f, r = h * 0.35f;
    float bx = cx - w / 2, by = cy - h / 2 - dia * 0.04f;
    Gdiplus::GraphicsPath path;
    path.AddArc(bx, by, r * 2, r * 2, 180, 90);
    path.AddArc(bx + w - r * 2, by, r * 2, r * 2, 270, 90);
    path.AddArc(bx + w - r * 2, by + h - r * 2, r * 2, r * 2, 0, 90);
    path.AddLine(bx + w * 0.42f, by + h, bx + w * 0.22f, by + h + dia * 0.10f);
    path.AddLine(bx + w * 0.22f, by + h + dia * 0.10f, bx + w * 0.26f, by + h);
    path.AddArc(bx, by + h - r * 2, r * 2, r * 2, 90, 90);
    path.CloseFigure();
    Gdiplus::Pen pen(TelreiColor(fg), max(1.4f, dia / 26.0f));
    pen.SetLineJoin(Gdiplus::LineJoinRound);
    g.DrawPath(&pen, &path);
}

void Dialer::OnPaint()
{
    // Telrei: faded background everywhere except on top of the child controls
    CPaintDC dc(this);
    CRect cr;
    GetClientRect(&cr);
    int saved = dc.SaveDC();
    for (CWnd* c = GetWindow(GW_CHILD); c; c = c->GetWindow(GW_HWNDNEXT)) {
        if (c->IsWindowVisible()) {
            CRect r;
            c->GetWindowRect(&r);
            ScreenToClient(&r);
            dc.ExcludeClipRect(&r);
        }
    }
    TelreiPaintBackground(dc.m_hDC, m_hWnd, cr);
    dc.RestoreDC(saved);
}

BOOL Dialer::OnEraseBkgnd(CDC* /*pDC*/)
{
    // Telrei: OnPaint draws the background
    return TRUE;
}

void Dialer::OnCustomDrawRound(NMHDR* pNMHDR, LRESULT* pResult)
{
    // Telrei: Hold and Transfer are drawn as round buttons; they keep their normal behavior
    LPNMCUSTOMDRAW cd = (LPNMCUSTOMDRAW)pNMHDR;
    *pResult = CDRF_DODEFAULT;
    if (cd->dwDrawStage != CDDS_PREERASE && cd->dwDrawStage != CDDS_PREPAINT) {
        return;
    }
    HWND hwnd = pNMHDR->hwndFrom;
    RECT rc;
    ::GetClientRect(hwnd, &rc);
    UINT st = 0;
    if (!::IsWindowEnabled(hwnd)) {
        st |= TELREI_BS_DISABLED;
    }
    if (cd->uItemState & CDIS_SELECTED) {
        st |= TELREI_BS_PRESSED;
    }
    if (cd->uItemState & CDIS_HOT) {
        st |= TELREI_BS_HOT;
    }
    UINT icon = TELREI_ICON_TRANSFER;
    if (pNMHDR->idFrom == IDC_HOLD) {
        bool held = ::SendMessage(hwnd, BM_GETCHECK, 0, 0) == BST_CHECKED;
        if (held) {
            st |= TELREI_BS_ACTIVE;
        }
        icon = held ? TELREI_GLYPH_PLAY : TELREI_GLYPH_PAUSE;
    }
    TelreiDrawRoundButton(cd->hdc, hwnd, rc, st, icon, false);
    *pResult = CDRF_SKIPDEFAULT;
}

HBRUSH Dialer::OnCtlColor(CDC * pDC, CWnd * pWnd, UINT nCtlColor)
{
    HBRUSH br = CBaseDialog::OnCtlColor(pDC, pWnd, nCtlColor);
    if (nCtlColor == CTLCOLOR_EDIT && pWnd && pWnd->GetParent() == &m_ComboNumber) {
        // Telrei: number blends into the navy background
        static HBRUSH glass = CreateSolidBrush(TELREI_GLASS); // Telrei: glass panel color
        pDC->SetTextColor(TELREI_TEXT);
        pDC->SetBkColor(TELREI_GLASS);
        return glass;
    }
    if (pWnd == &m_ButtonMinusInput
        || pWnd == &m_ButtonMinusOutput
        || pWnd == &m_ButtonPlusInput
        || pWnd == &m_ButtonPlusOutput
        ) {
        pDC->SetTextColor(TELREI_TEXT_MUTED);
    }
    return br;
}

void Dialer::OnBnClickedOk()
{
    WINDOWINFO wndInfo;
    m_ButtonEnd.GetWindowInfo(&wndInfo);
    bool isEndVisisble = wndInfo.dwStyle & WS_VISIBLE;
    if (accountSettings.singleMode && isEndVisisble) {
        if (m_ButtonEnd.IsWindowEnabled()) {
            OnBnClickedEnd();
        }
    }
    else {
        OnBnClickedCall();
    }
}

void Dialer::OnBnClickedCancel()
{
    mainDlg->ShowWindow(SW_HIDE);
}

void Dialer::DTMFDelayed(CString digits, int delay)
{
    digitsDTMFDelayed = digits;
    SetTimer(IDT_TIMER_DTMF, delay, NULL);
}

void Dialer::DTMF(CString digits, bool force)
{
    bool delayed = false;
    if (digits.Right(1) == _T("?")) {
        digits = digits.Left(digits.GetLength() - 1);
        delayed = true;
    }
    pjsua_call_id call_id = PJSUA_INVALID_ID;
    MessagesContact* messagesContact = mainDlg->messagesDlg->GetMessageContact();
    if (messagesContact && messagesContact->callId != -1) {
        call_id = messagesContact->callId;
        if (delayed) {
            SetDTMF(digits);
        }
    }
    if (!delayed) {
        WINDOWINFO wndInfo;
        GetDlgItem(IDC_DIALER_DTMF)->GetWindowInfo(&wndInfo);
        bool isButtonVisisble = wndInfo.dwStyle & WS_VISIBLE;
        if (isButtonVisisble && !force) {
            return;
        }
        msip_call_dial_dtmf(call_id, digits);
    }
}

void Dialer::SetDTMF(CString digits)
{
    CComboBox* combobox = (CComboBox*)GetDlgItem(IDC_NUMBER);
    CButton* button = (CButton*)GetDlgItem(IDC_DIALER_DTMF);
    CRect rect;
    combobox->GetWindowRect(rect);
    CRect buttonRect;
    button->GetWindowRect(buttonRect);

    WINDOWINFO wndInfo;
    button->GetWindowInfo(&wndInfo);
    bool isButtonVisisble = wndInfo.dwStyle & WS_VISIBLE;

    if (!digits.IsEmpty()) {
        SetNumber(digits);
        if (!isButtonVisisble) {
            button->SetWindowPos(NULL, 0, 0, buttonRect.Width(), rect.Height(), SWP_NOZORDER | SWP_NOMOVE);
            combobox->SetWindowPos(NULL, 0, 0, rect.Width() - buttonRect.Width(), rect.Height(), SWP_NOZORDER | SWP_NOMOVE);
            GetDlgItem(IDC_DIALER_DTMF)->ShowWindow(SW_SHOW);
        }
    }
    else {
        CString old;
        combobox->GetWindowText(old);
        if (!old.IsEmpty()) {
            SetNumber(_T(""));
        }
        if (isButtonVisisble) {
            button->ShowWindow(SW_HIDE);
            combobox->SetWindowPos(NULL, 0, 0, rect.Width() + buttonRect.Width(), rect.Height(), SWP_NOZORDER | SWP_NOMOVE);
        }
    }
}

void Dialer::Input(CString digits, BOOL disableDTMF)
{
    if (!disableDTMF) {
        DTMF(digits);
    }
    CComboBox* combobox = (CComboBox*)GetDlgItem(IDC_NUMBER);
    CEdit* edit = (CEdit*)FindWindowEx(combobox->m_hWnd, NULL, _T("EDIT"), NULL);
    if (edit) {
        int nLength = edit->GetWindowTextLength();
        edit->SetSel(nLength, nLength);
        edit->ReplaceSel(digits);
    }
}

void Dialer::DialedClear()
{
    CComboBox* combobox = (CComboBox*)GetDlgItem(IDC_NUMBER);
    combobox->ResetContent();
    combobox->Clear();
}
void Dialer::DialedLoad()
{
    CComboBox* combobox = (CComboBox*)GetDlgItem(IDC_NUMBER);
    CString key;
    CString val;
    LPTSTR ptr = val.GetBuffer(256);
    int i = 0;
    while (TRUE) {
        key.Format(_T("%d"), i);
        if (GetPrivateProfileString(_T("Dialed"), key, NULL, ptr, 256, accountSettings.iniFile)) {
            combobox->AddString(ptr);
        }
        else {
            break;
        }
        i++;
    }
}

void Dialer::DialedSave(CComboBox * combobox)
{
    CString key;
    CString val;
    WritePrivateProfileString(_T("Dialed"), NULL, NULL, accountSettings.iniFile);
    for (int i = 0; i < combobox->GetCount(); i++)
    {
        int n = combobox->GetLBTextLen(i);
        combobox->GetLBText(i, val.GetBuffer(n));
        val.ReleaseBuffer();

        key.Format(_T("%d"), i);
        WritePrivateProfileString(_T("Dialed"), key, val, accountSettings.iniFile);
    }
}

void Dialer::DialedAdd(CString number)
{
    CComboBox* combobox = (CComboBox*)GetDlgItem(IDC_NUMBER);
    int pos = combobox->FindStringExact(-1, number);
    if (pos == CB_ERR || pos > 0) {
        if (pos > 0) {
            combobox->DeleteString(pos);
        }
        else if (combobox->GetCount() >= 10)
        {
            combobox->DeleteString(combobox->GetCount() - 1);
        }
        combobox->InsertString(0, number);
        combobox->SetCurSel(0);
    }
    DialedSave(combobox);
}

void Dialer::SetNumber(CString number, int callsCount)
{
    CComboBox* combobox = (CComboBox*)GetDlgItem(IDC_NUMBER);
    CString old;
    combobox->GetWindowText(old);
    if (old.IsEmpty() || number.Find(old) != 0) {
        //if (!number.IsEmpty()) {
        //    number.AppendChar(' '); // prevent combobox autocomplete
        //}
        combobox->SetWindowText(number);
    }
    UpdateCallButton(0, callsCount);
    delayedDTMF = false;
}

void Dialer::UpdateCallButton(BOOL forse, int callsCount)
{
    int len;
    if (!forse) {
        CComboBox* combobox = (CComboBox*)GetDlgItem(IDC_NUMBER);
        len = combobox->GetWindowTextLength();
    }
    else {
        len = 1;
    }
    bool state = false;
    if (accountSettings.singleMode) {
        if (callsCount == -1) {
            callsCount = mainDlg->messagesDlg->GetCallsCount();
        }
        bool isEndVisisble = false;
        WINDOWINFO wndInfo;
        m_ButtonEnd.GetWindowInfo(&wndInfo);
        isEndVisisble = wndInfo.dwStyle & WS_VISIBLE;
        if (callsCount) {
            if (!isEndVisisble) {
                m_ButtonCall.ShowWindow(SW_HIDE);
#ifdef _GLOBAL_VIDEO
                GetDlgItem(IDC_VIDEO_CALL)->ShowWindow(SW_HIDE);
#endif
                GetDlgItem(IDC_TELREI_VM)->ShowWindow(SW_HIDE);
                GetDlgItem(IDC_HOLD)->ShowWindow(SW_SHOW);
                m_ButtonTransfer.ShowWindow(SW_SHOW);
                m_ButtonEnd.ShowWindow(SW_SHOW);
                GotoDlgCtrl(GetDlgItem(IDC_END));
                TelreiGlowChanged(); // Telrei: glow turns red with the End button
            }
        }
        else {
            if (isEndVisisble) {
                GetDlgItem(IDC_HOLD)->ShowWindow(SW_HIDE);
                m_ButtonTransfer.ShowWindow(SW_HIDE);
                m_ButtonEnd.ShowWindow(SW_HIDE);

                m_ButtonCall.ShowWindow(SW_SHOW);
#ifdef _GLOBAL_VIDEO
                GetDlgItem(IDC_VIDEO_CALL)->ShowWindow(SW_SHOW);
#endif
                GetDlgItem(IDC_TELREI_VM)->ShowWindow(SW_SHOW);
                TelreiGlowChanged(); // Telrei: glow back to blue with the Call button
            }
        }
        state = callsCount || len ? true : false;

    }
    else {
        state = len ? true : false;
    }
    m_ButtonCall.EnableWindow(state);
#ifdef _GLOBAL_VIDEO
    if (accountSettings.disableVideo) {
        GetDlgItem(IDC_VIDEO_CALL)->EnableWindow(false);
    }
    else {
        GetDlgItem(IDC_VIDEO_CALL)->EnableWindow(state);
    }
#endif
    if (accountSettings.disableMessaging) {
        GetDlgItem(IDC_MESSAGE)->EnableWindow(false);
    }
    else {
        GetDlgItem(IDC_MESSAGE)->EnableWindow(state);
    }
    if (::IsWindow(m_ButtonMsg.m_hWnd)) {
        m_ButtonMsg.EnableWindow(state && !accountSettings.disableMessaging);
    }
    CButton* buttonRedial = (CButton*)GetDlgItem(IDC_REDIAL);
    CButton* buttonDelete = (CButton*)GetDlgItem(IDC_DELETE);
    if (m_ButtonEnd.IsWindowVisible()) {
        // Telrei: transfer uses this spot during a call
        buttonDelete->ShowWindow(SW_HIDE);
        buttonRedial->ShowWindow(SW_HIDE);
    }
    else if (!state) {
        buttonDelete->ShowWindow(SW_HIDE);
        buttonRedial->ShowWindow(SW_SHOW);
    }
    else {
        buttonRedial->ShowWindow(SW_HIDE);
        buttonDelete->ShowWindow(SW_SHOW);
    }
    if (!len) {
        SetDTMF(_T(""));
    }
}

void Dialer::Action(DialerActions action)
{
    CString number;
    CComboBox* combobox = (CComboBox*)GetDlgItem(IDC_NUMBER);
    combobox->GetWindowText(number);
    number.Trim();
    if (!number.IsEmpty()) {
        CString numberLocal = number;
        bool res = false;
        if (action != ACTION_MESSAGE) {
            res = mainDlg->MakeCall(numberLocal, action == ACTION_VIDEO_CALL);
        }
        else {
            res = mainDlg->MessagesOpen(numberLocal);
        }
        if (res) {
            //-- save dialed in combobox
            DialedAdd(number);
            if (!accountSettings.singleMode) {
                Clear();
            }
            //-- end
        }
    }
}

void Dialer::Clear(bool update)
{
    CComboBox* combobox = (CComboBox*)GetDlgItem(IDC_NUMBER);
    combobox->SetCurSel(-1);
    if (update) {
        UpdateCallButton();
    }
}

void Dialer::OnBnClickedCall()
{
    Action(ACTION_CALL);
}

void Dialer::OnBnClickedDTMF()
{
    CString number;
    CComboBox* combobox = (CComboBox*)GetDlgItem(IDC_NUMBER);
    combobox->GetWindowText(number);
    number.Trim();
    if (!number.IsEmpty()) {
        DTMF(number, true);
        SetDTMF(_T(""));
    }
}

#ifdef _GLOBAL_VIDEO
void Dialer::OnBnClickedVideoCall()
{
    Action(ACTION_VIDEO_CALL);
}
#endif

void Dialer::OnBnClickedMessage()
{
    Action(ACTION_MESSAGE);
}

void Dialer::OnBnClickedHold()
{
    mainDlg->messagesDlg->OnBnClickedHold();
}

void Dialer::OnBnClickedTransfer()
{
    mainDlg->OpenTransferDlg(mainDlg, MSIP_ACTION_TRANSFER);
}

void Dialer::OnBnClickedEnd()
{
    MessagesContact* messagesContact = mainDlg->messagesDlg->GetMessageContact();
    if (messagesContact && messagesContact->callId != -1) {
        msip_call_end(messagesContact->callId);
    }
    else {
        msip_call_hangup_all_noincoming();
    }
}

void Dialer::OnCbnEditchangeComboAddr()
{
    UpdateCallButton();
}

void Dialer::OnCbnSelchangeComboAddr()
{
    UpdateCallButton(TRUE);
}

void Dialer::OnBnClickedKey1()
{
    Input(_T("1"));
}

void Dialer::OnBnClickedKey2()
{
    Input(_T("2"));
}

void Dialer::OnBnClickedKey3()
{
    Input(_T("3"));
}

void Dialer::OnBnClickedKey4()
{
    Input(_T("4"));
}

void Dialer::OnBnClickedKey5()
{
    Input(_T("5"));
}

void Dialer::OnBnClickedKey6()
{
    Input(_T("6"));
}

void Dialer::OnBnClickedKey7()
{
    Input(_T("7"));
}

void Dialer::OnBnClickedKey8()
{
    Input(_T("8"));
}

void Dialer::OnBnClickedKey9()
{
    Input(_T("9"));
}

void Dialer::OnBnClickedKeyStar()
{
    Input(_T("*"));
}

void Dialer::OnBnClickedKey0()
{
    Input(_T("0"));
}

void Dialer::OnBnClickedKeyGrate()
{
    Input(_T("#"));
}

void Dialer::OnBnClickedRedial()
{
    mainDlg->Redial();
}

void Dialer::OnBnClickedDelete()
{
    CComboBox* combobox = (CComboBox*)GetDlgItem(IDC_NUMBER);
    CEdit* edit = (CEdit*)FindWindowEx(combobox->m_hWnd, NULL, _T("EDIT"), NULL);
    if (edit) {
        int nLength = edit->GetWindowTextLength();
        edit->SetSel(nLength - 1, nLength);
        edit->ReplaceSel(_T(""));
    }
}

void Dialer::OnBnClickedKeyPlus()
{
    Input(_T("+"), TRUE);
}

void Dialer::OnBnClickedClear()
{
    Clear();
}

void Dialer::OnLButtonUp(UINT nFlags, CPoint pt)
{
}

void Dialer::OnRButtonUp(UINT nFlags, CPoint pt)
{
}

void Dialer::OnMouseMove(UINT nFlags, CPoint pt)
{
}

void Dialer::MuteOutput(bool state)
{
    CButton* button = (CButton*)GetDlgItem(IDC_BUTTON_MUTE_OUTPUT);
    button->SetCheck(!state ? BST_CHECKED : BST_UNCHECKED);
    OnBnClickedMuteOutput();
}

void Dialer::MuteInput(bool state)
{
    CButton* button = (CButton*)GetDlgItem(IDC_BUTTON_MUTE_INPUT);
    button->SetCheck(!state ? BST_CHECKED : BST_UNCHECKED);
    OnBnClickedMuteInput();
}

void Dialer::SetLevel(bool output, int pos)
{
    // Telrei: used by the gear menu
    CLevelsSliderCtrl* slider = output ? &m_SliderCtrlOutput : &m_SliderCtrlInput;
    slider->SetPos(pos);
    OnHScroll(0, 0, (CScrollBar*)slider);
}

void Dialer::RefreshLevels()
{
    OnHScroll(0, 0, NULL);
}

void Dialer::OnHScroll(UINT, UINT, CScrollBar * sender)
{
    if (is_pjsua_running()) {
        int pos;
        if (!sender || sender == (CScrollBar*)&m_SliderCtrlOutput) {
            if (sender && muteOutput) {
                MuteOutput(false);
                return;
            }
            pos = m_SliderCtrlOutput.GetPos();
            //msip_audio_output_set_volume(pos,muteOutput);
            msip_audio_conf_set_volume(pos, muteOutput);
            accountSettings.volumeOutput = pos;
            mainDlg->AccountSettingsPendingSave();
        }
        if (!sender || sender == (CScrollBar*)&m_SliderCtrlInput) {
            if (sender && muteInput) {
                MuteInput(false);
                return;
            }
            pos = m_SliderCtrlInput.GetPos();
            msip_audio_input_set_volume(pos, muteInput);
            accountSettings.volumeInput = pos;
            mainDlg->AccountSettingsPendingSave();
        }
    }
}

void Dialer::OnBnClickedMinusInput()
{
    int pos = m_SliderCtrlInput.GetPos();
    if (pos > 0) {
        pos -= 5;
        if (pos < 0) {
            pos = 0;
        }
        m_SliderCtrlInput.SetPos(pos);
        OnHScroll(0, 0, (CScrollBar*)&m_SliderCtrlInput);
    }
}

void Dialer::OnBnClickedPlusInput()
{
    int pos = m_SliderCtrlInput.GetPos();
    if (pos < 100) {
        pos += 5;
        if (pos > 100) {
            pos = 100;
        }
        m_SliderCtrlInput.SetPos(pos);
        OnHScroll(0, 0, (CScrollBar*)&m_SliderCtrlInput);
    }
}

void Dialer::OnBnClickedMinusOutput()
{
    int pos = m_SliderCtrlOutput.GetPos();
    if (pos > 0) {
        pos -= 5;
        if (pos < 0) {
            pos = 0;
        }
        m_SliderCtrlOutput.SetPos(pos);
        OnHScroll(0, 0, (CScrollBar*)&m_SliderCtrlOutput);
    }
}

void Dialer::OnBnClickedPlusOutput()
{
    int pos = m_SliderCtrlOutput.GetPos();
    if (pos < 100) {
        pos += 5;
        if (pos > 100) {
            pos = 100;
        }
        m_SliderCtrlOutput.SetPos(pos);
        OnHScroll(0, 0, (CScrollBar*)&m_SliderCtrlOutput);
    }
}

void Dialer::OnBnClickedMuteOutput()
{
    CButton* button = (CButton*)GetDlgItem(IDC_BUTTON_MUTE_OUTPUT);
    if (button->GetCheck() == BST_CHECKED) {
        button->SetIcon(m_hIconMuteOutput);
        muteOutput = FALSE;
        OnHScroll(0, 0, NULL);
    }
    else {
        button->SetIcon(m_hIconMutedOutput);
        muteOutput = TRUE;
        OnHScroll(0, 0, NULL);
    }
    button->SetCheck(button->GetCheck() == 0);
}

void Dialer::OnBnClickedMuteInput()
{
    CButton* button = (CButton*)GetDlgItem(IDC_BUTTON_MUTE_INPUT);
    if (button->GetCheck() == BST_CHECKED) {
        button->SetIcon(m_hIconMuteInput);
        muteInput = FALSE;
        OnHScroll(0, 0, NULL);
    }
    else {
        button->SetIcon(m_hIconMutedInput);
        muteInput = TRUE;
        OnHScroll(0, 0, NULL);
    }
    button->SetCheck(button->GetCheck() == 0);
    if (accountSettings.headsetSupport) {
        Hid::SetMute(muteInput);
    }
}

void Dialer::TimerVuMeter()
{
    unsigned tx_level = 0, rx_level = 0;
    pjsua_conf_port_id ids[PJSUA_MAX_CONF_PORTS];
    unsigned count = PJSUA_MAX_CONF_PORTS;
    if (is_pjsua_running() && pjsua_call_get_count() && pjsua_enum_conf_ports(ids, &count) == PJ_SUCCESS && count > 1) {
        for (unsigned i = 0; i < count; i++) {
            unsigned tx_level_curr, rx_level_curr;
            pjsua_conf_port_info conf_port_info;
#ifdef NDEBUG
            if (pjsua_conf_get_port_info(ids[i], &conf_port_info) == PJ_SUCCESS) {
                if (pjsua_conf_get_signal_level(ids[i], &tx_level_curr, &rx_level_curr) == PJ_SUCCESS) {
                    if (conf_port_info.slot_id == 0) {
                        tx_level = rx_level_curr * (conf_port_info.rx_level_adj > 0 ? 1 : 0);
                    }
                    else {
                        rx_level_curr = conf_port_info.rx_level_adj > 0 ? rx_level_curr : 0;
                        if (rx_level_curr > rx_level) {
                            rx_level = rx_level_curr;
                        }
                    }
                }
            }
#endif
        }
        if (!m_SliderCtrlInput.IsActive) m_SliderCtrlInput.IsActive = true;
        if (!m_SliderCtrlOutput.IsActive) m_SliderCtrlOutput.IsActive = true;
    }
    else {
        KillTimer(IDT_TIMER_VU_METER);
        m_SliderCtrlInput.IsActive = false;
        m_SliderCtrlOutput.IsActive = false;
    }

    //CString s;
    //s.Format(_T("tx %d rx %d"),tx_level_max, tx_level_max);
    //mainDlg->SetWindowText(s);
    m_SliderCtrlInput.SetSelection(0, tx_level / 0.95);
    m_SliderCtrlInput.Invalidate(FALSE);
    m_SliderCtrlOutput.SetSelection(0, rx_level / 1.15);
    m_SliderCtrlOutput.Invalidate(FALSE);
}


BOOL Dialer::OnSetCursor(CWnd * pWnd, UINT nHitTest, UINT message)
{
    if (pWnd == &m_ButtonVoicemail || pWnd == &m_ButtonVoicemailDisabled) {
        ::SetCursor(m_hCursorHand);
        return TRUE;
    }
    return CBaseDialog::OnSetCursor(pWnd, nHitTest, message);
}

void Dialer::OnBnClickedDND()
{
    mainDlg->SwitchDND();
}

void Dialer::OnBnClickedFWD()
{
    accountSettings.FWD = m_ButtonFWD.GetCheck() == BST_CHECKED;
    mainDlg->UpdateWindowText();
    mainDlg->AccountSettingsPendingSave();
}

void Dialer::OnBnClickedAA()
{
    accountSettings.AA = m_ButtonAA.GetCheck() == BST_CHECKED;
    mainDlg->UpdateWindowText();
    mainDlg->AccountSettingsPendingSave();
}

void Dialer::OnBnClickedAC()
{
    accountSettings.AC = m_ButtonAC.GetCheck() == BST_CHECKED;
    mainDlg->UpdateWindowText();
    mainDlg->AccountSettingsPendingSave();
}

void Dialer::OnBnClickedConf()
{
    if (accountSettings.singleMode) {
        mainDlg->OpenTransferDlg(mainDlg, MSIP_ACTION_INVITE);
    }
    else {
        mainDlg->messagesDlg->OnBnClickedConference();
    }
}

void Dialer::OnBnClickedRec()
{
    MessagesContact* messagesContact = mainDlg->messagesDlg->GetMessageContact();
    if (messagesContact && messagesContact->callId != -1) {
        call_user_data* user_data = (call_user_data*)pjsua_call_get_user_data(messagesContact->callId);
        if (user_data) {
            user_data->CS.Lock();
            if (user_data->recorder_id == PJSUA_INVALID_ID) {
                msip_call_recording_start(user_data);
            }
            else {
                msip_call_recording_stop(user_data, 0, true);
            }
            user_data->CS.Unlock();
            mainDlg->messagesDlg->UpdateRecButton(user_data);
        }
    }
}

void Dialer::OnBnClickedVoicemail()
{
    if (accountSettings.accountId && !accountSettings.account.voicemailNumber.IsEmpty()) {
        mainDlg->MakeCall(accountSettings.account.voicemailNumber);
    }
}

void Dialer::OnBnClickedShortcut(UINT nID)
{
    if (shortcuts.GetCount() == shortcutButtons.GetCount()) {
        int i = nID - IDC_SHORTCUT_RANGE;
        Shortcut shortcut = shortcuts.GetAt(i);
        mainDlg->ShortcutAction(&shortcut, false, !(((CButton*)GetDlgItem(nID))->GetCheck() & BST_CHECKED));
        if (!(((CButton*)GetDlgItem(nID))->GetCheck() & BST_CHECKED)) {
            GetDlgItem(nID)->SetWindowText(shortcut.label);
        }
        else {
            if (!shortcut.label2.IsEmpty()) {
                GetDlgItem(nID)->SetWindowText(shortcut.label2);
            }
        }
    }
}

void Dialer::SetCheckDND(bool checked)
{
    if (::IsWindow(m_ButtonDND.m_hWnd)) {
        m_ButtonDND.SetCheck(checked ? BST_CHECKED : BST_UNCHECKED);
    }
}
void Dialer::SetCheckREC(bool checked)
{
    if (::IsWindow(m_ButtonRec.m_hWnd)) {
        m_ButtonRec.SetCheck(checked ? BST_CHECKED : BST_UNCHECKED);
    }
}
void Dialer::EnableButtonCONF(bool enabled)
{
    if (::IsWindow(m_ButtonConf.m_hWnd)) {
        m_ButtonConf.EnableWindow(enabled);
    }
}

