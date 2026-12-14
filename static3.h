#pragma once
#include <gdiplus.h>

class CMyStatic : public CStatic
{
    DECLARE_DYNAMIC(CMyStatic)

public:
    CMyStatic();

    // —— 颜色 / 形状 ——
    void SetBackColor(COLORREF cr);   // 设圆角底框颜色（自动退出透明模式）
    void SetTransparent();            // 透明模式：无底框，只有文字
    void SetTextColor(COLORREF cr);   // 文字颜色
    void SetRadius(int r);            // 圆角半径（默认 8）

    // —— 字体 ——
    void SetFontSize(int nPointSize, BOOL bBold = FALSE);
    void SetFontFace(LPCTSTR lpszFace, int nPointSize, BOOL bBold = FALSE);

protected:
    virtual void PreSubclassWindow();

    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnSize(UINT nType, int cx, int cy);

    BOOL     m_bTransparent = TRUE;              // ★ 默认透明（无底框）
    COLORREF m_crBack       = RGB(0, 122, 204);  // SetBackColor 后生效
    COLORREF m_crText       = RGB(30, 30, 30);   // 透明底配深色字
    int      m_fRadius      = 8;
    CFont    m_font;                             // 内部持有字体对象

    Gdiplus::GraphicsPath* BuildRoundPath(const CRect& rc, int radius);
    void DrawParentBackground(CDC* pDC);

    DECLARE_MESSAGE_MAP()
};
