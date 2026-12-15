#pragma once

// 兼容部分 MFC 版本未定义 OCM_* 宏的情况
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

    // ---------- 圆角 ----------
    void SetCornerRadius(int nRadius);          // 像素，0 表示不圆角
    int  GetCornerRadius() const { return m_nRadius; }

    void EnableRound(bool bEnable = true);
    bool IsRoundEnabled() const { return m_bRound; }

    // ---------- 颜色 ----------
    void SetBkColor(COLORREF crBk);
    COLORREF GetBkColor() const { return m_crBk; }

    void SetTextColor(COLORREF crText);
    COLORREF GetTextColor() const { return m_crText; }

    void SetBorderColor(COLORREF crBorder);
    COLORREF GetBorderColor() const { return m_crBorder; }

    void SetBorderWidth(int nWidth);            // 0 表示不绘制边框
    int  GetBorderWidth() const { return m_nBorderWidth; }

    // 刷新外观（大小变化、属性变化后可调用）
    void Refresh();

protected:
    virtual void PreSubclassWindow();

    afx_msg void    OnSize(UINT nType, int cx, int cy);
    afx_msg LRESULT OnReflectCtlColorEdit(WPARAM wParam, LPARAM lParam);
    afx_msg LRESULT OnReflectCtlColorStatic(WPARAM wParam, LPARAM lParam);
    afx_msg void    OnPaint();
    DECLARE_MESSAGE_MAP()

private:
    void UpdateRoundRegion();

    int      m_nRadius;      // 圆角半径
    COLORREF m_crBk;         // 背景色
    COLORREF m_crText;       // 文字色
    COLORREF m_crBorder;     // 边框色
    int      m_nBorderWidth; // 边框宽度
    bool     m_bRound;       // 是否圆角
    CBrush   m_brushBk;      // 背景画刷
};
