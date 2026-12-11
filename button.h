#pragma once
#include <afxwin.h>

// 长按结束上报持续时长的消息（WM_APP 区段，避开 BM_* 冲突）
#define WM_BTN_CLICK_DURATION (WM_APP + 100)

class CMyButton : public CButton
{
public:
    CMyButton() = default;
    virtual ~CMyButton() = default;

    // ---------- 外观配置 ----------
    void SetColorNormal (COLORREF cr) { m_crNormal  = cr; Invalidate(); }
    void SetColorHover  (COLORREF cr) { m_crHover   = cr; Invalidate(); }
    void SetColorPressed(COLORREF cr) { m_crPressed = cr; Invalidate(); }
    void SetTextColor   (COLORREF cr) { m_crText    = cr; Invalidate(); }
    void SetCornerRadius(int r)       { m_nRadius   = r; Invalidate(); }

    // ---------- 长按配置 ----------
    void SetTriggerTime(UINT nMs)     { m_nTriggerTime = nMs; }  // 长按判定阈值
    void SetRepeatInterval(UINT nMs)  { m_nRepeatInterval = nMs; } // 触发后重复间隔

protected:
    // 自绘
    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnMouseMove(UINT nFlags, CPoint point);
    afx_msg void OnMouseLeave();
    afx_msg void OnEnable(BOOL bEnable);

    // 长按逻辑（你原来的结构）
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnLButtonUp(UINT nFlags, CPoint point);
    afx_msg void OnTimer(UINT_PTR nIDEvent);

    void DrawButton(CDC* pDC);

protected:
    // ---- 长按状态（沿用你原来的命名）----
    UINT_PTR  m_nDelayTimerID  = 0;
    UINT_PTR  m_nRepeatTimerID = 0;
    ULONGLONG m_nPressTick     = 0;
    BOOL      m_bPressed       = FALSE;
    BOOL      m_bLongPressActive = FALSE;
    BOOL      m_bSend          = FALSE;
    UINT      m_nTriggerTime   = 5000;   // 5 秒判定长按，按你原值改
    UINT      m_nRepeatInterval = 100;   // 触发后每 100ms 重复一次

    // ---- 外观状态 ----
    BOOL m_bHover = FALSE;

    // ---- 颜色 ----
    COLORREF m_crNormal  = RGB(0, 120, 215);
    COLORREF m_crHover   = RGB(30, 140, 230);
    COLORREF m_crPressed = RGB(0, 90, 158);
    COLORREF m_crText    = RGB(255, 255, 255);
    int      m_nRadius   = 12;

    DECLARE_MESSAGE_MAP()
};
