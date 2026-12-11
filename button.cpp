#include "pch.h"
#include "MyButton.h"
#include <gdiplus.h>
using namespace Gdiplus;
#pragma comment(lib, "Gdiplus.lib")

// 定时器固定 ID（避免和框架其他定时器混淆）
#define TIMER_DELAY  1
#define TIMER_REPEAT 2

BEGIN_MESSAGE_MAP(CMyButton, CButton)
    ON_WM_PAINT()
    ON_WM_ERASEBKGND()
    ON_WM_MOUSEMOVE()
    ON_WM_MOUSELEAVE()
    ON_WM_ENABLE()
    ON_WM_LBUTTONDOWN()
    ON_WM_LBUTTONUP()
    ON_WM_TIMER()
END_MESSAGE_MAP()

// ========== 自绘 ==========

void CMyButton::OnPaint()
{
    CPaintDC dc(this);

    // 双缓冲：先画到内存位图，避免闪烁
    CRect rc;
    GetClientRect(&rc);
    if (rc.IsRectEmpty()) return;

    CDC memDC;
    memDC.CreateCompatibleDC(&dc);
    CBitmap bmp;
    bmp.CreateCompatibleBitmap(&dc, rc.Width(), rc.Height());
    CBitmap* pOldBmp = memDC.SelectObject(&bmp);

    DrawButton(&memDC);

    dc.BitBlt(0, 0, rc.Width(), rc.Height(), &memDC, 0, 0, SRCCOPY);
    memDC.SelectObject(pOldBmp);
}

void CMyButton::DrawButton(CDC* pDC)
{
    CRect rc;
    GetClientRect(&rc);
    if (rc.IsRectEmpty()) return;

    BOOL bDisabled = (GetStyle() & WS_DISABLED) != 0;

    // 按状态选色：禁用灰 / 按下深 / 悬停亮 / 常态标准
    COLORREF cr = bDisabled ? RGB(160, 160, 160)
               : m_bPressed ? m_crPressed
               : m_bHover   ? m_crHover
                            : m_crNormal;

    // 背景：GDI+ 抗锯齿圆角
    Graphics g(pDC->m_hDC);
    g.SetSmoothingMode(SmoothingModeAntiAlias);

    int r = min(m_nRadius, min(rc.Width(), rc.Height()) / 2);  // 防止半径大于按钮
    GraphicsPath path;
    path.AddArc(rc.left,      rc.top,          2 * r, 2 * r, 180, 90);
    path.AddArc(rc.right - 2*r, rc.top,         2 * r, 2 * r, 270, 90);
    path.AddArc(rc.right - 2*r, rc.bottom - 2*r, 2 * r, 2 * r, 0,  90);
    path.AddArc(rc.left,      rc.bottom - 2*r, 2 * r, 2 * r, 90,  90);
    path.CloseFigure();

    SolidBrush br(Color(255, GetRValue(cr), GetGValue(cr), GetBValue(cr)));
    g.FillPath(&br, &path);

    // 文字：GDI 绘制，沿用对话框字体
    CString s;
    GetWindowText(s);
    CFont* pFont = GetFont();
    CFont* pOldFont = pFont ? pDC->SelectObject(pFont) : nullptr;
    pDC->SetBkMode(TRANSPARENT);
    pDC->SetTextColor(bDisabled ? RGB(200, 200, 200) : m_crText);
    pDC->DrawText(s, rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if (pOldFont) pDC->SelectObject(pOldFont);
}

BOOL CMyButton::OnEraseBkgnd(CDC* /*pDC*/)
{
    return TRUE;  // 背景由 OnPaint 全权负责，不擦除，防闪烁
}

void CMyButton::OnMouseMove(UINT nFlags, CPoint point)
{
    CButton::OnMouseMove(nFlags, point);

    if (!m_bHover)
    {
        m_bHover = TRUE;
        TRACKMOUSEEVENT tme = { sizeof(tme), TME_LEAVE, m_hWnd, 0 };
        _TrackMouseEvent(&tme);
        Invalidate(FALSE);
    }
}

void CMyButton::OnMouseLeave()
{
    CButton::OnMouseLeave();
    m_bHover = FALSE;
    Invalidate(FALSE);
}

void CMyButton::OnEnable(BOOL bEnable)
{
    CButton::OnEnable(bEnable);
    Invalidate(FALSE);   // 禁用/启用时重画灰态
}

// ========== 长按逻辑（沿用你原来的结构） ==========

void CMyButton::OnLButtonDown(UINT nFlags, CPoint point)
{
    m_bPressed = TRUE;
    m_bLongPressActive = FALSE;
    m_bSend = FALSE;
    m_nPressTick = GetTickCount64();

    m_nDelayTimerID = SetTimer(TIMER_DELAY, m_nTriggerTime, NULL);
    Invalidate(FALSE);  // 立即显示按下色

    CButton::OnLButtonDown(nFlags, point);  // 链回基类，保留点击通知等默认行为
}

void CMyButton::OnLButtonUp(UINT nFlags, CPoint point)
{
    if (m_nDelayTimerID)  { KillTimer(m_nDelayTimerID);  m_nDelayTimerID = 0; }
    if (m_nRepeatTimerID) { KillTimer(m_nRepeatTimerID); m_nRepeatTimerID = 0; }

    if (m_bLongPressActive)
    {
        // 长按结束：上报按住总时长
        ULONGLONG dwDuration = GetTickCount64() - m_nPressTick;
        GetParent()->PostMessage(WM_BTN_CLICK_DURATION,
                                 (WPARAM)GetDlgCtrlID(), (LPARAM)dwDuration);
    }

    m_bPressed = FALSE;
    m_bLongPressActive = FALSE;
    Invalidate(FALSE);

    CButton::OnLButtonUp(nFlags, point);
}

void CMyButton::OnTimer(UINT_PTR nIDEvent)
{
    if (nIDEvent == TIMER_DELAY)           // 达到长按阈值
    {
        m_nDelayTimerID = 0;
        m_bLongPressActive = TRUE;
        m_nRepeatTimerID = SetTimer(TIMER_REPEAT, m_nRepeatInterval, NULL);
        return;
    }

    if (nIDEvent == TIMER_REPEAT)          // 持续触发
    {
        if (m_bLongPressActive)
        {
            // ↓↓↓ 这里替换成你原来的持续触发逻辑（发送指令/发消息）↓↓↓
            GetParent()->PostMessage(WM_COMMAND,
                MAKEWPARAM(GetDlgCtrlID(), BN_CLICKED), (LPARAM)m_hWnd);
        }
        return;
    }

    CButton::OnTimer(nIDEvent);            // 其他定时器交还基类
}
