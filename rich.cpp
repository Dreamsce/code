#include "stdafx.h"          // ← 上一版漏了，MFC 工程第一行必须是它，否则 C1010 报错
#include "MyRichEdit.h"

IMPLEMENT_DYNAMIC(CMyRichEdit, CRichEditCtrl)

BEGIN_MESSAGE_MAP(CMyRichEdit, CRichEditCtrl)
    ON_WM_NCCALCSIZE()
    ON_WM_NCPAINT()
    ON_WM_SETFOCUS()
    ON_WM_KILLFOCUS()
END_MESSAGE_MAP()

void CMyRichEdit::PreSubclassWindow()
{
    CRichEditCtrl::PreSubclassWindow();
    SetBackgroundColor(FALSE, RGB(255, 255, 255));
}

BOOL CMyRichEdit::OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS* lpncsp)
{
    RECT* prc = bCalcValidRects ? &lpncsp->rgrc[0] : (RECT*)lpncsp;
    CRichEditCtrl::OnNcCalcSize(bCalcValidRects, lpncsp);
    ::InflateRect(prc, -m_nBorder, -m_nBorder);
    return 0;
}

void CMyRichEdit::OnNcPaint()
{
    Default();

    CWindowDC dc(this);
    CRect rc; GetWindowRect(&rc);
    rc.OffsetRect(-rc.TopLeft());
    rc.DeflateRect(m_nBorder - 1, m_nBorder - 1);

    Graphics g(dc);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    GraphicsPath path;
    const REAL rad = m_fRadius;
    RectF r(REAL(rc.left), REAL(rc.top), REAL(rc.Width()), REAL(rc.Height()));
    path.AddArc(r.X,                  r.Y,                   2*rad, 2*rad, 180, 270);
    path.AddArc(r.GetRight()  - 2*rad, r.Y,                  2*rad, 2*rad, 270, 360);
    path.AddArc(r.GetRight()  - 2*rad, r.GetBottom() - 2*rad, 2*rad, 2*rad, 0, 90);
    path.AddArc(r.X,                  r.GetBottom() - 2*rad, 2*rad, 2*rad, 90, 180);

    COLORREF cr = (::GetFocus() == GetSafeHwnd()) ? m_crFocus : m_crIdle;
    Pen pen(Color(255, GetRValue(cr), GetGValue(cr), GetBValue(cr)), 1.0f);
    g.DrawPath(&pen, &path);
}

void CMyRichEdit::OnSetFocus(CWnd* pOldWnd)
{
    CRichEditCtrl::OnSetFocus(pOldWnd);
    RedrawFrame();
}

void CMyRichEdit::OnKillFocus(CWnd* pNewWnd)
{
    CRichEditCtrl::OnKillFocus(pNewWnd);
    RedrawFrame();
}

void CMyRichEdit::RedrawFrame()
{
    RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE | RDW_UPDATENOW);
}
