#include "pch.h"
#include "CMyEdit.h"

IMPLEMENT_DYNAMIC(CMyEdit, CEdit)

BEGIN_MESSAGE_MAP(CMyEdit, CEdit)
    ON_WM_CREATE()
    ON_WM_SIZE()
    ON_WM_NCCALCSIZE()
    ON_WM_NCPAINT()
    ON_WM_PAINT()
    ON_WM_SETFOCUS()
    ON_MESSAGE(OCM_CTLCOLOREDIT,   &CMyEdit::OnReflectCtlColorEdit)
    ON_MESSAGE(OCM_CTLCOLORSTATIC, &CMyEdit::OnReflectCtlColorStatic)
END_MESSAGE_MAP()

CMyEdit::CMyEdit()
    : m_fRadius(8.0f)
    , m_nBorder(1)
    , m_crBk(RGB(255, 255, 255))
    , m_crText(RGB(0, 0, 0))
    , m_crBorder(RGB(180, 180, 180))
{
    m_brushBk.CreateSolidBrush(m_crBk);
}

CMyEdit::~CMyEdit()
{
}

void CMyEdit::InitStyle()
{
    // 去掉系统边框，否则默认 NC 绘制会干扰
    ModifyStyle(WS_BORDER, 0);
    ModifyStyleEx(WS_EX_CLIENTEDGE, 0);
}

void CMyEdit::PreSubclassWindow()
{
    CEdit::PreSubclassWindow();
    InitStyle();
    Refresh();
}

int CMyEdit::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CEdit::OnCreate(lpCreateStruct) == -1)
        return -1;
    InitStyle();
    Refresh();
    return 0;
}

void CMyEdit::SetRadius(float fRadius)
{
    m_fRadius = max(0.0f, fRadius);
    Refresh();
}

void CMyEdit::SetBorder(int nBorder)
{
    m_nBorder = max(0, nBorder);
    Refresh();
}

void CMyEdit::SetBkColor(COLORREF crBk)
{
    if (m_crBk == crBk) return;
    m_crBk = crBk;

    CBrush newBrush;
    newBrush.CreateSolidBrush(m_crBk);
    m_brushBk.DeleteObject();
    m_brushBk.Attach(newBrush.Detach());

    Invalidate();
    RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE | RDW_ERASE);
}

void CMyEdit::SetTextColor(COLORREF crText)
{
    m_crText = crText;
    Invalidate();
}

void CMyEdit::SetBorderColor(COLORREF crBorder)
{
    m_crBorder = crBorder;
    RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE);
}

// ==================================================================
void CMyEdit::Refresh()
{
    if (!m_hWnd) return;

    // 1) 触发 WM_NCCALCSIZE，挖出 NC 带
    SetWindowPos(NULL, 0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);

    // 2) 设置窗口圆角区域
    UpdateRegion();

    // 3) 重画
    RedrawWindow(NULL, NULL,
        RDW_FRAME | RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);
}

void CMyEdit::UpdateRegion()
{
    CRect rc;
    GetWindowRect(&rc);
    int w = rc.Width();
    int h = rc.Height();

    if (m_fRadius <= 0.0f || w <= 0 || h <= 0)
    {
        SetWindowRgn(NULL, TRUE);
        return;
    }

    // 半径不能超过短边一半，否则圆角重叠成畸形
    int r = (int)m_fRadius;
    r = min(r, min(w, h) / 2);
    if (r <= 0)
    {
        SetWindowRgn(NULL, TRUE);
        return;
    }

    CRgn rgn;
    // 用 w, h 而不是 w+1, h+1，避免区域超出窗口
    rgn.CreateRoundRectRgn(0, 0, w, h, r * 2, r * 2);
    SetWindowRgn((HRGN)rgn.m_hObject, TRUE);
    rgn.Detach();   // ★ 必须 Detach，否则 CRgn 析构会删掉系统正在用的区域
}

// ==================================================================
// 客户区四周缩进，露出 NC 带
// ==================================================================
void CMyEdit::OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS* lpncsp)
{
    RECT* prc = bCalcValidRects ? &lpncsp->rgrc[0] : (RECT*)lpncsp;
    CEdit::OnNcCalcSize(bCalcValidRects, lpncsp);
    ::InflateRect(prc, -m_nBorder, -m_nBorder);
}

void CMyEdit::OnSize(UINT nType, int cx, int cy)
{
    CEdit::OnSize(nType, cx, cy);
    Refresh();
}

// ==================================================================
// NC 只负责铺背景带，不刷客户区，避免擦掉文字
// ==================================================================
void CMyEdit::OnNcPaint()
{
    // 不调用 CEdit::OnNcPaint()，避免默认绘制
    HDC hdc = ::GetWindowDC(m_hWnd);
    if (!hdc) return;

    CRect rcWin;
    GetWindowRect(&rcWin);
    rcWin.OffsetRect(-rcWin.left, -rcWin.top); // 转成窗口坐标 (0,0,W,H)

    // 只填 NC 带（用 ExcludeClipRect 排除客户区）
    CRect rcClient;
    GetClientRect(&rcClient);
    CPoint pt(0, 0);
    ClientToScreen(&pt);
    CRect winRect;
    GetWindowRect(&winRect);
    rcClient.OffsetRect(pt.x - winRect.left, pt.y - winRect.top);

    int saved = ::SaveDC(hdc);
    ::ExcludeClipRect(hdc, rcClient.left, rcClient.top,
                      rcClient.right, rcClient.bottom);
    ::FillRect(hdc, &rcWin, m_brushBk);
    ::RestoreDC(hdc, saved);

    ::ReleaseDC(m_hWnd, hdc);
}

// ==================================================================
// 客户区：先让 Edit 画文字/背景，再用 GetDC 无裁剪补画完整圆角边框
// ==================================================================
void CMyEdit::OnPaint()
{
    CEdit::OnPaint();   // 内部 BeginPaint/EndPaint，画文字和背景

    // 关键：用 GetDC 拿整个窗口 DC，不局限 update region
    HDC hdc = ::GetDC(m_hWnd);
    if (hdc)
    {
        DrawBorder(hdc, true);
        ::ReleaseDC(m_hWnd, hdc);
    }
}

void CMyEdit::OnSetFocus(CWnd* pOldWnd)
{
    CEdit::OnSetFocus(pOldWnd);
    Invalidate();   // 防止焦点变化时局部刷新擦掉边框
}

// ==================================================================
// 画圆角边框（窗口坐标，含 NC 带和客户区边缘）
// bWholeWindow=true 时允许画到整个窗口
// ==================================================================
void CMyEdit::DrawBorder(HDC hdc, bool /*bWholeWindow*/)
{
    if (m_nBorder <= 0 || m_crBorder == CLR_NONE)
        return;

    CRect rcWin;
    GetWindowRect(&rcWin);
    int w = rcWin.Width();
    int h = rcWin.Height();

    int b = m_nBorder;
    int inset = b / 2;   // 笔中心向内缩，使笔的外沿落在窗口边缘
    int r = (int)m_fRadius;
    r = min(r, min(w, h) / 2);
    r = max(0, r - inset);

    int saved = ::SaveDC(hdc);

    HPEN hPen = ::CreatePen(PS_SOLID, b, m_crBorder);
    HPEN hOldPen = (HPEN)::SelectObject(hdc, hPen);
    HBRUSH hOldBrush = (HBRUSH)::SelectObject(hdc, ::GetStockObject(NULL_BRUSH));

    if (r > 0)
        ::RoundRect(hdc, inset, inset, w - inset, h - inset, r * 2, r * 2);
    else
        ::Rectangle(hdc, inset, inset, w - inset, h - inset);

    ::SelectObject(hdc, hOldPen);
    ::SelectObject(hdc, hOldBrush);
    ::DeleteObject(hPen);
    ::RestoreDC(hdc, saved);
}

// ==================================================================
LRESULT CMyEdit::OnReflectCtlColorEdit(WPARAM wParam, LPARAM)
{
    CDC* pDC = CDC::FromHandle((HDC)wParam);
    if (pDC)
    {
        pDC->SetBkColor(m_crBk);
        pDC->SetTextColor(m_crText);
    }
    return (LRESULT)m_brushBk.GetSafeHandle();
}

LRESULT CMyEdit::OnReflectCtlColorStatic(WPARAM wParam, LPARAM)
{
    CDC* pDC = CDC::FromHandle((HDC)wParam);
    if (pDC)
    {
        pDC->SetBkColor(m_crBk);
        pDC->SetTextColor(m_crText);
    }
    return (LRESULT)m_brushBk.GetSafeHandle();
}
