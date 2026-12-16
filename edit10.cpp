#include "stdafx.h"
#include "MyEdit.h"

IMPLEMENT_DYNAMIC(CMyEdit, CEdit)

BEGIN_MESSAGE_MAP(CMyEdit, CEdit)
    ON_WM_CREATE()
    ON_WM_SIZE()
    ON_WM_CTLCOLOR_REFLECT()
    ON_WM_DESTROY()
    ON_WM_SETFOCUS()        // 需要 OnSetFocus(CWnd*)
    ON_WM_KILLFOCUS()       // 需要 OnKillFocus(CWnd*)
END_MESSAGE_MAP()

#define MYEDIT_DEFAULT_RADIUS      8
#define MYEDIT_DEFAULT_BORDERWIDTH 1
#define MYEDIT_DEFAULT_BK          RGB(255, 255, 255)
#define MYEDIT_DEFAULT_TEXT        RGB(0,   0,   0)
#define MYEDIT_DEFAULT_BORDER      RGB(70, 130, 180)
#define MYEDIT_DEFAULT_RO_BK       RGB(240, 240, 240)

CMyEdit::CMyEdit()
    : m_clrBk(MYEDIT_DEFAULT_BK)
    , m_clrText(MYEDIT_DEFAULT_TEXT)
    , m_clrBorder(MYEDIT_DEFAULT_BORDER)
    , m_clrReadOnlyBk(MYEDIT_DEFAULT_RO_BK)
    , m_nRadius(MYEDIT_DEFAULT_RADIUS)
    , m_nBorderWidth(MYEDIT_DEFAULT_BORDERWIDTH)
    , m_bBorder(TRUE)
{
    RebuildBrushes();
}

CMyEdit::~CMyEdit()
{
}

// ============ 一键默认风格 ============
void CMyEdit::SetDefaultStyle()
{
    m_clrBk         = MYEDIT_DEFAULT_BK;
    m_clrText       = MYEDIT_DEFAULT_TEXT;
    m_clrBorder     = MYEDIT_DEFAULT_BORDER;
    m_clrReadOnlyBk = MYEDIT_DEFAULT_RO_BK;
    m_nRadius       = MYEDIT_DEFAULT_RADIUS;
    m_nBorderWidth  = MYEDIT_DEFAULT_BORDERWIDTH;
    m_bBorder       = TRUE;

    RebuildBrushes();
    RebuildRegion();

    if (::IsWindow(GetSafeHwnd()))
        SetMargins(6, 6);          // 文字左右留白，避免贴到圆角

    RedrawParent();
    Invalidate();
}

// ============ 生命周期 ============
void CMyEdit::PreSubclassWindow()
{
    CEdit::PreSubclassWindow();
    RebuildBrushes();
    RebuildRegion();
}

int CMyEdit::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CEdit::OnCreate(lpCreateStruct) == -1)
        return -1;

    RebuildBrushes();
    RebuildRegion();
    return 0;
}

void CMyEdit::RebuildBrushes()
{
    m_brBk.DeleteObject();
    m_brBk.CreateSolidBrush(m_clrBk);

    m_brReadOnlyBk.DeleteObject();
    m_brReadOnlyBk.CreateSolidBrush(m_clrReadOnlyBk);
}

void CMyEdit::RebuildRegion()
{
    if (!::IsWindow(GetSafeHwnd())) return;

    CRect rc;
    GetWindowRect(&rc);
    int w = rc.Width();
    int h = rc.Height();
    if (w <= 0 || h <= 0) return;

    int inset = (m_bBorder && m_nBorderWidth > 0) ? m_nBorderWidth : 0;
    int rw = w - inset * 2;
    int rh = h - inset * 2;
    if (rw <= 0 || rh <= 0) return;

    if (m_nRadius <= 0)
    {
        if (inset > 0)
        {
            HRGN hRgn = ::CreateRectRgn(inset, inset, inset + rw, inset + rh);
            if (hRgn && !::SetWindowRgn(GetSafeHwnd(), hRgn, TRUE))
                ::DeleteObject(hRgn);
        }
        else
        {
            ::SetWindowRgn(GetSafeHwnd(), NULL, TRUE);
        }
        return;
    }

    int r = min(m_nRadius, min(rw, rh) / 2);
    HRGN hRgn = ::CreateRoundRectRgn(
        inset, inset, inset + rw, inset + rh,
        r * 2, r * 2);
    if (hRgn != NULL)
    {
        if (!::SetWindowRgn(GetSafeHwnd(), hRgn, TRUE))
            ::DeleteObject(hRgn);
    }
}

// ============ 属性设置 ============
void CMyEdit::SetBkColor(COLORREF clr)
{
    m_clrBk = clr;
    RebuildBrushes();
    Invalidate();
}

void CMyEdit::SetTextColor(COLORREF clr)
{
    m_clrText = clr;
    Invalidate();
}

void CMyEdit::SetBorderColor(COLORREF clr)
{
    m_clrBorder = clr;
    RedrawParent();
    Invalidate();
}

void CMyEdit::SetReadOnlyBkColor(COLORREF clr)
{
    m_clrReadOnlyBk = clr;
    RebuildBrushes();
    Invalidate();
}

void CMyEdit::SetRadius(int nRadius)
{
    m_nRadius = (nRadius < 0) ? 0 : nRadius;
    RebuildRegion();
    RedrawParent();
    Invalidate();
}

void CMyEdit::SetBorderWidth(int nWidth)
{
    m_nBorderWidth = (nWidth < 0) ? 0 : nWidth;
    RebuildRegion();
    RedrawParent();
    Invalidate();
}

void CMyEdit::EnableBorder(BOOL bEnable)
{
    m_bBorder = bEnable;
    RebuildRegion();
    RedrawParent();
    Invalidate();
}

void CMyEdit::Apply()
{
    RebuildBrushes();
    RebuildRegion();
    RedrawParent();
    Invalidate();
}

// ============ 消息处理 ============
void CMyEdit::OnSize(UINT nType, int cx, int cy)
{
    CEdit::OnSize(nType, cx, cy);
    RebuildRegion();
    RedrawParent();
}

HBRUSH CMyEdit::CtlColor(CDC* pDC, UINT nCtlColor)
{
    if (nCtlColor == CTLCOLOR_EDIT || nCtlColor == CTLCOLOR_STATIC)
    {
        pDC->SetTextColor(m_clrText);

        if (GetStyle() & ES_READONLY)
        {
            pDC->SetBkColor(m_clrReadOnlyBk);
            return (HBRUSH)m_brReadOnlyBk.GetSafeHandle();
        }
        pDC->SetBkColor(m_clrBk);
        return (HBRUSH)m_brBk.GetSafeHandle();
    }
    return CEdit::CtlColor(pDC, nCtlColor);
}

void CMyEdit::OnDestroy()
{
    CEdit::OnDestroy();
}

// ★★★ 修正：带参数 ★★★
void CMyEdit::OnSetFocus(CWnd* pOldWnd)
{
    CEdit::OnSetFocus(pOldWnd);
    // 可选：聚焦高亮边框
    // SetBorderColor(RGB(0, 120, 215));
}

void CMyEdit::OnKillFocus(CWnd* pNewWnd)
{
    CEdit::OnKillFocus(pNewWnd);
    // 可选：失焦恢复边框
    // SetBorderColor(MYEDIT_DEFAULT_BORDER);
}

void CMyEdit::RedrawParent()
{
    CWnd* pParent = GetParent();
    if (pParent != NULL && ::IsWindow(pParent->GetSafeHwnd()))
        pParent->Invalidate(FALSE);
}

// ============ 抗锯齿圆角边框 ============
void CMyEdit::DrawRoundFrame(CDC* pDC)
{
    if (!m_bBorder || m_nBorderWidth <= 0) return;
    if (!::IsWindow(GetSafeHwnd())) return;
    if (pDC == NULL || pDC->GetSafeHdc() == NULL) return;

    static ULONG_PTR s_token = 0;
    static BOOL      s_inited = FALSE;
    if (!s_inited)
    {
        Gdiplus::GdiplusStartupInput input;
        if (Gdiplus::GdiplusStartup(&s_token, &input, NULL) == Gdiplus::Ok)
            s_inited = TRUE;
        else
            return;
    }

    CRect rc;
    GetWindowRect(&rc);
    CWnd* pParent = GetParent();
    if (pParent != NULL)
        pParent->ScreenToClient(&rc);

    Gdiplus::Graphics g(pDC->GetSafeHdc());
    g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

    Gdiplus::Color clr(255,
        GetRValue(m_clrBorder),
        GetGValue(m_clrBorder),
        GetBValue(m_clrBorder));
    Gdiplus::Pen pen(clr, (Gdiplus::REAL)m_nBorderWidth);

    Gdiplus::REAL half = m_nBorderWidth / 2.0f;
    Gdiplus::REAL x = (Gdiplus::REAL)rc.left   + half;
    Gdiplus::REAL y = (Gdiplus::REAL)rc.top    + half;
    Gdiplus::REAL w = (Gdiplus::REAL)rc.Width()  - m_nBorderWidth;
    Gdiplus::REAL h = (Gdiplus::REAL)rc.Height() - m_nBorderWidth;
    Gdiplus::REAL r = (Gdiplus::REAL)(m_nRadius * 2);

    g.DrawRoundRect(&pen, x, y, w, h, r, r);
}
