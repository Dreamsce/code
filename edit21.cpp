#include "pch.h"          // 若为旧工程请改成 "stdafx.h"
#include "MyEdit.h"

#include <algorithm>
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

// ---------------------------------------------------------------------
// GDI+ 惰性初始化（首次绘制时自动完成；进程退出由系统回收）
// 如果你的工程里已经在 InitInstance 中 GdiplusStartup，也不会冲突，
// GDI+ 内部自带引用计数。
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
}

IMPLEMENT_DYNAMIC(CMyEdit, CEdit)

// ---------------------------------------------------------------------
// 构造 / 析构
// ---------------------------------------------------------------------
CMyEdit::CMyEdit()
    : m_nRadius(8)
    , m_nBorderWidth(1)
    , m_crBk(RGB(255, 255, 255))
    , m_crText(RGB(0, 0, 0))
    , m_crBorder(RGB(190, 190, 190))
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
    Init();                       // 对话框 DDX_Control / SubclassDlgItem 走这里
}

int CMyEdit::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CEdit::OnCreate(lpCreateStruct) == -1)
        return -1;
    Init();                       // 动态 Create 走这里
    return 0;
}

void CMyEdit::Init()
{
    if (m_bInited)
        return;
    m_bInited = true;

    // 去掉系统边框，全部由自己绘制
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
// 尺寸 / 焦点 / 使能变化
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
    Invalidate();                 // 禁用/启用时文字颜色要变
}

// ---------------------------------------------------------------------
// 背景擦除：全部交给 OnPaint
// ---------------------------------------------------------------------
BOOL CMyEdit::OnEraseBkgnd(CDC* /*pDC*/)
{
    return TRUE;
}

// ---------------------------------------------------------------------
// 圆角路径：d 为圆角直径
// ---------------------------------------------------------------------
void CMyEdit::BuildRoundPath(Gdiplus::GraphicsPath& path,
                             float w, float h, float d) const
{
    if (d > w) d = w;
    if (d > h) d = h;

    if (d <= 0.0f)
    {
        path.AddRectangle(Gdiplus::RectF(0.0f, 0.0f, w, h));
        return;
    }

    path.StartFigure();
    path.AddArc(0.0f,   0.0f,   d, d, 180.0f, 90.0f);  // 左上
    path.AddArc(w - d,  0.0f,   d, d, 270.0f, 90.0f);  // 右上
    path.AddArc(w - d,  h - d,  d, d,   0.0f, 90.0f);  // 右下
    path.AddArc(0.0f,   h - d,  d, d,  90.0f, 90.0f);  // 左下
    path.CloseFigure();
}

// ---------------------------------------------------------------------
// 把父窗口背景画到当前 DC（圆角外四角透出父窗口）
// ---------------------------------------------------------------------
void CMyEdit::DrawParentBackground(CDC& dc, const CRect& /*rc*/)
{
    CWnd* pParent = GetParent();
    if (!pParent || !pParent->GetSafeHwnd())
        return;

    CDC* pDC = &dc;

    // 把 DC 原点映射成“父窗口客户区坐标”
    // 让父窗口按自己的坐标画时，正好落在自己的位置上
    CPoint pt(0, 0);
    MapWindowPoints(pParent, &pt, 1);

    CPoint ptOld = pDC->GetViewportOrg();
    pDC->SetViewportOrg(ptOld.x - pt.x, ptOld.y - pt.y);

    pParent->SendMessage(WM_PRINTCLIENT,
                         (WPARAM)pDC->GetSafeHdc(), PRF_CLIENT);

    pDC->SetViewportOrg(ptOld);   // 还原
}

// ---------------------------------------------------------------------
// 绘制
// ---------------------------------------------------------------------
void CMyEdit::OnPaint()
{
    CPaintDC dc(this);

    CRect rc;
    GetClientRect(&rc);
    const int w = rc.Width();
    const int h = rc.Height();
    if (w <= 0 || h <= 0)
        return;

    EnsureGdiPlusStarted();

    // 圆角半径 clamp
    int maxR = (w < h ? w : h) / 2;
    int r = m_nRadius;
    if (r > maxR) r = maxR;
    if (r < 0)    r = 0;
    const float d = (float)(r * 2);

    // 1) 父窗口背景铺底，圆角四角外侧显示父窗口背景
    DrawParentBackground(dc, rc);

    // 2) GDI+ 抗锯齿填充圆角背景
    {
        Gdiplus::Graphics g(dc.GetSafeHdc());
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

        Gdiplus::GraphicsPath path;
        BuildRoundPath(path, (float)w, (float)h, d);

        Gdiplus::SolidBrush br(Gdiplus::Color(
            255,
            GetRValue(m_crBk), GetGValue(m_crBk), GetBValue(m_crBk)));
        g.FillPath(&br, &path);
    }

    // 3) 裁剪到内缩圆角区域，让系统 EDIT 过程画文字 / 选区 / 光标
    int inset = (m_nBorderWidth > 0) ? m_nBorderWidth : 0;
    int cw = w - inset * 2;
    int ch = h - inset * 2;
    if (cw > 0 && ch > 0)
    {
        int innerRadius = r - inset;
        if (innerRadius < 0) innerRadius = 0;

        CRgn rgn;
        rgn.CreateRoundRectRgn(inset, inset,
                               inset + cw + 1, inset + ch + 1,
                               innerRadius * 2, innerRadius * 2);
        dc.SelectClipRgn(&rgn);
    }

    // 让 EDIT 原生窗口过程画内容（DC 已裁剪在圆角内部）
    DefWindowProc(WM_PAINT, (WPARAM)dc.GetSafeHdc(), 0);

    dc.SelectClipRgn(NULL);

    // 4) 最后画抗锯齿圆角边框（覆盖在最上层，不遮挡内部文字）
    if (m_nBorderWidth > 0)
    {
        COLORREF crBorder = GetCurrentBorderColor();

        Gdiplus::Graphics g(dc.GetSafeHdc());
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);

        const float bw = (float)m_nBorderWidth;
        const float half = bw / 2.0f;

        float bd = d - bw;
        if (bd < 0.0f) bd = 0.0f;

        Gdiplus::GraphicsPath path;
        BuildRoundPath(path, (float)w - bw, (float)h - bw, bd);

        Gdiplus::Matrix m;
        m.Translate(half, half);
        path.Transform(&m);

        Gdiplus::Pen pen(Gdiplus::Color(
            255,
            GetRValue(crBorder), GetGValue(crBorder), GetBValue(crBorder)), bw);
        g.DrawPath(&pen, &path);
    }
}

COLORREF CMyEdit::GetCurrentBorderColor() const
{
    if (m_bHasFocus && m_crFocusBorder != (COLORREF)-1)
        return m_crFocusBorder;
    return m_crBorder;
}

// ---------------------------------------------------------------------
// 父窗口子类化：拦截 WM_CTLCOLOREDIT / WM_CTLCOLORSTATIC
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
                    crText = RGB(150, 150, 150);   // 禁用状态文字变灰

                pDC->SetBkColor(pThis->m_crBk);
                pDC->SetTextColor(crText);
            }
            return (LRESULT)pThis->GetBkBrush();
        }
    }

    return DefSubclassProc(hWnd, uMsg, wParam, lParam);
}

HBRUSH CMyEdit::GetBkBrush()
{
    if (m_brushBk.GetSafeHandle() == NULL || m_crBrushColor != m_crBk)
    {
        if (m_brushBk.GetSafeHandle())
            m_brushBk.DeleteObject();
        m_brushBk.CreateSolidBrush(m_crBk);
        m_crBrushColor = m_crBk;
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
    if (m_crBk == crBk) return;
    m_crBk = crBk;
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
    if (m_crBorder == crBorder) return;
    m_crBorder = crBorder;
    Invalidate();
}

void CMyEdit::SetBorderWidth(int nWidth)
{
    if (nWidth < 0) nWidth = 0;
    if (m_nBorderWidth == nWidth) return;
    m_nBorderWidth = nWidth;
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
