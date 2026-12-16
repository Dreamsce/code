#include "pch.h"          // 旧工程请改成 "stdafx.h"
#include "CMyEdit.h"

#ifdef min
#undef min
#endif
#ifdef max
#undef max
#endif

#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

namespace
{
    ULONG_PTR g_gdiplusToken = 0;

    void EnsureGdiPlusStarted()
    {
        if (g_gdiplusToken == 0)
        {
            Gdiplus::GdiplusStartupInput input;
            Gdiplus::GdiplusStartup(&g_gdiplusToken, &input, NULL);
        }
    }
}

IMPLEMENT_DYNAMIC(CMyEdit, CEdit)

CMyEdit::CMyEdit()
    : m_nRadius(8)
    , m_fBorderWidth(1.0f)
    , m_clrBack(255, 255, 255, 255)
    , m_clrBorder(255, 190, 190, 190)
    , m_crText(RGB(0, 0, 0))
    , m_crFocusBorder((COLORREF)-1)
    , m_crBrushColor((COLORREF)-1)
    , m_hParent(NULL)
    , m_bInited(false)
    , m_bHasFocus(false)
    , m_nVAlign(VAlignCenter)
    , m_nTopMargin(0)
    , m_nBottomMargin(0)
{
}

CMyEdit::~CMyEdit()
{
    if (m_hParent && ::IsWindow(m_hParent))
        RemoveWindowSubclass(m_hParent, ParentSubclassProc, (UINT_PTR)this);
}

BEGIN_MESSAGE_MAP(CMyEdit, CEdit)
    ON_WM_CREATE()
    ON_WM_SIZE()
    ON_WM_ERASEBKGND()
    ON_WM_PAINT()
    ON_WM_SETFOCUS()
    ON_WM_KILLFOCUS()
    ON_WM_ENABLE()
    ON_WM_DESTROY()
END_MESSAGE_MAP()

// ---------------------------------------------------------------------
void CMyEdit::SetDefaultStyle()
{
    SetCornerRadius(8);
    SetBkColor(RGB(245, 247, 250));
    SetTextColor(RGB(30, 30, 30));
    SetBorderColor(RGB(200, 200, 200));
    SetBorderWidth(1);
    SetFocusBorderColor(RGB(80, 140, 230));
    SetTextMargin(8, 8);
    SetVerticalAlign(VAlignCenter);
    SetVerticalMargin(0, 0);
}

// ---------------------------------------------------------------------
void CMyEdit::PreSubclassWindow()
{
    CEdit::PreSubclassWindow();
    Init();
}

int CMyEdit::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CEdit::OnCreate(lpCreateStruct) == -1)
        return -1;
    Init();
    return 0;
}

void CMyEdit::Init()
{
    if (m_bInited)
        return;
    m_bInited = true;

    // 关键改动：把控件变成"看起来像单行"的多行编辑
    // - ES_MULTILINE        : 让 EM_SETRECTNP 生效，同时也让垂直位置可控
    // - ES_AUTOHSCROLL      : 禁止自动换行、超宽时横向滚动（单行观感）
    // - 去掉 ES_WANTRETURN  : Enter 键送给父窗口（默认按钮/单行行为），不插入换行
    // 同时保持原来的 WS_BORDER / 3D 边框清掉
    ModifyStyle(ES_WANTRETURN, ES_MULTILINE | ES_AUTOHSCROLL);
    ModifyStyle(WS_BORDER, 0);
    ModifyStyleEx(WS_EX_CLIENTEDGE | WS_EX_STATICEDGE, 0);

    CWnd* pParent = GetParent();
    if (pParent && pParent->GetSafeHwnd() != m_hParent)
    {
        m_hParent = pParent->GetSafeHwnd();
        SetWindowSubclass(m_hParent, ParentSubclassProc,
                          (UINT_PTR)this, (DWORD_PTR)this);
    }

    // 立刻把垂直偏移写进 Edit 内部
    UpdateFormatRect();

    Invalidate();
}

void CMyEdit::OnDestroy()
{
    if (m_hParent && ::IsWindow(m_hParent))
    {
        RemoveWindowSubclass(m_hParent, ParentSubclassProc, (UINT_PTR)this);
        m_hParent = NULL;
    }
    CEdit::OnDestroy();
}

// ---------------------------------------------------------------------
void CMyEdit::OnSize(UINT nType, int cx, int cy)
{
    CEdit::OnSize(nType, cx, cy);
    // 高度变了 → 居中位置变了 → 需要重写 format rect
    UpdateFormatRect();
    Invalidate();
}

void CMyEdit::OnSetFocus(CWnd* pOldWnd)
{
    CEdit::OnSetFocus(pOldWnd);
    m_bHasFocus = true;
    if (m_crFocusBorder != (COLORREF)-1)
        Invalidate();
}

void CMyEdit::OnKillFocus(CWnd* pNewWnd)
{
    CEdit::OnKillFocus(pNewWnd);
    m_bHasFocus = false;
    if (m_crFocusBorder != (COLORREF)-1)
        Invalidate();
}

void CMyEdit::OnEnable(BOOL bEnable)
{
    CEdit::OnEnable(bEnable);
    Invalidate();
}

BOOL CMyEdit::OnEraseBkgnd(CDC* /*pDC*/)
{
    return TRUE;
}

// ---------------------------------------------------------------------
void CMyEdit::BuildRoundedPath(Gdiplus::GraphicsPath& path,
                               const CRect& rc, float radius) const
{
    const float x = (float)rc.left;
    const float y = (float)rc.top;
    float w = (float)rc.Width();
    float h = (float)rc.Height();
    float d = radius * 2.0f;

    if (d > w) d = w;
    if (d > h) d = h;

    if (d <= 0.0f)
    {
        path.AddRectangle(Gdiplus::RectF(x, y, w, h));
        return;
    }

    path.StartFigure();
    path.AddArc(x,         y,         d, d, 180.0f, 90.0f);
    path.AddArc(x + w - d, y,         d, d, 270.0f, 90.0f);
    path.AddArc(x + w - d, y + h - d, d, d,   0.0f, 90.0f);
    path.AddArc(x,         y + h - d, d, d,  90.0f, 90.0f);
    path.CloseFigure();
}

void CMyEdit::DrawParentBackground(CDC& dc, const CRect& rc)
{
    (void)rc;

    CWnd* pParent = GetParent();
    if (!pParent || !pParent->GetSafeHwnd())
        return;

    CDC* pDC = &dc;

    CPoint pt(0, 0);
    MapWindowPoints(pParent, &pt, 1);
    CPoint ptOld = pDC->GetViewportOrg();
    pDC->SetViewportOrg(ptOld.x - pt.x, ptOld.y - pt.y);

    pParent->SendMessage(WM_PRINTCLIENT,
                         (WPARAM)pDC->GetSafeHdc(), PRF_CLIENT);

    pDC->SetViewportOrg(ptOld);
}

// ---------------------------------------------------------------------
// 计算文字在客户区内的垂直偏移量
// 注意：现在控件是 ES_MULTILINE（为了 EM_SETRECTNP），
// 但这个函数仍要正常工作，所以删掉了"多行返回 0"的判断。
// ---------------------------------------------------------------------
int CMyEdit::CalcVerticalTextOffset(int cy) const
{
    if (!::IsWindow(GetSafeHwnd()))
        return 0;

    TEXTMETRIC tm = { 0 };
    HDC hdc = ::GetDC(GetSafeHwnd());
    if (!hdc)
        return 0;

    HFONT hFont = (HFONT)::SendMessage(GetSafeHwnd(), WM_GETFONT, 0, 0);
    HGDIOBJ hOld = hFont ? ::SelectObject(hdc, hFont) : NULL;
    ::GetTextMetrics(hdc, &tm);
    if (hOld) ::SelectObject(hdc, hOld);
    ::ReleaseDC(GetSafeHwnd(), hdc);

    int nLineH = tm.tmHeight;
    if (nLineH <= 0)
        nLineH = 16;

    int nOffset = m_nTopMargin;
    switch (m_nVAlign)
    {
    case VAlignCenter:
    {
        int nAvailable = cy - m_nTopMargin - m_nBottomMargin;
        nOffset = m_nTopMargin + (nAvailable - nLineH) / 2;
        break;
    }
    case VAlignBottom:
        nOffset = cy - m_nBottomMargin - nLineH;
        break;
    case VAlignTop:
    default:
        nOffset = m_nTopMargin;
        break;
    }

    if (nOffset < 0) nOffset = 0;
    return nOffset;
}

// ---------------------------------------------------------------------
// 关键：把垂直偏移写进 Edit 控件内部（EM_SETRECTNP）
// 之后无论 Edit 怎么绘制（WM_PAINT / WM_PRINTCLIENT / 增量重绘），
// 文字都画在 nOffsetY 的位置。
// ---------------------------------------------------------------------
void CMyEdit::UpdateFormatRect()
{
    if (!::IsWindow(GetSafeHwnd()))
        return;

    CRect rc;
    GetClientRect(&rc);
    if (rc.IsRectEmpty())
        return;

    const int nOffsetY = CalcVerticalTextOffset(rc.Height());

    CRect rcFormat;
    // left/right 交给 EM_SETMARGINS 控制（SetTextMargin）
    // 这里把 left/right 设成 0，避免覆盖掉左右边距
    rcFormat.left   = 0;
    rcFormat.top    = nOffsetY;
    rcFormat.right  = rc.Width();
    rcFormat.bottom = rc.Height();

    // EM_SETRECTNP 不重绘，所以调用方需要 Invalidate
    SendMessage(EM_SETRECTNP, 0, (LPARAM)&rcFormat);
}

// ---------------------------------------------------------------------
void CMyEdit::OnPaint()
{
    CPaintDC dc(this);

    CRect rc;
    GetClientRect(&rc);
    const int cx = rc.Width();
    const int cy = rc.Height();
    if (cx <= 0 || cy <= 0)
        return;

    EnsureGdiPlusStarted();

    CDC memDC;
    CBitmap bmp;
    CBitmap* pOldBmp = NULL;
    CDC* pDC = &dc;

    if (memDC.CreateCompatibleDC(&dc))
    {
        bmp.CreateCompatibleBitmap(&dc, cx, cy);
        pOldBmp = memDC.SelectObject(&bmp);
        pDC = &memDC;
    }

    // 1) 父窗口背景
    DrawParentBackground(*pDC, rc);

    // 2) 圆角背景
    {
        Gdiplus::Graphics g(pDC->GetSafeHdc());
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);

        Gdiplus::GraphicsPath path;
        BuildRoundedPath(path, rc, (float)m_nRadius);

        if (m_clrBack.GetAlpha() > 0)
        {
            Gdiplus::SolidBrush br(m_clrBack);
            g.FillPath(&br, &path);
        }
    }

    // 3) Edit 内容（垂直位置由 Edit 内部通过 EM_SETRECTNP 决定，直接画即可）
    {
        CDC tempDC;
        CBitmap tempBmp;
        CBitmap* pOldTemp = NULL;
        bool bUseTemp = (tempDC.CreateCompatibleDC(pDC) != FALSE);

        if (bUseTemp)
        {
            tempBmp.CreateCompatibleBitmap(pDC, cx, cy);
            pOldTemp = tempDC.SelectObject(&tempBmp);
            tempDC.FillSolidRect(0, 0, cx, cy, m_clrBack.ToCOLORREF());
        }

        CDC* pContentDC = bUseTemp ? &tempDC : pDC;

        // 直接调用，无任何 DC 偏移技巧
        SendMessage(WM_PRINTCLIENT,
                    (WPARAM)pContentDC->GetSafeHdc(), PRF_CLIENT);

        if (bUseTemp)
        {
            int nSaved = pDC->SaveDC();

            int inset = (m_fBorderWidth > 0.0f)
                      ? (int)(m_fBorderWidth + 0.999f)
                      : 0;

            CRect rcInner(rc);
            rcInner.DeflateRect(inset, inset);

            if (rcInner.Width() > 0 && rcInner.Height() > 0)
            {
                int innerRadius = m_nRadius - inset;
                if (innerRadius < 0) innerRadius = 0;

                CRgn rgn;
                rgn.CreateRoundRectRgn(rcInner.left, rcInner.top,
                                       rcInner.right + 1, rcInner.bottom + 1,
                                       innerRadius * 2, innerRadius * 2);
                pDC->SelectClipRgn(&rgn);
            }

            pDC->BitBlt(0, 0, cx, cy, &tempDC, 0, 0, SRCCOPY);
            pDC->RestoreDC(nSaved);

            if (pOldTemp)
                tempDC.SelectObject(pOldTemp);
        }
    }

    // 4) 边框
    {
        const Gdiplus::Color clrBorder = GetCurrentBorderColor();
        if (clrBorder.GetAlpha() > 0 && m_fBorderWidth > 0)
        {
            Gdiplus::Graphics g(pDC->GetSafeHdc());
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);

            CRect rcBorder(rc);
            rcBorder.DeflateRect((int)(m_fBorderWidth / 2),
                                 (int)(m_fBorderWidth / 2));

            Gdiplus::GraphicsPath pathBorder;
            BuildRoundedPath(pathBorder, rcBorder, (float)m_nRadius);

            Gdiplus::Pen pen(clrBorder, m_fBorderWidth);
            g.DrawPath(&pen, &pathBorder);
        }
    }

    // 5) 输出
    if (pDC == &memDC)
    {
        dc.BitBlt(0, 0, cx, cy, &memDC, 0, 0, SRCCOPY);
        if (pOldBmp)
            memDC.SelectObject(pOldBmp);
    }
}

Gdiplus::Color CMyEdit::GetCurrentBorderColor() const
{
    if (m_bHasFocus && m_crFocusBorder != (COLORREF)-1)
    {
        return Gdiplus::Color(255,
            GetRValue(m_crFocusBorder),
            GetGValue(m_crFocusBorder),
            GetBValue(m_crFocusBorder));
    }
    return m_clrBorder;
}

// ---------------------------------------------------------------------
LRESULT CALLBACK CMyEdit::ParentSubclassProc(HWND hWnd, UINT uMsg,
                                             WPARAM wParam, LPARAM lParam,
                                             UINT_PTR /*uIdSubclass*/,
                                             DWORD_PTR dwRefData)
{
    CMyEdit* pThis = reinterpret_cast<CMyEdit*>(dwRefData);

    if (pThis && ::IsWindow(pThis->m_hWnd))
    {
        if ((uMsg == WM_CTLCOLOREDIT || uMsg == WM_CTLCOLORSTATIC)
            && (HWND)lParam == pThis->m_hWnd)
        {
            CDC* pDC = CDC::FromHandle((HDC)wParam);
            if (pDC)
            {
                COLORREF crText = pThis->m_crText;
                if (!::IsWindowEnabled(pThis->m_hWnd))
                    crText = RGB(150, 150, 150);

                pDC->SetBkColor(pThis->m_clrBack.ToCOLORREF());
                pDC->SetTextColor(crText);
            }
            return (LRESULT)pThis->GetBkBrush();
        }
    }

    return DefSubclassProc(hWnd, uMsg, wParam, lParam);
}

HBRUSH CMyEdit::GetBkBrush()
{
    COLORREF cr = m_clrBack.ToCOLORREF();
    if (m_brushBk.GetSafeHandle() == NULL || m_crBrushColor != cr)
    {
        if (m_brushBk.GetSafeHandle())
            m_brushBk.DeleteObject();
        m_brushBk.CreateSolidBrush(cr);
        m_crBrushColor = cr;
    }
    return (HBRUSH)m_brushBk.GetSafeHandle();
}

// ---------------------------------------------------------------------
void CMyEdit::SetCornerRadius(int nRadius)
{
    if (nRadius < 0) nRadius = 0;
    if (m_nRadius == nRadius) return;
    m_nRadius = nRadius;
    Invalidate();
}

void CMyEdit::SetBkColor(COLORREF crBk)
{
    Gdiplus::Color clr(255, GetRValue(crBk), GetGValue(crBk), GetBValue(crBk));
    if (m_clrBack.GetValue() == clr.GetValue()) return;
    m_clrBack = clr;
    Invalidate();
}

void CMyEdit::SetTextColor(COLORREF crText)
{
    if (m_crText == crText) return;
    m_crText = crText;
    Invalidate();
}

void CMyEdit::SetBorderColor(COLORREF crBorder)
{
    Gdiplus::Color clr(255, GetRValue(crBorder), GetGValue(crBorder), GetBValue(crBorder));
    if (m_clrBorder.GetValue() == clr.GetValue()) return;
    m_clrBorder = clr;
    Invalidate();
}

void CMyEdit::SetBorderWidth(int nWidth)
{
    if (nWidth < 0) nWidth = 0;
    float f = (float)nWidth;
    if (m_fBorderWidth == f) return;
    m_fBorderWidth = f;
    Invalidate();
}

void CMyEdit::SetFocusBorderColor(COLORREF cr)
{
    if (m_crFocusBorder == cr) return;
    m_crFocusBorder = cr;
    if (m_bHasFocus)
        Invalidate();
}

void CMyEdit::SetTextMargin(int nLeft, int nRight)
{
    SendMessage(EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN,
                MAKELONG(nLeft, nRight));
}

void CMyEdit::SetVerticalAlign(VAlign va)
{
    if (m_nVAlign == va) return;
    m_nVAlign = va;
    UpdateFormatRect();
    Invalidate();
}

void CMyEdit::SetVerticalMargin(int nTop, int nBottom)
{
    if (nTop    < 0) nTop    = 0;
    if (nBottom < 0) nBottom = 0;
    if (m_nTopMargin == nTop && m_nBottomMargin == nBottom) return;
    m_nTopMargin    = nTop;
    m_nBottomMargin = nBottom;
    UpdateFormatRect();
    Invalidate();
}
