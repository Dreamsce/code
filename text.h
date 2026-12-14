#pragma once
#include <gdiplus.h>

#define UM_STATIC_FRAMECHANGED (WM_APP + 102)

class CMyStatic : public CStatic
{
    DECLARE_DYNAMIC(CMyStatic)

public:
    CMyStatic();

    void SetBackColor(COLORREF cr);   // 圆角底框颜色
    void SetTextColor(COLORREF cr);   // 文字颜色
    void SetRadius(int r);            // 圆角半径

protected:
    virtual void PreSubclassWindow();

    afx_msg void OnPaint();
    afx_msg void OnEraseBkgnd(CDC* pDC);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg LRESULT OnFrameChanged(WPARAM wParam, LPARAM lParam);

    COLORREF m_crBack   = RGB(0, 122, 204);   // 底框颜色（可调）
    COLORREF m_crText   = RGB(255, 255, 255); // 文字颜色（可调）
    int      m_fRadius  = 8;

    Gdiplus::GraphicsPath* BuildRoundPath(const CRect& rc, int radius);

    DECLARE_MESSAGE_MAP()
};
