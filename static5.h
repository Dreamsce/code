#pragma once

class CMyStatic : public CStatic
{
public:
    CMyStatic();

    // ── 外观接口 ─────────────────────────────
    void SetBackColor(COLORREF cr, BOOL bTransparent = FALSE); // 底框色；TRUE=无底框贴对话框
    void SetTextColor(COLORREF cr);              // 文字色
    void SetRadius(float fRadius = 8.0f);        // 圆角半径(px)
    void SetFontSize(float fPt, BOOL bFitHeight = TRUE);   // 字号(磅)，自动适配高度
    void SetBorder(COLORREF cr, float fWidth = 1.0f);      // 描边（同按钮 DrawPath 那套）
    void ClearBorder();                          // 去掉描边
    void FitToText();                            // 高度自动包住文字

protected:
    COLORREF m_crBack;
    COLORREF m_crText;
    COLORREF m_crBorder;
    float    m_fBorderW;
    BOOL     m_bBorder;
    float    m_fRadius;
    float    m_fFontPt;
    BOOL     m_bTransparent;
    CFont    m_font;

protected:
    virtual void PreSubclassWindow();

    afx_msg void OnPaint();
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg LRESULT OnSetText(WPARAM wParam, LPARAM lParam);   // 双保险，可删

    void DrawParentBackground(CDC* pDC);
    void CreateFont();

    DECLARE_MESSAGE_MAP()
};
