#include "pch.h"      // VS2019 新建工程用 pch.h；老工程是 stdafx.h
#include "CMyStatic.h"

IMPLEMENT_DYNAMIC(CMyStatic, CStatic)

static Gdiplus::Color CrToColor(COLORREF cr)
{
    if (cr == CLR_INVALID)
        return Gdiplus::Color(0, 0, 0, 0);        // 透明
    return Gdiplus::Color(255, GetRValue(cr), GetGValue(cr), GetBValue(cr));
}

CMyStatic::CMyStatic()
    : m_fBorderWidth(1.0f)
    , m_nRadius(0)
    , m_nTextFormat(0)
    , m_clrTextDisabled(::GetSysColor(COLOR_GRAYTEXT))
{
    m_clrBack   = Gdiplus::Color(0, 0, 0, 0);     // 透明
    m_clrBorder = Gdiplus::Color(0, 0, 0, 0);     // 透明
    m_clrText   = Gdiplus::Color(255, 0, 0, 0);   // 黑
    m_nPadding[0] = m_nPadding[1] = m_nPadding[2] = m_nPadding[3] = 0;
}

CMyStatic::~CMyStatic() {}

BEGIN_MESSAGE_MAP(CMyStatic, CStatic)
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
    ON_WM_ENABLE()
    ON_MESSAGE(WM_SETTEXT, OnSetText)
END_MESSAGE_MAP()

// ---------------- 配置接口 ----------------
void CMyStatic::SetBackgroundColor(COLORREF cr)        { m_clrBack = CrToColor(cr); Invalidate(); }
void CMyStatic::SetBackgroundColor(Gdiplus::Color clr) { m_clrBack = clr;         Invalidate(); }

void CMyStatic::SetBorder(COLORREF cr, float fWidth)
{
    m_clrBorder = CrToColor(cr); m_fBorderWidth = fWidth; Invalidate();
}
void CMyStatic::SetBorder(Gdiplus::Color clr, float fWidth)
{
    m_clrBorder = clr; m_fBorderWidth = fWidth; Invalidate();
}

void CMyStatic::SetCornerRadius(int nRadius)          { m_nRadius = nRadius;  Invalidate(); }
void CMyStatic::SetTextColor(COLORREF cr)              { m_clrText = CrToColor(cr); Invalidate(); }
void CMyStatic::SetTextColor(Gdiplus::Color clr)      { m_clrText = clr;         Invalidate(); }
void CMyStatic::SetDisabledTextColor(COLORREF cr)     { m_clrTextDisabled = cr;  Invalidate(); }
void CMyStatic::SetTextPadding(int l, int t, int r, int b)
{
    m_nPadding[0] = l; m_nPadding[1] = t;
    m_nPadding[2] = r; m_nPadding[3] = b;
    Invalidate();
}
void CMyStatic::SetTextAlignment(UINT nFormat)         { m_nTextFormat = nFormat; Invalidate(); }

// ---------------- 消息处理 ----------------

BOOL CMyStatic::OnEraseBkgnd(CDC* /*pDC*/)
{
    return TRUE;   // 擦除交给 OnPaint 里的双缓冲，避免闪烁
}

void CMyStatic::OnEnable(BOOL /*bEnable*/)
{
    Invalidate();  // 禁用态切换时重绘
}

LRESULT CMyStatic::OnSetText(WPARAM wParam, LPARAM lParam)
{
    LRESULT lRes = DefWindowProc(WM_SETTEXT, wParam, lParam);
    Invalidate();  // SetWindowText 后立即刷新
    return lRes;
}

void CMyStatic::OnPaint()
{
    CPaintDC dc(this);
    CRect rc;
    GetClientRect(&rc);
    const int cx = rc.Width();
    const int cy = rc.Height();
    if (cx <= 0 || cy <= 0)
        return;

    // --- 双缓冲 ---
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

    // 1) 父窗口背景（圆角之外露出的部分）
    DrawParentBackground(*pDC, rc);

    // 2) 圆角背景 + 边框（GDI+，抗锯齿）
    {
        Gdiplus::Graphics g(pDC->GetSafeHdc());
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);

        Gdiplus::GraphicsPath path;
        BuildRoundedPath(path, rc, m_nRadius);

        if (m_clrBack.GetAlpha() > 0)
        {
            Gdiplus::SolidBrush br(m_clrBack);
            g.FillPath(&br, &path);
        }

        if (m_clrBorder.GetAlpha() > 0 && m_fBorderWidth > 0)
        {
            // 边框向内缩半个线宽，避免被控件边界裁掉
            CRect rcBorder(rc);
            rcBorder.DeflateRect((int)(m_fBorderWidth / 2),
                                 (int)(m_fBorderWidth / 2));
            Gdiplus::GraphicsPath pathBorder;
            BuildRoundedPath(pathBorder, rcBorder, m_nRadius);

            Gdiplus::Pen pen(m_clrBorder, m_fBorderWidth);
            g.DrawPath(&pen, &pathBorder);
        }
    } // Graphics 析构时把 GDI+ 绘制提交到 DC

    // 3) 文字（GDI，字体/DPI 行为与系统 Static 一致）
    DrawMyText(*pDC, rc);

    // 4) 一次性输出
    if (pDC == &memDC)
    {
        dc.BitBlt(0, 0, cx, cy, &memDC, 0, 0, SRCCOPY);
        memDC.SelectObject(pOldBmp);
    }
}

// ---------------- 私有实现 ----------------

void CMyStatic::BuildRoundedPath(Gdiplus::GraphicsPath& path,
                                 const CRect& rc, int nRadius) const
{
    path.Reset();
    const REAL w = (REAL)rc.Width();
    const REAL h = (REAL)rc.Height();

    if (nRadius <= 0)
    {
        path.AddRectangle(Gdiplus::RectF(0.0f, 0.0f, w, h));
        return;
    }

    REAL d = (REAL)(nRadius * 2);
    if (d > w) d = w;
    if (d > h) d = h;

    path.StartFigure();
    path.AddArc(0.0f,    0.0f,    d, d, 180.0f, 90.0f);  // 左上
    path.AddArc(w - d,   0.0f,    d, d, 270.0f, 90.0f);  // 右上
    path.AddArc(w - d,   h - d,   d, d,   0.0f, 90.0f);  // 右下
    path.AddArc(0.0f,    h - d,   d, d,  90.0f, 90.0f);  // 左下
    path.CloseFigure();
}

void CMyStatic::DrawParentBackground(CDC& dc, const CRect& rc)
{
    // 与普通 Static 相同：向父窗口发 WM_CTLCOLORSTATIC 要背景刷，
    // 这样父对话框在 OnCtlColor 里返回的自定义背景也能正确衔接
    HBRUSH hBrush = NULL;
    CWnd* pParent = GetParent();
    if (pParent && pParent->GetSafeHwnd())
    {
        hBrush = (HBRUSH)pParent->SendMessage(WM_CTLCOLORSTATIC,
                                              (WPARAM)dc.GetSafeHdc(),
                                              (LPARAM)GetSafeHwnd());
    }
    if (hBrush == NULL)
        hBrush = ::GetSysColorBrush(COLOR_BTNFACE);

    ::FillRect(dc.GetSafeHdc(), rc, hBrush);
}

UINT CMyStatic::GetFormatFromStyle() const
{
    const LONG lStyle = GetStyle();
    UINT nFormat = DT_NOPREFIX | DT_WORDBREAK | DT_LEFT;

    if (lStyle & SS_CENTERIMAGE)          // 垂直居中 + 单行
    {
        nFormat = DT_NOPREFIX | DT_SINGLELINE | DT_VCENTER | DT_LEFT;
    }
    else if (lStyle & SS_LEFTNOWORDWRAP)  // 不换行
    {
        nFormat = DT_NOPREFIX | DT_LEFT;
    }

    if (lStyle & SS_CENTER)
        nFormat = (nFormat & ~(DT_RIGHT | DT_CENTER)) | DT_CENTER;
    else if (lStyle & SS_RIGHT)
        nFormat = (nFormat & ~(DT_RIGHT | DT_CENTER)) | DT_RIGHT;

    return nFormat;
}

void CMyStatic::DrawMyText(CDC& dc, const CRect& rcClient)
{
    if (m_clrText.GetAlpha() == 0)
        return;

    CString strText;
    GetWindowText(strText);
    if (strText.IsEmpty())
        return;

    CRect rc = rcClient;
    rc.DeflateRect(m_nPadding[0], m_nPadding[1], m_nPadding[2], m_nPadding[3]);
    if (rc.Width() <= 0 || rc.Height() <= 0)
        return;

    const UINT nFormat = (m_nTextFormat != 0) ? m_nTextFormat : GetFormatFromStyle();

    dc.SetTextColor(IsWindowEnabled() ? m_clrText.ToCOLORREF() : m_clrTextDisabled);
    dc.SetBkMode(TRANSPARENT);

    // 使用控件当前字体（对话框字体或 CWnd::SetFont 设置的字体）
    CFont* pFont = GetFont();
    CFont* pOldFont = NULL;
    if (pFont && pFont->GetSafeHandle())
        pOldFont = dc.SelectObject(pFont);

    dc.DrawText(strText, rc, nFormat);

    if (pOldFont)
        dc.SelectObject(pOldFont);
}
