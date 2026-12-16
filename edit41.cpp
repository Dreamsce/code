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

    const UINT_PTR TIMER_ID_CARET = 0xEF01;
    const UINT     TIMER_ELAPSE   = 30;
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
    ON_WM_TIMER()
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

    ModifyStyle(WS_BORDER, 0);
    ModifyStyleEx(WS_EX_CLIENTEDGE | WS_EX_STATICEDGE, 0);

    CWnd* pParent = GetParent();
    if (pParent && pParent->GetSafeHwnd() != m_hParent)
    {
        m_hParent = pParent->GetSafeHwnd();
        SetWindowSubclass(m_hParent, ParentSubclassProc,
                          (UINT_PTR)this, (DWORD_PTR)this);
    }

    SetTimer(TIMER_ID_CARET, TIMER_ELAPSE, NULL);
    Invalidate();
}

void CMyEdit::OnDestroy()
{
    KillTimer(TIMER_ID_CARET);

    if (m_hParent && ::IsWindow(m_hParent))
    {
        RemoveWindowSubclass(m_hParent, ParentSubclassProc, (UINT_PTR)this);
        m_hParent = NULL;
    }
    CEdit::OnDestroy();
}

// ---------------------------------------------------------------------
void CMyEdit::OnTimer(UINT_PTR nIDEvent)
{
    if (nIDEvent == TIMER_ID_CARET)
    {
        AdjustCaret();
        return;
    }
    CEdit::OnTimer(nIDEvent);
}

void CMyEdit::AdjustCaret()
{
    if (!::IsWindow(GetSafeHwnd()))
        return;
    if (GetStyle() & ES_MULTILINE)
        return;

    CPoint pt;
    if (!::GetCaretPos(&pt))
        return;

    CRect rc;
    GetClientRect(&rc);
    const int nOffset = CalcVerticalTextOffset(rc.Height());

    if (pt.y == nOffset)
        return;

    ::SetCaretPos(pt.x, nOffset);
}

// ---------------------------------------------------------------------
void CMyEdit::OnSize(UINT nType, int cx, int cy)
{
    CEdit::OnSize(nType, cx, cy);
    Invalidate();
}

void CMyEdit::OnSetFocus(CWnd* pOldWnd)
{
    CEdit::OnSetFocus(pOldWnd);
    m_bHasFocus = true;
    AdjustCaret();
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
int CMyEdit::CalcVerticalTextOffset(int cy) const
{
    if (!::IsWindow(GetSafeHwnd()))
        return 0;
    if (GetStyle() & ES_MULTILINE)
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

    // ===== 1) 父窗口背景 =====
    DrawParentBackground(*pDC, rc);

    // ===== 2) 圆角背景 =====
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

    // ===== 3) Edit 内容（含垂直偏移） =====
    // 关键点：不再修改 tempDC 的 viewport（会被 Edit 内部重置），
    // 改为：
    //   (a) 先让 Edit 正常画到 tmp2（文字天然在顶部，无任何偏移）
    //   (b) 在主 tempDC 上把 tmp2 的内容整体下移 nOffsetY
    // 这样 Edit 内部无论怎样修改 DC 状态都不影响最终偏移。
    {
        const int nOffsetY = CalcVerticalTextOffset(cy);

        // (a) tmp2：Edit 的正规绘制结果
        CDC tmp2DC;
        CBitmap tmp2Bmp;
        CBitmap* pOldTmp2 = NULL;
        bool bTmp2OK = (tmp2DC.CreateCompatibleDC(pDC) != FALSE);
        if (bTmp2OK)
        {
            tmp2Bmp.CreateCompatibleBitmap(pDC, cx, cy);
            pOldTmp2 = tmp2DC.SelectObject(&tmp2Bmp);
            tmp2DC.FillSolidRect(0, 0, cx, cy, m_clrBack.ToCOLORREF());
            SendMessage(WM_PRINTCLIENT,
                        (WPARAM)tmp2DC.GetSafeHdc(), PRF_CLIENT);
        }

        // (b) tempDC：把 tmp2 整体下移 nOffsetY 后作为"内容层"
        CDC tempDC;
        CBitmap tempBmp;
        CBitmap* pOldTemp = NULL;
        bool bTempOK = (tempDC.CreateCompatibleDC(pDC) != FALSE);
        if (bTempOK)
        {
            tempBmp.CreateCompatibleBitmap(pDC, cx, cy);
            pOldTemp = tempDC.SelectObject(&tempBmp);
            tempDC.FillSolidRect(0, 0, cx, cy, m_clrBack.ToCOLORREF());

            if (bTmp2OK)
            {
                // tmp2 顶部 nOffsetY 行会丢弃（本来就是背景色），
                // 其余内容整体下移到 tempDC 的 nOffsetY 处
                int nCopyH = cy - nOffsetY;
                if (nCopyH > 0)
                    tempDC.BitBlt(0, nOffsetY, cx, nCopyH,
                                  &tmp2DC, 0, 0, SRCCOPY);
            }
            else
            {
                // 极端 fallback：单 DC 直画
                SendMessage(WM_PRINTCLIENT,
                            (WPARAM)tempDC.GetSafeHdc(), PRF_CLIENT);
            }

            // 用圆角 clip 把"内容层"合到主 DC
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
        else
        {
            // 极端 fallback：直接画
            SendMessage(WM_PRINTCLIENT,
                        (WPARAM)pDC->GetSafeHdc(), PRF_CLIENT);
        }

        if (pOldTmp2)
            tmp2DC.SelectObject(pOldTmp2);
    }

    // ===== 4) 边框 =====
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

    // ===== 5) 输出 =====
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
    Invalidate();
    AdjustCaret();
}

void CMyEdit::SetVerticalMargin(int nTop, int nBottom)
{
    if (nTop    < 0) nTop    = 0;
    if (nBottom < 0) nBottom = 0;
    if (m_nTopMargin == nTop && m_nBottomMargin == nBottom) return;
    m_nTopMargin    = nTop;
    m_nBottomMargin = nBottom;
    Invalidate();
    AdjustCaret();
}
