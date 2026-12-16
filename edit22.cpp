#include "pch.h"          // 旧工程请改成 "stdafx.h"
#include "MyEdit.h"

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

// GDI+ 惰性初始化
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
// 默认风格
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
}

// ---------------------------------------------------------------------
// 初始化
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

    // 去掉系统边框，改由自己绘制
    ModifyStyle(WS_BORDER, 0);
    ModifyStyleEx(WS_EX_CLIENTEDGE | WS_EX_STATICEDGE, 0);

    // 子类化父窗口，拦截 WM_CTLCOLOREDIT / WM_CTLCOLORSTATIC
    CWnd* pParent = GetParent();
    if (pParent && pParent->GetSafeHwnd() != m_hParent)
    {
        m_hParent = pParent->GetSafeHwnd();
        SetWindowSubclass(m_hParent, ParentSubclassProc,
                          (UINT_PTR)this, (DWORD_PTR)this);
    }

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
// 尺寸 / 焦点 / 使能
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
    return TRUE;   // 全部在 OnPaint 里画
}

// ---------------------------------------------------------------------
// 圆角路径（参考 CMyStatic::BuildRoundedPath）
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
    path.AddArc(x,         y,         d, d, 180.0f, 90.0f); // 左上
    path.AddArc(x + w - d, y,         d, d, 270.0f, 90.0f); // 右上
    path.AddArc(x + w - d, y + h - d, d, d,   0.0f, 90.0f); // 右下
    path.AddArc(x,         y + h - d, d, d,  90.0f, 90.0f); // 左下
    path.CloseFigure();
}

// ---------------------------------------------------------------------
// 父窗口背景（参考 CMyStatic::DrawParentBackground）
// 注意：pDC 现在是 memDC，位图大小严格为 cx×cy，不会溢出覆盖其他控件
// ---------------------------------------------------------------------
void CMyEdit::DrawParentBackground(CDC& dc, const CRect& rc)
{
    (void)rc;

    CWnd* pParent = GetParent();
    if (!pParent || !pParent->GetSafeHwnd())
        return;

    CDC* pDC = &dc;

    // 把 DC 原点映射成“父窗口客户区坐标”
    // 让父窗口按自己的坐标画时，正好落在自己的位置上
    CPoint pt(0, 0);
    MapWindowPoints(pParent, &pt, 1);       // 自己在父窗口客户区中的左上角
    CPoint ptOld = pDC->GetViewportOrg();
    pDC->SetViewportOrg(ptOld.x - pt.x, ptOld.y - pt.y);

    pParent->SendMessage(WM_PRINTCLIENT,
                         (WPARAM)pDC->GetSafeHdc(), PRF_CLIENT);

    pDC->SetViewportOrg(ptOld);             // 还原
}

// ---------------------------------------------------------------------
// 绘制（完全按 CMyStatic 的 双缓冲 + GDI+ 结构）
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

    // ===== 双缓冲（关键：防止 DrawParentBackground 溢出影响其他控件） =====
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

    // ===== 2) 圆角背景 + 边框（GDI+，抗锯齿） =====
    {
        Gdiplus::Graphics g(pDC->GetSafeHdc());
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);

        Gdiplus::GraphicsPath path;
        BuildRoundedPath(path, rc, (float)m_nRadius);

        // 背景
        if (m_clrBack.GetAlpha() > 0)
        {
            Gdiplus::SolidBrush br(m_clrBack);
            g.FillPath(&br, &path);
        }

        // 边框（向内缩半个线宽，避免被控件边界裁掉）
        const Gdiplus::Color clrBorder = GetCurrentBorderColor();
        if (clrBorder.GetAlpha() > 0 && m_fBorderWidth > 0)
        {
            CRect rcBorder(rc);
            rcBorder.DeflateRect((int)(m_fBorderWidth / 2),
                                 (int)(m_fBorderWidth / 2));

            Gdiplus::GraphicsPath pathBorder;
            BuildRoundedPath(pathBorder, rcBorder, (float)m_nRadius);

            Gdiplus::Pen pen(clrBorder, m_fBorderWidth);
            g.DrawPath(&pen, &pathBorder);
        }
    } // Graphics 析构时把 GDI+ 绘制提交到 DC

    // ===== 3) Edit 原生内容（文字 / 选区） =====
    // 裁剪到内缩圆角区域，防止 Edit 的矩形背景把圆角和边框盖掉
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

        // 让 Edit 自己的窗口过程把文字/选区画到 pDC
        // 不能用 DefWindowProc(WM_PAINT, ...)
        SendMessage(WM_PRINTCLIENT,
                    (WPARAM)pDC->GetSafeHdc(), PRF_CLIENT);

        pDC->RestoreDC(nSaved);
    }

    // ===== 4) 一次性输出 =====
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
// 父窗口子类化：WM_CTLCOLOREDIT / WM_CTLCOLORSTATIC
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
// 属性接口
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
