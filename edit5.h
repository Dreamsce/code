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

    void SetRadius(float fRadius);
    void SetBorder(int nBorder);
    void SetBkColor(COLORREF crBk);
    void SetTextColor(COLORREF crText);
    void SetBorderColor(COLORREF crBorder);

    void Refresh();   // 外部初始化完后调用一次

protected:
    virtual void PreSubclassWindow();

    afx_msg int  OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS* lpncsp);
    afx_msg void OnNcPaint();
    afx_msg void OnPaint();
    afx_msg void OnSetFocus(CWnd* pOldWnd);
    afx_msg LRESULT OnReflectCtlColorEdit(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnReflectCtlColorStatic(WPARAM wParam, LPARAM lParam);

    DECLARE_MESSAGE_MAP()

private:
    void InitStyle();
    void UpdateRegion();
    void DrawBorder(HDC hdc, bool bWholeWindow);

    float    m_fRadius;
    int      m_nBorder;
    COLORREF m_crBk;
    COLORREF m_crText;
    COLORREF m_crBorder;
    CBrush   m_brushBk;
};
