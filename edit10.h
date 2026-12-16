#pragma once
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")

class CMyEdit : public CEdit
{
    DECLARE_DYNAMIC(CMyEdit)

public:
    CMyEdit();
    virtual ~CMyEdit();

    // ============ 一键默认风格 ============
    void SetDefaultStyle();

    // ============ 颜色 ============
    void     SetBkColor(COLORREF clr);
    void     SetTextColor(COLORREF clr);
    void     SetBorderColor(COLORREF clr);
    void     SetReadOnlyBkColor(COLORREF clr);
    COLORREF GetBkColor() const        { return m_clrBk; }
    COLORREF GetTextColor() const      { return m_clrText; }
    COLORREF GetBorderColor() const    { return m_clrBorder; }
    COLORREF GetReadOnlyBkColor() const{ return m_clrReadOnlyBk; }

    // ============ 圆角 ============
    void SetRadius(int nRadius);
    int  GetRadius() const             { return m_nRadius; }

    // ============ 边框 ============
    void SetBorderWidth(int nWidth);
    int  GetBorderWidth() const        { return m_nBorderWidth; }
    void EnableBorder(BOOL bEnable = TRUE);

    // ============ 应用 / 绘制 ============
    void Apply();
    void DrawRoundFrame(CDC* pDC);

protected:
    virtual void PreSubclassWindow();

    afx_msg int    OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void   OnSize(UINT nType, int cx, int cy);
    afx_msg HBRUSH CtlColor(CDC* pDC, UINT nCtlColor);
    afx_msg void   OnDestroy();

    // ★★★ 修正：必须带参数 ★★★
    afx_msg void   OnSetFocus(CWnd* pOldWnd);
    afx_msg void   OnKillFocus(CWnd* pNewWnd);

    DECLARE_MESSAGE_MAP()

private:
    COLORREF m_clrBk;
    COLORREF m_clrText;
    COLORREF m_clrBorder;
    COLORREF m_clrReadOnlyBk;
    int      m_nRadius;
    int      m_nBorderWidth;
    BOOL     m_bBorder;

    CBrush   m_brBk;
    CBrush   m_brReadOnlyBk;

    void RebuildBrushes();
    void RebuildRegion();
    void RedrawParent();
};
