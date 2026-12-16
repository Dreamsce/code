#pragma once

#ifndef OCM__BASE
#define OCM__BASE (WM_USER + 0x1c00)
#endif
#ifndef OCM_CTLCOLOREDIT
#define OCM_CTLCOLOREDIT (OCM__BASE + WM_CTLCOLOREDIT)
#endif
#ifndef OCM_CTLCOLORSTATIC
#define OCM_CTLCOLORSTATIC (OCM__BASE + WM_CTLCOLORSTATIC)
#endif

class CRoundEdit : public CEdit
{
    DECLARE_DYNAMIC(CRoundEdit)

public:
    CRoundEdit();
    virtual ~CRoundEdit();

    // 圆角
    void SetCornerRadius(int nRadius);
    int  GetCornerRadius() const { return m_nRadius; }
    void EnableRound(bool bEnable = true);
    bool IsRoundEnabled() const { return m_bRound; }

    // 颜色
    void SetBkColor(COLORREF crBk);
    COLORREF GetBkColor() const { return m_crBk; }
    void SetTextColor(COLORREF crText);
    COLORREF GetTextColor() const { return m_crText; }
    void SetBorderColor(COLORREF crBorder);
    COLORREF GetBorderColor() const { return m_crBorder; }
    void SetBorderWidth(int nWidth);
    int  GetBorderWidth() const { return m_nBorderWidth; }

    // 文本内边距（修复文字偏上）
    void SetTextPadding(int nLeft, int nTop, int nRight, int nBottom);

    void Refresh();

protected:
    virtual void PreSubclassWindow();

    afx_msg void    OnSize(UINT nType, int cx, int cy);
    afx_msg void    OnSetFocus(CWnd* pOldWnd);
    afx_msg LRESULT OnReflectCtlColorEdit(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnReflectCtlColorStatic(WPARAM wParam, LPARAM lParam);
    afx_msg void    OnPaint();
    DECLARE_MESSAGE_MAP()

private:
    void UpdateRoundRegion();

    int      m_nRadius;
    COLORREF m_crBk;
    COLORREF m_crText;
    COLORREF m_crBorder;
    int      m_nBorderWidth;
    bool     m_bRound;
    CBrush   m_brushBk;
};
