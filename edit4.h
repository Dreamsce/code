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

class CMyEdit : public CEdit
{
    DECLARE_DYNAMIC(CMyEdit)

public:
    CMyEdit();
    virtual ~CMyEdit();

    void SetRadius(float fRadius);       // 圆角半径
    void SetBorder(int nBorder);         // 边框宽度（0 = 不画边框）
    void SetBkColor(COLORREF crBk);      // 背景色
    void SetTextColor(COLORREF crText);  // 文字色
    void SetBorderColor(COLORREF cr);    // 边框色

    // 统一刷新：重算 NC 挖边、圆角区域、文字内边距
    LRESULT OnFrameChanged(WPARAM wParam = 0, LPARAM lParam = 0);

protected:
    virtual void PreSubclassWindow();

    afx_msg int  OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS* lpncsp);
    afx_msg void OnNcPaint();
    afx_msg LRESULT OnReflectCtlColorEdit(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnReflectCtlColorStatic(WPARAM wParam, LPARAM lParam);

    DECLARE_MESSAGE_MAP()

private:
    void InitStyle();
    void UpdateTextPadding();

    float    m_fRadius;
    int      m_nBorder;
    COLORREF m_crBk;
    COLORREF m_crText;
    COLORREF m_crBorder;
    CBrush   m_brushBk;
};
