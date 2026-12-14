#include "pch.h"
#include "CMyStatic.h"
#pragma comment(lib, "Gdiplus.lib")

namespace
{
    Gdiplus::GdiplusStartupInput g_gdiInputS;
    ULONG_PTR g_gdiTokenS = 0;
}

IMPLEMENT_DYNAMIC(CMyStatic, CStatic)

CMyStatic::CMyStatic()
{
}

BEGIN_MESSAGE_MAP(CMyStatic, CStatic)
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
    ON_WM_SIZE()
END_MESSAGE_MAP()

void CMyStatic::PreSubclassWindow()
{
    if (g_gdiTokenS == 0)
        Gdiplus::GdiplusStartup(&g_gdiTokenS, &g_gdiInputS, NULL);
    CStatic::PreSubclassWindow();
}

BOOL CMyStatic::OnEraseBkgnd(CDC* /*pDC*/)
{
    return TRUE;
}

void CMyStatic::OnSize(UINT nType, int cx, int cy)
{
    CStatic::OnSize(nType, cx, cy);
    Invalidate();
}

// ★ 真透明的核心：把父窗口的背景"垫"到自己下面
void CMyStatic::DrawParentBackground(CDC* pDC)
{
    CRect rcWin;
    GetWindowRect(rcWin);
    GetParent()->ScreenToClient(rcWin);

    pDC->SetViewportOrg(-rcWin.left, -rcWin.top);
    GetParent()->PrintClient(pDC, PRF_ERASEBKGND);   // 让对话框把背景画进来
    pDC->SetViewportOrg(0, 0);
}

void CMyStatic::OnPaint()
{
    CPaintDC dc(this);
    CRect rc; GetClientRect(&rc);
    if (rc.IsRectEmpty())
        return;

    // —— 双缓冲 ——
    CDC dcMem;
    dcMem.CreateCompatibleDC(&dc);
    CBitmap bmp;
    bmp.CreateCompatibleBitmap(&dc, rc.Width(), rc.Height());
    CBitmap* pOldBmp = dcMem.SelectObject(&bmp);

    // —— 1) 垫对话框背景（透明模式靠它，圆角外露的部分也靠它）——
    DrawParentBackground(&dcMem);

    // —— 2) 非透明模式：画抗锯齿圆角底框 ——
    if (!m_bTransparent)
    {
        using namespace Gdiplus;
        Graphics g(dcMem);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(PixelOffsetModeHighQuality);
        SolidBrush br(Color(255, GetRValue(m_crBack),
                                 GetGValue(m_crBack), GetBValue(m_crBack)));
        GraphicsPath* pPath = BuildRoundPath(rc, m_fRadius);
        g.FillPath(&br, pPath);
        delete pPath;
    }

    // —— 3) 文字 ——
    CString s; GetWindowText(s);
    if (!s.IsEmpty())
    {
        dcMem.SetBkMode(TRANSPARENT);
        dcMem.SetTextColor(m_crText);

        CFont* pFont = GetFont();
        CFont* pOldFont = pFont ? dcMem.SelectObject(pFont) : NULL;

        DWORD dwStyle = GetStyle();
        UINT nFlags = DT_NOPREFIX | DT_WORDBREAK;
        if (dwStyle & SS_CENTER)      nFlags |= DT_CENTER;
        else if (dwStyle & SS_RIGHT)  nFlags |= DT_RIGHT;
        else                          nFlags |= DT_LEFT;
        if (dwStyle & SS_CENTERIMAGE)
            nFlags |= DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS;

        int nPadX = (int)(m_fRadius * 0.4) + 2;
        int nPadY = nPadX / 2 + 1;
        CRect rcText(rc);
        rcText.DeflateRect(nPadX, nPadY);
        dcMem.DrawText(s, rcText, nFlags);

        if (pOldFont) dcMem.SelectObject(pOldFont);
    }

    dc.BitBlt(0, 0, rc.Width(), rc.Height(), &dcMem, 0, 0, SRCCOPY);
    dcMem.SelectObject(pOldBmp);
}

Gdiplus::GraphicsPath* CMyStatic::BuildRoundPath(const CRect& rc, int radius)
{
    using namespace Gdiplus;
    GraphicsPath* p = new GraphicsPath();
    REAL d = (REAL)(radius * 2);
    RectF rf((REAL)rc.left, (REAL)rc.top, (REAL)rc.Width(), (REAL)rc.Height());

    RectF arc(rf.X, rf.Y, d, d);
    p->AddArc(arc, 180.0f, 90.0f);
    arc = RectF(rf.X + rf.Width - d, rf.Y, d, d);
    p->AddArc(arc, 270.0f, 90.0f);
    arc = RectF(rf.X + rf.Width - d, rf.Y + rf.Height - d, d, d);
    p->AddArc(arc, 0.0f, 90.0f);
    arc = RectF(rf.X, rf.Y + rf.Height - d, d, d);
    p->AddArc(arc, 90.0f, 90.0f);

    p->CloseFigure();
    return p;
}

// ============ 接口 ============
void CMyStatic::SetBackColor(COLORREF cr)
{
    m_crBack = cr;
    m_bTransparent = FALSE;   // 一设颜色就退出透明
    Invalidate();
}

void CMyStatic::SetTransparent()
{
    m_bTransparent = TRUE;
    Invalidate();
}

void CMyStatic::SetTextColor(COLORREF cr)
{
    m_crText = cr;
    Invalidate();
}

void CMyStatic::SetRadius(int r)
{
    m_fRadius = max(r, 1);
    Invalidate();
}
