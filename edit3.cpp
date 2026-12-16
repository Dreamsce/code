#include "pch.h"
#include "RoundEdit.h"

IMPLEMENT_DYNAMIC(CRoundEdit, CEdit)

BEGIN_MESSAGE_MAP(CRoundEdit, CEdit)
    ON_WM_SIZE()
    ON_WM_SETFOCUS()
    ON_MESSAGE(OCM_CTLCOLOREDIT,   &CRoundEdit::OnReflectCtlColorEdit)
    ON_MESSAGE(OCM_CTLCOLORSTATIC, &CRoundEdit::OnReflectCtlColorStatic)
    ON_WM_PAINT()
END_MESSAGE_MAP()

CRoundEdit::CRoundEdit()
    : m_nRadius(8)
    , m_crBk(RGB(255, 255, 255))
    , m_crText(RGB(0, 0, 0))
    , m_crBorder(RGB(200, 200, 200))
    , m_nBorderWidth(1)
    , m_bRound(true)
{
    m_brushBk.CreateSolidBrush(m_crBk);
}

CRoundEdit::~CRoundEdit()
{
}

// ------------------------------------------------------------------
// 去掉系统边框；此时窗口已有大小，立即设置圆角区域
void CRoundEdit::PreSubclassWindow()
{
    CEdit::PreSubclassWindow();

    ModifyStyle(WS_BORDER, 0);
    ModifyStyleEx(WS_EX_CLIENTEDGE, 0);

    UpdateRoundRegion();
}

// ------------------------------------------------------------------
void CRoundEdit::SetCornerRadius(int nRadius)
{
    m_nRadius = max(0, nRadius);
    UpdateRoundRegion();
    Invalidate();
}

void CRoundEdit::EnableRound(bool bEnable)
{
    m_bRound = bEnable;
    UpdateRoundRegion();
    Invalidate();
}

void CRoundEdit::SetBkColor(COLORREF crBk)
{
    if (m_crBk == crBk) return;

    m_crBk = crBk;

    CBrush newBrush;
    newBrush.CreateSolidBrush(m_crBk);
    m_brushBk.DeleteObject();
    m_brushBk.Attach(newBrush.Detach());

    Invalidate();
}

void CRoundEdit::SetTextColor(COLORREF crText)
{
    m_crText = crText;
    Invalidate();
}

void CRoundEdit::SetBorderColor(COLORREF crBorder)
{
    m_crBorder = crBorder;
    Invalidate();
}

void CRoundEdit::SetBorderWidth(int nWidth)
{
    m_nBorderWidth = max(0, nWidth);
    Invalidate();
}

// ------------------------------------------------------------------
// 文本内边距：多行 Edit 用 EM_SETRECTNP，单行用 EM_SETMARGINS
void CRoundEdit::SetTextPadding(int nLeft, int nTop, int nRight, int nBottom)
{
    CRect rc;
    GetClientRect(&rc);
    rc.left   += nLeft;
    rc.top    += nTop;
    rc.right  -= nRight;
    rc.bottom -= nBottom;

    // 多行 Edit 生效
    SendMessage(EM_SETRECTNP, 0, (LPARAM)&rc);

    // 单行 Edit 用左右边距（上下由控件高度决定）
    SendMessage(EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN,
                MAKELPARAM(nLeft, nRight));

    Invalidate();
}

void CRoundEdit::Refresh()
{
    UpdateRoundRegion();
    Invalidate();
}

// ------------------------------------------------------------------
// 真圆角：SetWindowRgn 裁剪整个窗口
void CRoundEdit::UpdateRoundRegion()
{
    if (!m_hWnd)
        return;

    if (!m_bRound || m_nRadius <= 0)
    {
        SetWindowRgn(NULL, TRUE);
        return;
    }

    CRect rc;
    GetClientRect(&rc);
    if (rc.Width() <= 0 || rc.Height() <= 0)
        return;   // 大小还没确定，等 OnSize 再来

    int r = min(m_nRadius, min(rc.Width(), rc.Height()) / 2);
    if (r <= 0)
    {
        SetWindowRgn(NULL, TRUE);
        return;
    }

    // 注意：CreateRoundRectRgn 的 right/bottom 是排他的，用 Width()/Height()
    CRgn rgn;
    rgn.CreateRoundRectRgn(0, 0, rc.Width(), rc.Height(), r * 2, r * 2);
    SetWindowRgn(rgn, TRUE);
    rgn.Detach();
}

// ------------------------------------------------------------------
void CRoundEdit::OnSize(UINT nType, int cx, int cy)
{
    CEdit::OnSize(nType, cx, cy);
    UpdateRoundRegion();
}

void CRoundEdit::OnSetFocus(CWnd* pOldWnd)
{
    CEdit::OnSetFocus(pOldWnd);
    // 获得焦点时强制重绘，避免边框被局部刷新擦掉
    Invalidate();
}

// ------------------------------------------------------------------
LRESULT CRoundEdit::OnReflectCtlColorEdit(WPARAM wParam, LPARAM /*lParam*/)
{
    CDC* pDC = CDC::FromHandle((HDC)wParam);
    if (pDC != NULL)
    {
        pDC->SetBkColor(m_crBk);
        pDC->SetTextColor(m_crText);
    }
    return (LRESULT)m_brushBk.GetSafeHandle();
}

LRESULT CRoundEdit::OnReflectCtlColorStatic(WPARAM wParam, LPARAM /*lParam*/)
{
    CDC* pDC = CDC::FromHandle((HDC)wParam);
    if (pDC != NULL)
    {
        pDC->SetBkColor(m_crBk);
        pDC->SetTextColor(m_crText);
    }
    return (LRESULT)m_brushBk.GetSafeHandle();
}

// ------------------------------------------------------------------
// 关键改动：
//  1. 手动 BeginPaint/EndPaint，不调用 CEdit::OnPaint()
//  2. 用 WM_PRINTCLIENT 让 Edit 把文字/背景画到局部 DC
//  3. 用 GetDC 画整个边框（不受 update region 限制），保证边框完整
void CRoundEdit::OnPaint()
{
    PAINTSTRUCT ps;
    HDC hdc = ::BeginPaint(m_hWnd, &ps);

    // 让 Edit 自己把文字/背景绘制到局部 DC
    ::SetBkColor(hdc, m_crBk);
    ::SetTextColor(hdc, m_crText);
    ::SendMessage(m_hWnd, WM_PRINTCLIENT, (WPARAM)hdc, PRF_CLIENT);

    // 用整个客户区 DC 叠加边框（关键：避开 update region 裁剪）
    HDC hdcFull = ::GetDC(m_hWnd);
    if (hdcFull != NULL)
    {
        CRect rc;
        GetClientRect(&rc);

        if (m_nBorderWidth > 0 && m_crBorder != CLR_NONE && !rc.IsRectEmpty())
        {
            int r = m_bRound
                      ? min(m_nRadius, min(rc.Width(), rc.Height()) / 2)
                      : 0;

            HPEN hPen = ::CreatePen(PS_SOLID, m_nBorderWidth, m_crBorder);
            HPEN hOldPen = (HPEN)::SelectObject(hdcFull, hPen);
            HBRUSH hOldBrush =
                (HBRUSH)::SelectObject(hdcFull, ::GetStockObject(NULL_BRUSH));

            if (r > 0)
                ::RoundRect(hdcFull, 0, 0, rc.Width(), rc.Height(),
                            r * 2, r * 2);
            else
                ::Rectangle(hdcFull, 0, 0, rc.Width(), rc.Height());

            ::SelectObject(hdcFull, hOldPen);
            ::SelectObject(hdcFull, hOldBrush);
            ::DeleteObject(hPen);
        }

        ::ReleaseDC(m_hWnd, hdcFull);
    }

    ::EndPaint(m_hWnd, &ps);
}
