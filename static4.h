#pragma once

class CMyStatic : public CStatic
{
public:
    CMyStatic();

    // ── 外观接口 ──────────────────────────────
    void SetBackColor(COLORREF cr, BOOL bTransparent = FALSE); // 底框颜色；bTransparent=TRUE 无底框
    void SetTextColor(COLORREF cr);            // 文字颜色
    void SetRadius(float fRadius = 8.0f);     // 圆角半径(px)
    void SetFontSize(float fPt, BOOL bFitHeight = TRUE);  // 字号(磅)，自动适配高度
    void FitToText();                          // 高度自动包住当前文字

protected:
    COLORREF m_crBack;                 // 底框色
    COLORREF m_crText;                // 文字色
    float    m_fRadius;               // 圆角半径
    float    m_fFontPt;               // 字号(磅)
    BOOL     m_bTransparent;          // TRUE=无底框贴对话框
    CFont    m_font;

protected:
    virtual void PreSubclassWindow();

    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg LRESULT OnSetText(WPARAM wParam, LPARAM lParam);  // 双保险，可删

    void DrawParentBackground(CDC* pDC);
    void CreateFont();

    DECLARE_MESSAGE_MAP()
};
