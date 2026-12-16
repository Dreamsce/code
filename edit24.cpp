#include "pch.h"          // 旧工程请改为 "stdafx.h"
#include "MyEdit.h"

#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// ---------------------------------------------------------------------
// GDI+ 惰性初始化
// ---------------------------------------------------------------------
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

    inline Gdiplus::Color ToGdiColor(COLORREF cr, BYTE alpha = 255)
    {
        return Gdiplus::Color(alpha, GetRValue(cr), GetGValue(cr), GetBValue(cr));
    }
}

IMPLEMENT_DYNAMIC(CMyEdit, CEdit)

// ---------------------------------------------------------------------
// 构造 / 析构
// ---------------------------------------------------------------------
CMyEdit::CMyEdit()
    : m_nRadius(8)
    , m_fBorderWidth(1.0f)
    , m_crBk(RGB(245, 247, 250))
    , m_crText(RGB(30, 30, 30))
    , m_crBorder(RGB(200, 200, 200))
    , m_crFocusBorder(RGB(80, 140, 230))   // 默认焦点色，避免没调 SetDefaultStyle 时永远不变蓝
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
    ON_WM_DESTROY()
END_MESSAGE_MAP()

// ---------------------------------------------------------------------
// 一键默认风格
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

    // 移除系统边框，全部自己绘制
    ModifyStyle(WS_BORDER, 0);
    ModifyStyleEx(WS_EX_CLIENTEDGE | WS_EX_STATICEDGE, 0);
    ModifyStyle(0, WS_CLIPSIBLINGS);

    // 子类化控件自身：接管 WM_PAINT / WM_ERASEBKGND / 输入后全窗刷新
    SetWindowSubclass(m_hWnd, SelfSubclassProc, (UINT_PTR)this, (DWORD_PTR)this);

    // 子类化父窗口：接管 WM_CTLCOLOREDIT / WM_CTLCOLORSTATIC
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
    if (m_hWnd && ::IsWindow(m_hWnd))
        RemoveWindowSubclass(m_hWnd, SelfSubclassProc, (UINT_PTR)this);

    if (m_hParent && ::IsWindow(m_hParent))
    {
        RemoveWindowSubclass(m_hParent, ParentSubclassProc, (UINT_PTR)this);
        m_hParent = NULL;
    }

    CEdit::OnDestroy();
}

void CMyEdit::PostNcDestroy()
{
    CEdit::PostNcDestroy();
}

void CMyEdit::OnSize(UINT nType, int cx, int cy)
{
    CEdit::OnSize(nType, cx, cy);
    Invalidate(FALSE);
}

// ---------------------------------------------------------------------
// 圆角路径
// ---------------------------------------------------------------------
void CMyEdit::BuildRoundedPath(Gdiplus::GraphicsPath& path,
                               const Gdiplus::RectF& rc, float radius) const
{
    const float x = rc.X;
    const float y = rc.Y;
    const float w = rc.Width;
    const float h = rc.Height;

    float d = radius * 2.0f;
    if (d > w) d = w;
    if (d > h) d = h;

    if (d <= 0.0f)
    {
        path.AddRectangle(rc);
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
// 把父窗口背景画到 memDC
// ---------------------------------------------------------------------
void CMyEdit::DrawParentBackground(CDC& dc, const CRect& /*rc*/)
{
    CWnd* pParent = GetParent();
    if (!pParent || !pParent->GetSafeHwnd())
        return;

    int nSaved = dc.SaveDC();

    CPoint pt(0, 0);
    MapWindowPoints(pParent, &pt, 1);

    CPoint ptOld = dc.GetViewportOrg();
    dc.SetViewportOrg(ptOld.x - pt.x, ptOld.y - pt.y);

    pParent->SendMessage(WM_PRINTCLIENT,
                         (WPARAM)dc.GetSafeHdc(), PRF_CLIENT);

    dc.RestoreDC(nSaved);
}

// ---------------------------------------------------------------------
// 当前边框色（直接判断系统焦点，确保一定变蓝）
// ---------------------------------------------------------------------
COLORREF CMyEdit::GetCurrentBorderColor() const
{
    bool bFocus = m_bHasFocus || (::GetFocus() == m_hWnd);
    if (bFocus && m_crFocusBorder != (COLORREF)-1)
        return m_crFocusBorder;
    return m_crBorder;
}

// ---------------------------------------------------------------------
// 核心绘制：双缓冲 + 父窗口背景 + GDI+ 圆角 + Edit 内容合成 + 边框
// ---------------------------------------------------------------------
void CMyEdit::DrawControl(HDC hdcTarget)
{
    if (!hdcTarget)
        return;

    CRect rc;
    GetClientRect(&rc);
    const int cx = rc.Width();
    const int cy = rc.Height();
    if (cx <= 0 || cy <= 0)
        return;

    EnsureGdiPlusStarted();

    CDC* pTargetDC = CDC::FromHandle(hdcTarget);
    if (!pTargetDC)
        return;

    // 主双缓冲
    CDC memDC;
    CBitmap bmp;
    CBitmap* pOldBmp = NULL;
    if (!memDC.CreateCompatibleDC(pTargetDC))
        return;

    bmp.CreateCompatibleBitmap(pTargetDC, cx, cy);
    pOldBmp = memDC.SelectObject(&bmp);

    // 1) 父窗口背景（圆角外四角最终透出父窗口）
    DrawParentBackground(memDC, rc);

    // 2) GDI+ 抗锯齿圆角背景
    {
        Gdiplus::Graphics g(memDC.GetSafeHdc());
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);

        Gdiplus::GraphicsPath path;
        BuildRoundedPath(path,
                         Gdiplus::RectF(0.0f, 0.0f, (Gdiplus::REAL)cx, (Gdiplus::REAL)cy),
                         (float)m_nRadius);

        Gdiplus::SolidBrush br(ToGdiColor(m_crBk));
        g.FillPath(&br, &path);
    }

    // 3) Edit 内容：先复制主背景到 tempDC，再让 Edit 画文字/选区，
    //    最后按内缩圆角裁剪合成回 memDC
    {
        CDC tempDC;
        CBitmap tempBmp;
        CBitmap* pOldTemp = NULL;

        if (tempDC.CreateCompatibleDC(&memDC))
        {
            tempBmp.CreateCompatibleBitmap(&memDC, cx, cy);
            pOldTemp = tempDC.SelectObject(&tempBmp);

            // 复制已经画好的父窗口背景 + 圆角背景，保证圆角边缘像素一致
            tempDC.BitBlt(0, 0, cx, cy, &memDC, 0, 0, SRCCOPY);

            // 让 Edit 自身窗口过程把文字/选区画到 tempDC
            // 父窗口返回 HOLLOW_BRUSH + TRANSPARENT，不会刷矩形背景
            SendMessage(WM_PRINTCLIENT,
                        (WPARAM)tempDC.GetSafeHdc(), PRF_CLIENT);

            // 裁剪到内缩圆角区域，防止内容覆盖边框
            int nSaved = memDC.SaveDC();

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
                memDC.SelectClipRgn(&rgn);
            }

            memDC.BitBlt(0, 0, cx, cy, &tempDC, 0, 0, SRCCOPY);
            memDC.RestoreDC(nSaved);

            tempDC.SelectObject(pOldTemp);
        }
    }

    // 4) 抗锯齿圆角边框（最后画，永远在最上层）
    if (m_fBorderWidth > 0.0f)
    {
        const COLORREF crBorder = GetCurrentBorderColor();

        Gdiplus::Graphics g(memDC.GetSafeHdc());
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);

        const float half = m_fBorderWidth / 2.0f;
        Gdiplus::RectF rf(half, half,
                          (Gdiplus::REAL)cx - m_fBorderWidth,
                          (Gdiplus::REAL)cy - m_fBorderWidth);

        Gdiplus::GraphicsPath pathBorder;
        BuildRoundedPath(pathBorder, rf, (float)m_nRadius);

        Gdiplus::Pen pen(ToGdiColor(crBorder), m_fBorderWidth);
        g.DrawPath(&pen, &pathBorder);
    }

    // 5) 一次性输出到目标 DC
    ::BitBlt(hdcTarget, 0, 0, cx, cy,
             memDC.GetSafeHdc(), 0, 0, SRCCOPY);

    if (pOldBmp)
        memDC.SelectObject(pOldBmp);
}

// ---------------------------------------------------------------------
// 控件自身子类化：接管 WM_PAINT / WM_ERASEBKGND，输入后强制全窗重绘
// ---------------------------------------------------------------------
LRESULT CALLBACK CMyEdit::SelfSubclassProc(HWND hWnd, UINT uMsg,
                                           WPARAM wParam, LPARAM lParam,
                                           UINT_PTR /*uIdSubclass*/,
                                           DWORD_PTR dwRefData)
{
    CMyEdit* pThis = reinterpret_cast<CMyEdit*>(dwRefData);

    switch (uMsg)
    {
    case WM_ERASEBKGND:
        return 1;   // 背景全部由 DrawControl 绘制

    case WM_NCPAINT:
        return 0;   // 无系统非客户区

    case WM_PAINT:
    {
        if (!pThis)
            break;

        PAINTSTRUCT ps;
        HDC hdc = ::BeginPaint(hWnd, &ps);

        // 用完整客户区 DC 绘制，绕开 ps.rcPaint 局部裁剪，
        // 保证即使 Edit 内部局部刷/滚动，也整块恢复圆角
        HDC hdcFull = ::GetDC(hWnd);
        if (hdcFull)
        {
            pThis->DrawControl(hdcFull);
            ::ReleaseDC(hWnd, hdcFull);
        }
        else if (hdc)
        {
            pThis->DrawControl(hdc);
        }

        ::EndPaint(hWnd, &ps);
        return 0;
    }

    case WM_SETFOCUS:
    {
        LRESULT lr = DefSubclassProc(hWnd, uMsg, wParam, lParam);
        if (pThis)
        {
            pThis->m_bHasFocus = true;
            ::InvalidateRect(hWnd, NULL, FALSE);
            ::UpdateWindow(hWnd);
        }
        return lr;
    }

    case WM_KILLFOCUS:
    {
        LRESULT lr = DefSubclassProc(hWnd, uMsg, wParam, lParam);
        if (pThis)
        {
            pThis->m_bHasFocus = false;
            ::InvalidateRect(hWnd, NULL, FALSE);
            ::UpdateWindow(hWnd);
        }
        return lr;
    }

    // 点击 / 输入 / 粘贴 / 设置文本 / 滚动后：
    // 立即整窗无效，防止内部局部绘制把圆角变成直角
    case WM_LBUTTONDOWN:
    case WM_LBUTTONUP:
    case WM_LBUTTONDBLCLK:
    case WM_RBUTTONDOWN:
    case WM_RBUTTONUP:
    case WM_CHAR:
    case WM_KEYDOWN:
    case WM_KEYUP:
    case WM_SETTEXT:
    case WM_PASTE:
    case WM_CUT:
    case WM_CLEAR:
    case WM_UNDO:
    case EM_UNDO:
    case EM_REPLACESEL:
    case EM_SETSEL:
    case EM_SCROLLCARET:
    case WM_VSCROLL:
    case WM_HSCROLL:
    {
        LRESULT lr = DefSubclassProc(hWnd, uMsg, wParam, lParam);
        ::InvalidateRect(hWnd, NULL, FALSE);
        return lr;
    }

    case WM_MOUSEMOVE:
    {
        LRESULT lr = DefSubclassProc(hWnd, uMsg, wParam, lParam);
        // 仅在左键拖动选择时整窗刷新，避免普通移动鼠标时高频重绘
        if ((::GetKeyState(VK_LBUTTON) & 0x8000) != 0)
            ::InvalidateRect(hWnd, NULL, FALSE);
        return lr;
    }

    default:
        break;
    }

    return DefSubclassProc(hWnd, uMsg, wParam, lParam);
}

// ---------------------------------------------------------------------
// 父窗口子类化：WM_CTLCOLOREDIT / WM_CTLCOLORSTATIC
// 返回 HOLLOW_BRUSH + TRANSPARENT，禁止 Edit 刷矩形背景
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

                pDC->SetTextColor(crText);
                pDC->SetBkColor(pThis->m_crBk);
                pDC->SetBkMode(TRANSPARENT);
            }

            // 返回空心刷，阻止 Edit 用纯色刷 FillRect 覆盖圆角
            return (LRESULT)::GetStockObject(HOLLOW_BRUSH);
        }
    }

    return DefSubclassProc(hWnd, uMsg, wParam, lParam);
}

// ---------------------------------------------------------------------
// 属性接口
// ---------------------------------------------------------------------
void CMyEdit::SetCornerRadius(int nRadius)
{
    if (nRadius < 0) nRadius = 0;
    if (m_nRadius == nRadius) return;
    m_nRadius = nRadius;
    Invalidate(FALSE);
}

void CMyEdit::SetBkColor(COLORREF crBk)
{
    if (m_crBk == crBk) return;
    m_crBk = crBk;
    Invalidate(FALSE);
}

void CMyEdit::SetTextColor(COLORREF crText)
{
    if (m_crText == crText) return;
    m_crText = crText;
    Invalidate(FALSE);
}

void CMyEdit::SetBorderColor(COLORREF crBorder)
{
    if (m_crBorder == crBorder) return;
    m_crBorder = crBorder;
    Invalidate(FALSE);
}

void CMyEdit::SetBorderWidth(int nWidth)
{
    if (nWidth < 0) nWidth = 0;
    float f = (float)nWidth;
    if (m_fBorderWidth == f) return;
    m_fBorderWidth = f;
    Invalidate(FALSE);
}

void CMyEdit::SetFocusBorderColor(COLORREF cr)
{
    if (m_crFocusBorder == cr) return;
    m_crFocusBorder = cr;
    if (::GetFocus() == m_hWnd)
        Invalidate(FALSE);
}

void CMyEdit::SetTextMargin(int nLeft, int nRight)
{
    SendMessage(EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN,
                MAKELONG(nLeft, nRight));
}
