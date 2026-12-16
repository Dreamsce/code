#include "pch.h"          // 旧项目改成 "stdafx.h"
#include "CMyEdit.h"

#include <algorithm>
#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

IMPLEMENT_DYNAMIC(CMyEdit, CEdit)

BEGIN_MESSAGE_MAP(CMyEdit, CEdit)
    ON_WM_CREATE()
    ON_WM_SIZE()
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

// ==================================================================
void CMyEdit::InitStyle()
{
    ModifyStyle(WS_BORDER, 0);
    ModifyStyleEx(WS_EX_CLIENTEDGE | WS_EX_STATICEDGE, 0);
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

// ==================================================================
void CMyEdit::SetRadius(float fRadius)
{
    m_fRadius = std::max(0.0f, fRadius);
    Refresh();
}

void CMyEdit::SetBorder(int nBorder)
{
    m_nBorder = std::max(0, nBorder);
    Refresh();
}

void CMyEdit::SetBkColor(COLORREF crBk)
{
    if (m_crBk == crBk)
        return;

    m_crBk = crBk;

    CBrush newBrush;
    if (newBrush.CreateSolidBrush(m_crBk))
    {
        // 先 Detach 旧句柄，避免 CGdiObject::Attach 的 ASSERT
        HGDIOBJ hOld = m_brushBk.Detach();
        if (hOld != NULL)
            ::DeleteObject(hOld);

        m_brushBk.Attach(newBrush.Detach());
    }

    Invalidate();
}

void CMyEdit::SetTextColor(COLORREF crText)
{
    m_crText = crText;
    Invalidate();
}

void CMyEdit::SetBorderColor(COLORREF crBorder)
{
    m_crBorder = crBorder;
    Invalidate();
}

void CMyEdit::Refresh()
{
    if (!m_hWnd)
        return;

    UpdateRegion();
    UpdateTextPadding();

    Invalidate();
    RedrawWindow(NULL, NULL, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME);
}

// ==================================================================
int CMyEdit::GetEffectiveRadius(int w, int h) const
{
    if (m_fRadius <= 0.0f || w <= 0 || h <= 0)
        return 0;

    int R = (int)m_fRadius;
    if (R < m_nBorder + 1)
        R = m_nBorder + 1;

    int maxR = std::min(w, h) / 2;
    if (R > maxR)
        R = maxR;

    return std::max(0, R);
}

// ==================================================================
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
        rgn.Detach();   // 成功才交给系统
}

// ==================================================================
void CMyEdit::UpdateTextPadding()
{
    if (!m_hWnd)
        return;

    CRect rc;
    GetClientRect(&rc);
    if (rc.IsRectEmpty())
        return;

    int R = GetEffectiveRadius(rc.Width(), rc.Height());
    int pad = (R > 0) ? std::max(2, (int)(R * 0.4f) + 2) : 2;

    SendMessage(EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN,
                MAKELPARAM(pad, pad));

    if (GetStyle() & ES_MULTILINE)
    {
        int vPad = (R > 0) ? std::max(2, (int)(R * 0.3f) + 2) : 2;

        CRect rcText = rc;
        rcText.DeflateRect(pad, vPad, pad, vPad);

        if (rcText.Width() > 10 && rcText.Height() > 10)
            SendMessage(EM_SETRECTNP, 0, (LPARAM)&rcText);
    }
}

// ==================================================================
void CMyEdit::OnSize(UINT nType, int cx, int cy)
{
    CEdit::OnSize(nType, cx, cy);

    UpdateRegion();
    UpdateTextPadding();
    Invalidate();
}

void CMyEdit::OnSetFocus(CWnd* pOldWnd)
{
    CEdit::OnSetFocus(pOldWnd);
    Invalidate();
}

// ==================================================================
void CMyEdit::OnPaint()
{
    CWnd::OnPaint();   // 让 Edit 自己绘制文字/背景

    HDC hdc = ::GetDC(m_hWnd);
    if (hdc)
    {
        DrawBorder(hdc);
        ::ReleaseDC(m_hWnd, hdc);
    }
}

// ==================================================================
void CMyEdit::DrawBorder(HDC hdc)
{
    if (m_nBorder <= 0 || m_crBorder == CLR_NONE)
        return;

    CRect rc;
    GetClientRect(&rc);

    int w = rc.Width();
    int h = rc.Height();
    if (w <= 0 || h <= 0)
        return;

    int b = m_nBorder;
    int inset = b;
    if (w <= inset * 2 + 2 || h <= inset * 2 + 2)
        return;

    int R = GetEffectiveRadius(w, h);
    int r = std::max(0, R - inset);

    int saved = ::SaveDC(hdc);

    HPEN hPen = ::CreatePen(PS_SOLID, b, m_crBorder);
    HPEN hOldPen = (HPEN)::SelectObject(hdc, hPen);
    HBRUSH hOldBrush =
        (HBRUSH)::SelectObject(hdc, ::GetStockObject(NULL_BRUSH));

    if (r > 0)
    {
        ::RoundRect(hdc,
                    inset, inset,
                    w - inset, h - inset,
                    r * 2, r * 2);
    }
    else
    {
        ::Rectangle(hdc,
                    inset, inset,
                    w - inset, h - inset);
    }

    ::SelectObject(hdc, hOldPen);
    ::SelectObject(hdc, hOldBrush);
    ::DeleteObject(hPen);
    ::RestoreDC(hdc, saved);
}

// ==================================================================
LRESULT CMyEdit::OnReflectCtlColorEdit(WPARAM wParam, LPARAM)
{
    CDC* pDC = CDC::FromHandle((HDC)wParam);
    if (pDC)
    {
        pDC->SetBkColor(m_crBk);
        pDC->SetTextColor(m_crText);
    }
    return (LRESULT)(HBRUSH)m_brushBk.GetSafeHandle();
}

LRESULT CMyEdit::OnReflectCtlColorStatic(WPARAM wParam, LPARAM)
{
    CDC* pDC = CDC::FromHandle((HDC)wParam);
    if (pDC)
    {
        pDC->SetBkColor(m_crBk);
        pDC->SetTextColor(m_crText);
    }
    return (LRESULT)(HBRUSH)m_brushBk.GetSafeHandle();
}
