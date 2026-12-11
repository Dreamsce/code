#pragma once
#include <gdiplus.h>

#define UM_FRAMECHANGED  (WM_APP + 100)   // 自定义消息：钩子装好后触发非客户区重算

class CMyRichEdit : public CRichEditCtrl
{
    DECLARE_DYNAMIC(CMyRichEdit)

public:
    CMyRichEdit();

    void SetAroundColor(COLORREF cr);   // 环外围(NC带)颜色 = 对话框底色
    void SetRadius(int nRadius);        // 圆角半径

protected:
    virtual void PreSubclassWindow();

    // —— 可调参数 ——
    int      m_nBorder  = 4;                   // NC 边带宽度
    int      m_fRadius  = 8;                   // 圆角半径（别超过 m_nBorder×3.4，保护文字角部）
    COLORREF m_crIdle   = RGB(160, 160, 160);  // 失焦环色
    COLORREF m_crActive = RGB(0, 122, 204);    // 聚焦环色
    COLORREF m_crAround = RGB(240, 240, 240);  // NC带底色

    BOOL     m_bFocused = FALSE;

    // —— 消息处理 ——
    afx_msg void OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS* lpncsp);
    afx_msg void OnNcPaint();
    afx_msg void OnSetFocus(CWnd* pOldWnd);
    afx_msg void OnKillFocus(CWnd* pNewWnd);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg LRESULT OnFrameChanged(WPARAM wParam, LPARAM lParam);

    // —— 辅助 ——
    Gdiplus::GraphicsPath* BuildRoundPath(const CRect& rc, int radius);

    DECLARE_MESSAGE_MAP()
};
