#pragma once

#include <gdiplus.h>

class CMyEdit : public CEdit
{
    DECLARE_DYNAMIC(CMyEdit)

public:
    // 垂直对齐方式
    enum VAlign { VAlignTop = 0, VAlignCenter = 1, VAlignBottom = 2 };

    CMyEdit();
    virtual ~CMyEdit();

    // 一键默认风格
    void     SetDefaultStyle();

    // 外观属性
    void     SetCornerRadius(int nRadius);
    void     SetBkColor(COLORREF crBk);
    void     SetTextColor(COLORREF crText);
    void     SetBorderColor(COLORREF crBorder);
    void     SetBorderWidth(int nWidth);
    void     SetFocusBorderColor(COLORREF cr);
    void     SetTextMargin(int nLeft, int nRight);

    // 垂直对齐（单行生效）
    void     SetVerticalAlign(VAlign va);
    void     SetVerticalMargin(int nTop, int nBottom);

    int      GetCornerRadius()         const { return m_nRadius; }
    COLORREF GetBkColor()              const { return m_clrBack.ToCOLORREF(); }
    COLORREF GetTextColor()            const { return m_crText; }
    COLORREF GetBorderColor()          const { return m_clrBorder.ToCOLORREF(); }
    int      GetBorderWidth()          const { return (int)(m_fBorderWidth + 0.5f); }
    COLORREF GetFocusBorderColor()     const { return m_crFocusBorder; }
    VAlign   GetVerticalAlign()        const { return m_nVAlign; }
    int      GetVerticalTopMargin()    const { return m_nTopMargin; }
    int      GetVerticalBottomMargin() const { return m_nBottomMargin; }

protected:
    virtual void PreSubclassWindow();

    afx_msg int  OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg BOOL OnEraseBkgnd(CDC* pDC);
    afx_msg void OnPaint();
    afx_msg void OnSetFocus(CWnd* pOldWnd);
    afx_msg void OnKillFocus(CWnd* pNewWnd);
    afx_msg void OnEnable(BOOL bEnable);
    afx_msg void OnDestroy();
    afx_msg void OnTimer(UINT_PTR nIDEvent);
    DECLARE_MESSAGE_MAP()

private:
    void     Init();
    void     BuildRoundedPath(Gdiplus::GraphicsPath& path,
                              const CRect& rc, float radius) const;
    void     DrawParentBackground(CDC& dc, const CRect& rc);
    HBRUSH   GetBkBrush();
    Gdiplus::Color GetCurrentBorderColor() const;

    // 计算文字在客户区内的垂直偏移量（单行专用）
    int      CalcVerticalTextOffset(int cy) const;
    // 周期性地把光标 Y 移到正确位置
    void     AdjustCaret();

    static LRESULT CALLBACK ParentSubclassProc(HWND hWnd, UINT uMsg,
                                               WPARAM wParam, LPARAM lParam,
                                               UINT_PTR uIdSubclass,
                                               DWORD_PTR dwRefData);

private:
    int              m_nRadius;
    float            m_fBorderWidth;
    Gdiplus::Color   m_clrBack;
    Gdiplus::Color   m_clrBorder;
    COLORREF         m_crText;
    COLORREF         m_crFocusBorder;

    CBrush           m_brushBk;
    COLORREF         m_crBrushColor;

    HWND             m_hParent;
    bool             m_bInited;
    bool             m_bHasFocus;

    // 垂直对齐相关
    VAlign           m_nVAlign;
    int              m_nTopMargin;
    int              m_nBottomMargin;
};
