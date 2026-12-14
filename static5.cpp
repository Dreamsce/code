#include "stdafx.h"        // 按你工程的预编译头改：pch.h / stdafx.h
#include "CMyStatic.h"
#include <gdiplus.h>
using namespace Gdiplus;
#pragma comment(lib, "gdiplus.lib")

#ifndef WM_CTLCOLOR_DLG
#define WM_CTLCOLOR_DLG 0x0131      // 老头文件可能没有，手动补
#endif

// GDI+ 全局令牌（进程一份）
static ULONG_PTR g_gdiTokenS = 0;
static GdiplusStartupInput g_gdiInputS;

// ── 构造 / 初始化 ─────────────────────────────

CMyStatic::CMyStatic()
{
    m_crBack       = RGB(245, 247, 250);
    m_crText       = RGB(32, 32, 32);
    m_crBorder     = RGB(160, 160, 160);
    m_fBorderW     = 1.0f;
    m_bBorder      = FALSE;
    m_fRadius      = 8.0f;
    m_fFontPt      = 9.0f;
    m_bTransparent = FALSE;
}

void CMyStatic::PreSubclassWindow()
{
    if (g_gdiTokenS == 0)
        GdiplusStartup(&g_gdiTokenS, &g_gdiInputS, NULL);

    // ★ 全接管总开关：默认过程不再自绘，
    //   改文字/改字体/禁用/resize 全部只失效，走我们的 OnPaint
    ModifyStyle(0, SS_OWNERDRAW);

    CreateFont();
    CStatic::PreSubclassWindow();
}

void CMyStatic::CreateFont()
{
    HDC hdc = ::GetDC(NULL);
    int nHeight = -MulDiv((int)(m_fFontPt * 10 + 0.5f),
                          GetDeviceCaps(hdc, LOGPIXELSY), 720);   // 磅 → 像素
    ::ReleaseDC(NULL, hdc);

    m_font.DeleteObject();
    m_font.CreateFont(nHeight, 0, 0, 0, FW_NORMAL,
        0, 0, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY,
        DEFAULT_PITCH | FF_SWISS, _T("微软雅黑"));
    SetFont(&m_font);       // 触发失效重画
}

// ── 外观接口 ─────────────────────────────

void CMyStatic::SetBackColor(COLORREF cr, BOOL bTransparent)
{
    m_crBack = cr;
    m_bTransparent = bTransparent;
    Invalidate();
}

void CMyStatic::SetTextColor(COLORREF cr)
{
    m_crText = cr;
    Invalidate();
}

void CMyStatic::SetRadius(float fRadius)
{
    m_fRadius = fRadius;
    Invalidate();
}

void CMyStatic::SetBorder(COLORREF cr, float fWidth)
{
    m_crBorder = cr;
    m_fBorderW = fWidth;
    m_bBorder  = TRUE;
    Invalidate();
}

void CMyStatic::ClearBorder()
{
    m_bBorder = FALSE;
    Invalidate();
}

void CMyStatic::SetFontSize(float fPt, BOOL bFitHeight)
{
    m_fFontPt = fPt;
    CreateFont();
    if (bFitHeight) FitToText();
    else Invalidate();
}

void CMyStatic::FitToText()
{
    CDC* pDC = GetDC();
    CFont* pOld = pDC->SelectObject(&m_font);

    CString s; GetWindowText(s);
    CRect rc; GetClientRect(rc);

    int nPadX = (int)(m_fRadius * 0.5f) + 2;
    int nPadY = nPadX / 2 + 1;
    CRect rcText(rc); rcText.DeflateRect(nPadX, nPadY);
    rcText.bottom = rcText.top + 1000;                 // 高度放开量

    UINT nFlags = DT_NOPREFIX | DT_WORDBREAK | DT_CALCRECT;   // 只测不画
    if (GetStyle() & SS_CENTER) nFlags |= DT_CENTER;
    pDC->DrawText(s, rcText, nFlags);

    pDC->SelectObject(pOld);
    ReleaseDC(pDC);

    SetWindowPos(NULL, 0, 0, rc.Width(),
                 rcText.Height() + nPadY * 2,
                 SWP_NOMOVE | SWP_NOZORDER | SWP_NOACTIVATE);
}

// ── 绘制 ─────────────────────────────

BOOL CMyStatic::OnEraseBkgnd(CDC* /*pDC*/)
{
    return TRUE;
}

void CMyStatic::OnPaint()
{
    CPaintDC dc(this);
    CRect rc; GetClientRect(rc);
    if (rc.IsRectEmpty()) return;

    // 双缓冲：内存位图上画完，一次性贴屏
    CDC dcMem;
    dcMem.CreateCompatibleDC(&dc);
    CBitmap bmp;
    bmp.CreateCompatibleBitmap(&dc, rc.Width(), rc.Height());
    CBitmap* pOldBmp = dcMem.SelectObject(&bmp);

    // ① 垫对话框背景（圆角外露处 + 透明模式的地基）
    DrawParentBackground(&dcMem);

    // ② GDI+ 抗锯齿圆角底框（和按钮 FillPath 同款）
    if (!m_bTransparent)
    {
        Graphics g(dcMem);
        g.SetSmoothingMode(SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(PixelOffsetModeHighQuality);

        float r = m_fRadius;                       // 半径不超过边长一半
        if (r * 2 > rc.Width())  r = rc.Width()  / 2.0f;
        if (r * 2 > rc.Height()) r = rc.Height() / 2.0f;

        GraphicsPath path;                         // 四段 90° 弧拼圆角矩形
        float w = (float)rc.Width(), h = (float)rc.Height();
        path.AddArc(0,        h - r * 2, r * 2, r * 2,  90, 90);
        path.AddArc(0,        0,         r * 2, r * 2, 180, 90);
        path.AddArc(w - r * 2, 0,        r * 2, r * 2, 270, 90);
        path.AddArc(w - r * 2, h - r * 2, r * 2, r * 2,   0, 90);
        path.CloseFigure();

        SolidBrush brBack(Color(255, GetRValue(m_crBack),
                                 GetGValue(m_crBack), GetBValue(m_crBack)));
        g.FillPath(&brBack, &path);

        if (m_bBorder)                             // 同按钮 DrawPath 那套
        {
            Pen penBorder(Color(255, GetRValue(m_crBorder),
                                 GetGValue(m_crBorder), GetBValue(m_crBorder)),
                          m_fBorderW);
            g.DrawPath(&penBorder, &path);
        }
    }

    // ③ 文字
    CString s; GetWindowText(s);
    if (!s.IsEmpty())
    {
        dcMem.SetBkMode(TRANSPARENT);
        dcMem.SetTextColor(IsWindowEnabled() ? m_crText : RGB(128, 128, 128));
        CFont* pOldF = dcMem.SelectObject(&m_font);

        int nPadX = (int)(m_fRadius * 0.5f) + 2;
        int nPadY = nPadX / 2 + 1;
        CRect rcText(rc); rcText.DeflateRect(nPadX, nPadY);

        UINT nFlags = DT_NOPREFIX | DT_WORDBREAK;
        DWORD dwStyle = GetStyle();
        if (dwStyle & SS_CENTER)      nFlags |= DT_CENTER;
        if (dwStyle & SS_RIGHT)       nFlags |= DT_RIGHT;
        if (dwStyle & SS_CENTERIMAGE) nFlags |= DT_VCENTER | DT_SINGLELINE;
        dcMem.DrawText(s, rcText, nFlags);

        dcMem.SelectObject(pOldF);
    }

    dc.BitBlt(0, 0, rc.Width(), rc.Height(), &dcMem, 0, 0, SRCCOPY);
    dcMem.SelectObject(pOldBmp);
}

void CMyStatic::DrawParentBackground(CDC* pDC)
{
    CWnd* pParent = GetParent();
    if (pParent == NULL || pParent->GetSafeHwnd() == NULL)
    {
        CRect rc; GetClientRect(rc);
        pDC->FillSolidRect(rc, ::GetSysColor(COLOR_3DFACE));   // 退路
        return;
    }

    CRect rcWin;
    GetWindowRect(rcWin);
    pParent->ScreenToClient(rcWin);
    pDC->SetViewportOrg(-rcWin.left, -rcWin.top);   // 对话框以为在自己坐标里画

    // 1) 兜底：向对话框要它注册的背景刷先铺满（杜绝黑框）
    CRect rc; GetClientRect(rc);
    LRESULT hBrush = pParent->SendMessage(WM_CTLCOLOR_DLG,
                        (WPARAM)(HDC)*pDC, (LPARAM)pParent->GetSafeHwnd());
    if ((HBRUSH)hBrush != NULL)
        ::FillRect(*pDC, rc, (HBRUSH)hBrush);

    // 2) 让对话框按平时的方式擦背景（渐变/位图背景也能被搬进来）
    pParent->SendMessage(WM_ERASEBKGND, (WPARAM)(HDC)*pDC, 0);

    pDC->SetViewportOrg(0, 0);
}

// ── 消息 ─────────────────────────────

void CMyStatic::OnSize(UINT nType, int cx, int cy)
{
    CStatic::OnSize(nType, cx, cy);
    Invalidate();
}

LRESULT CMyStatic::OnSetText(WPARAM wParam, LPARAM lParam)
{
    // SS_OWNERDRAW 已让默认过程不再代画；再补一刀：改文字必走 OnPaint
    LRESULT lRes = DefWindowProc(WM_SETTEXT, wParam, lParam);
    Invalidate(FALSE);
    UpdateWindow();
    return lRes;
}

BEGIN_MESSAGE_MAP(CMyStatic, CStatic)
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
    ON_WM_SIZE()
    ON_MESSAGE(WM_SETTEXT, OnSetText)   // 双保险；确定稳定后可删
END_MESSAGE_MAP()
