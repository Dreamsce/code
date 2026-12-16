#include "pch.h"
#include "CMyEdit.h"

namespace
{
    inline int MinI(int a, int b) { return a < b ? a : b; }
    inline int MaxI(int a, int b) { return a > b ? a : b; }
}

IMPLEMENT_DYNAMIC(CMyEdit, CEdit)

BEGIN_MESSAGE_MAP(CMyEdit, CEdit)
    ON_WM_CREATE()
    ON_WM_SIZE()
    ON_WM_NCCALCSIZE()
    ON_WM_NCPAINT()
    ON_WM_PAINT()
    ON_WM_SETFOCUS()
    ON_MESSAGE(OCM_CTLCOLOREDIT,   &CMyEdit::OnReflectCtlColorEdit)
    ON_MESSAGE(OCM_CTLCOLORSTATIC, &CMyEdit::OnReflectCtlColorStatic)
END_MESSAGE_MAP()

CMyEdit::CMyEdit()
    : m_fRadius(8.0f)
    , m_nBorder(1)
    , m_crBk(RGB(255, 255, 255))
    , m_crText(RGB(0, 0, 0))
    , m_crBorder(RGB(180, 180, 180))
{
    m_brushBk.CreateSolidBrush(m_crBk);
}

CMyEdit::~CMyEdit()
{
}

void CMyEdit::InitStyle()
{
    ModifyStyle(WS_BORDER, 0);
    ModifyStyleEx(WS_EX_CLIENTEDGE | WS_EX_STATICEDGE, 0);

    SetWindowPos(NULL, 0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
}

void CMyEdit::PreSubclassWindow()
{
    CEdit::PreSubclassWindow();
    InitStyle();
    Refresh();
}

int CMyEdit::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CEdit::OnCreate(lpCreateStruct) == -1)
        return -1;

    InitStyle();
    Refresh();
    return 0;
}

void CMyEdit::SetRadius(float fRadius)
{
    m_fRadius = (fRadius < 0.0f) ? 0.0f : fRadius;
    Refresh();
}

void CMyEdit::SetBorder(int nBorder)
{
    m_nBorder = (nBorder < 0) ? 0 : nBorder;
    Refresh();
}

void CMyEdit::UpdateBkBrush()
{
    CBrush newBrush;
    if (newBrush.CreateSolidBrush(m_crBk))
    {
        HGDIOBJ hOld = m_brushBk.Detach();
        if (hOld != NULL)
            ::DeleteObject(hOld);

        m_brushBk.Attach(newBrush.Detach());
    }
}

void CMyEdit::SetBkColor(COLORREF crBk)
{
    if (m_crBk == crBk)
        return;

    m_crBk = crBk;
    UpdateBkBrush();

    RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE | RDW_ERASE);
}

void CMyEdit::SetTextColor(COLORREF crText)
{
    m_crText = crText;
    Invalidate();
}

void CMyEdit::SetBorderColor(COLORREF crBorder)
{
    m_crBorder = crBorder;
    RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE);
}

void CMyEdit::SetDefaultStyle()
{
    m_fRadius = 8.0f;
    m_nBorder = 1;
    m_crText = RGB(0, 0, 0);
    m_crBorder = RGB(180, 180, 180);

    if (m_crBk != RGB(255, 255, 255))
    {
        m_crBk = RGB(255, 255, 255);
        UpdateBkBrush();
    }

    Refresh();
}

void CMyEdit::Refresh()
{
    if (!m_hWnd)
        return;

    // 触发 WM_NCCALCSIZE，让客户区缩进，露出 NC 带
    SetWindowPos(NULL, 0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);

    UpdateRegion();
    UpdateTextPadding();

    RedrawWindow(NULL, NULL,
        RDW_FRAME | RDW_INVALIDATE | RDW_ERASE);
}

int CMyEdit::GetEffectiveRadius(int w, int h) const
{
    if (m_fRadius <= 0.0f || w <= 0 || h <= 0)
        return 0;

    int R = (int)m_fRadius;
    if (R < m_nBorder + 1)
        R = m_nBorder + 1;

    int maxR = MinI(w, h) / 2;
    if (R > maxR)
        R = maxR;

    return (R < 0) ? 0 : R;
}

void CMyEdit::UpdateRegion()
{
    if (!m_hWnd)
        return;

    if (m_fRadius <= 0.0f)
    {
        SetWindowRgn(NULL, TRUE);
        return;
    }

    CRect rc;
    GetWindowRect(&rc);
    int w = rc.Width();
    int h = rc.Height();
    if (w <= 0 || h <= 0)
        return;

    int R = GetEffectiveRadius(w, h);
    if (R <= 0)
    {
        SetWindowRgn(NULL, TRUE);
        return;
    }

    CRgn rgn;
    if (!rgn.CreateRoundRectRgn(0, 0, w, h, R * 2, R * 2))
    {
        SetWindowRgn(NULL, TRUE);
        return;
    }

    if (SetWindowRgn((HRGN)rgn.m_hObject, TRUE))
        rgn.Detach();
}

void CMyEdit::UpdateTextPadding()
{
    if (!m_hWnd)
        return;

    CRect rc;
    GetClientRect(&rc);
    if (rc.IsRectEmpty())
        return;

    int R = GetEffectiveRadius(rc.Width(), rc.Height());
    int pad = (R > 0) ? MaxI(2, (int)(R * 0.4f) + 2) : 2;

    SendMessage(EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN,
                MAKELPARAM(pad, pad));

    if (GetStyle() & ES_MULTILINE)
    {
        int vPad = (R > 0) ? MaxI(2, (int)(R * 0.3f) + 2) : 2;

        CRect rcText = rc;
        rcText.DeflateRect(pad, vPad, pad, vPad);

        if (rcText.Width() > 10 && rcText.Height() > 10)
            SendMessage(EM_SETRECTNP, 0, (LPARAM)&rcText);
    }
}

// ==================================================================
// 客户区四周缩进 m_nBorder，露出 NC 带
// ==================================================================
void CMyEdit::OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS* lpncsp)
{
    DefWindowProc(WM_NCCALCSIZE, (WPARAM)bCalcValidRects, (LPARAM)lpncsp);

    RECT* prc = bCalcValidRects ? &lpncsp->rgrc[0] : (RECT*)lpncsp;
    ::InflateRect(prc, -m_nBorder, -m_nBorder);
}

// ==================================================================
// 在 NC 带里铺背景 + 画圆角边框
// ==================================================================
void CMyEdit::OnNcPaint()
{
    HDC hdc = ::GetWindowDC(m_hWnd);
    if (!hdc)
        return;

    CRect rcWinScreen;
    GetWindowRect(&rcWinScreen);

    CRect rcWin(0, 0, rcWinScreen.Width(), rcWinScreen.Height());

    // 客户区转成窗口坐标
    CRect rcClient;
    GetClientRect(&rcClient);
    CPoint pt(0, 0);
    ClientToScreen(&pt);
    rcClient.OffsetRect(pt.x - rcWinScreen.left, pt.y - rcWinScreen.top);

    int saved = ::SaveDC(hdc);

    // 排除客户区，只填 NC 带
    ::ExcludeClipRect(hdc, rcClient.left, rcClient.top,
                      rcClient.right, rcClient.bottom);
    ::FillRect(hdc, &rcWin, m_brushBk);

    ::RestoreDC(hdc, saved);

    if (m_nBorder > 0 && m_crBorder != CLR_NONE)
    {
        int w = rcWin.Width();
        int h = rcWin.Height();

        int R = GetEffectiveRadius(w, h);
        int inset = m_nBorder / 2;
        int r = R - inset;
        if (r < 0)
            r = 0;

        HPEN hPen = ::CreatePen(PS_SOLID, m_nBorder, m_crBorder);
        HPEN hOldPen = (HPEN)::SelectObject(hdc, hPen);
        HBRUSH hOldBrush =
            (HBRUSH)::SelectObject(hdc, ::GetStockObject(NULL_BRUSH));

        if (r > 0)
        {
            ::RoundRect(hdc, inset, inset,
                        w - inset, h - inset,
                        r * 2, r * 2);
        }
        else
        {
            ::Rectangle(hdc, inset, inset,
                        w - inset, h - inset);
        }

        ::SelectObject(hdc, hOldPen);
        ::SelectObject(hdc, hOldBrush);
        ::DeleteObject(hPen);
    }

    ::ReleaseDC(m_hWnd, hdc);
}

void CMyEdit::OnSize(UINT nType, int cx, int cy)
{
    CEdit::OnSize(nType, cx, cy);

    UpdateRegion();
    UpdateTextPadding();

    RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE | RDW_ERASE);
}

void CMyEdit::OnSetFocus(CWnd* pOldWnd)
{
    CEdit::OnSetFocus(pOldWnd);
    RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE);
}

void CMyEdit::OnPaint()
{
    CWnd::OnPaint();
}

LRESULT CMyEdit::OnReflectCtlColorEdit(WPARAM wParam, LPARAM)
{
    CDC* pDC = CDC::FromHandle((HDC)wParam);
    if (pDC)
    {
        pDC->SetBkColor(m_crBk);
        pDC->SetTextColor(m_crText);
    }
    return (LRESULT)m_brushBk.GetSafeHandle();
}

LRESULT CMyEdit::OnReflectCtlColorStatic(WPARAM wParam, LPARAM)
{
    CDC* pDC = CDC::FromHandle((HDC)wParam);
    if (pDC)
    {
        pDC->SetBkColor(m_crBk);
        pDC->SetTextColor(m_crText);
    }
    return (LRESULT)m_brushBk.GetSafeHandle();
}
