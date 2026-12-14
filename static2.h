#pragma once
#include <gdiplus.h>

class CMyStatic : public CStatic
{
    DECLARE_DYNAMIC(CMyStatic)

public:
    CMyStatic();

    void SetBackColor(COLORREF cr);   // 设底框颜色（自动退出透明模式）
    void SetTransparent();            // 透明模式：无底框，只有文字
    void SetTextColor(COLORREF cr);
    void SetRadius(int r);

protected:
    virtual void PreSubclassWindow();

    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnSize(UINT nType, int cx, int cy);

    BOOL     m_bTransparent = TRUE;              // ★ 默认透明
    COLORREF m_crBack       = RGB(0, 122, 204);  // SetBackColor 后生效
    COLORREF m_crText       = RGB(30, 30, 30);   // 透明底配深色字（白字会看不见）
    int      m_fRadius      = 8;

    Gdiplus::GraphicsPath* BuildRoundPath(const CRect& rc, int radius);
    void DrawParentBackground(CDC* pDC);

    DECLARE_MESSAGE_MAP()
};
