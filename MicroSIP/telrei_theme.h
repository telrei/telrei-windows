#pragma once
#include <gdiplus.h>
// Telrei navy theme colors (from the Telrei logo kit)
#define TELREI_NAVY        RGB(10, 28, 64)
#define TELREI_NAVY_DARK   RGB(7, 20, 46)
#define TELREI_KEY         RGB(19, 41, 90)
#define TELREI_KEY_HOVER   RGB(27, 54, 112)
#define TELREI_BORDER      RGB(43, 74, 134)
#define TELREI_BLUE        RGB(41, 151, 255)
#define TELREI_LINK        RGB(124, 196, 255)
#define TELREI_TEXT        RGB(255, 255, 255)
#define TELREI_TEXT_MUTED  RGB(159, 179, 217)
#define TELREI_LETTERS     RGB(127, 147, 189)
#define TELREI_GREEN       RGB(63, 185, 80)
#define TELREI_RED         RGB(248, 81, 73)
#define TELREI_AMBER       RGB(227, 179, 65)
#define TELREI_BG_BOTTOM   RGB(5, 14, 34)    // the main window fades from TELREI_NAVY down to this
#define TELREI_GLASS       RGB(20, 40, 84)   // number display panel
#define TELREI_GLASS_EDGE  RGB(72, 106, 172)
#define TELREI_END         RGB(255, 59, 48)

#define IDB_TELREI_LOGO_100 31001
#define IDB_TELREI_LOGO_125 31002
#define IDB_TELREI_LOGO_150 31003
#define IDB_TELREI_LOGO_200 31004

inline HBRUSH TelreiBrushNavy() { static HBRUSH b = CreateSolidBrush(TELREI_NAVY); return b; }
inline HBRUSH TelreiBrushKey() { static HBRUSH b = CreateSolidBrush(TELREI_KEY); return b; }

// Telrei: menu commands for the speaker / microphone levels in the gear menu
#define ID_TELREI_AUDIO_FIRST   32700
#define ID_TELREI_SPK_MUTE      32700
#define ID_TELREI_SPK_LEVEL     32701 // +0..+4 = 100, 75, 50, 25, 10 percent
#define ID_TELREI_MIC_MUTE      32710
#define ID_TELREI_MIC_LEVEL     32711 // +0..+4
#define ID_TELREI_AUDIO_LAST    32719

// Telrei: control ids added to the dialer
#define IDC_TELREI_VM           31010
#define IDC_TELREI_MSG          31011

// Telrei: glyphs from the Windows icon font (Segoe MDL2 Assets / Segoe Fluent Icons)
#define TELREI_GLYPH_PHONE      0xE717
#define TELREI_GLYPH_HANGUP     0xE778
#define TELREI_GLYPH_BACKSPACE  0xE750
#define TELREI_GLYPH_REDIAL     0xE72C
#define TELREI_GLYPH_GEAR       0xE713
#define TELREI_GLYPH_PLAY       0xE768
#define TELREI_GLYPH_PAUSE      0xE769

// Telrei: icons drawn by hand (values below 0x100; anything above is a glyph code)
#define TELREI_ICON_NONE        0
#define TELREI_ICON_VOICEMAIL   1
#define TELREI_ICON_TRANSFER    2
#define TELREI_ICON_DND         3
#define TELREI_ICON_CONF        4
#define TELREI_ICON_REC         5
#define TELREI_ICON_MSG         6

// Telrei: round button states
#define TELREI_BS_PRESSED       1
#define TELREI_BS_HOT           2
#define TELREI_BS_DISABLED      4
#define TELREI_BS_ACTIVE        8

// Telrei: drawing helpers (telrei_ui.cpp)
void TelreiGpStart();
Gdiplus::Color TelreiGpColor(COLORREF c, BYTE alpha = 255);
void TelreiDrawGlyph(HDC hdc, const RECT& rc, wchar_t glyph, float sizePx, COLORREF color);
void TelreiFillPill(Gdiplus::Graphics& g, float x, float y, float w, float h, COLORREF color);
void TelreiDrawVoicemail(HDC hdc, const RECT& rc, float size, COLORREF color);
void TelreiFillPillGradient(Gdiplus::Graphics& g, float x, float y, float w, float h, COLORREF top, COLORREF bottom);
HFONT TelreiFont(int pixelHeight, int weight);

// Telrei: main window look (telrei_ui.cpp)
void TelreiSetRoot(HWND root);                                   // the main window: gets the faded background
void TelreiPaintBackground(HDC hdc, HWND hwnd, const RECT& rc);  // background behind any control of the main window
void TelreiSetGlowButtons(HWND call, HWND end);                  // call / end buttons: a soft glow is drawn around them
void TelreiGlowChanged();                                        // repaint the glow (button enabled, shown or hidden)
void TelreiLayoutChanged();                                      // main window resized
HWND TelreiCreateLogo(CWnd* parent, const RECT& rc);             // logo strip above the tabs
void TelreiDrawKeyFace(Gdiplus::Graphics& g, float cx, float cy, float d, UINT state);
void TelreiDrawSmallIcon(Gdiplus::Graphics& g, UINT icon, float cx, float cy, float size, COLORREF color);
void TelreiDrawRoundButton(HDC hdc, HWND hwnd, const RECT& rc, UINT state, UINT icon, bool badge);

// Telrei: owner drawn gear button that opens the main menu
class CTelreiMenuButton : public CButton
{
public:
    HICON SetIcon(HICON) { return NULL; }
    virtual void DrawItem(LPDRAWITEMSTRUCT d);
};

// Telrei: pill style tabs (Phone / Recents / Contacts)
class CTelreiTabCtrl : public CTabCtrl
{
protected:
    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    DECLARE_MESSAGE_MAP()
};

// Telrei: clean number display (no box, no arrow, thin underline)
class CTelreiNumberCombo : public CComboBox
{
protected:
    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    DECLARE_MESSAGE_MAP()
};
