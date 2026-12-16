#pragma once

#include <gdiplus.h>

class CMyEdit : public CEdit
{
    DECLARE_DYNAMIC(CMyEdit)

public:
    CMyEdit();
    virtual ~CMyEdit();

    // ===== 一键默认风格 =====
    void     SetDefaultStyle();

    // ===== 属性设置 =====
    void     SetCornerRadius(int nRadius);        // 圆角半径(像素)，0 = 直角
    void     SetBkColor(COLORREF crBk);           // 背景色
    void     SetTextColor(COLORREF crText);       // 文字色
    void     SetBorderColor(COLORREF crBorder);   // 边框色
    void     SetBorderWidth(int nWidth);          // 边框宽度，0 = 无边框
    void     SetFocusBorderColor(COLORREF cr);    // 焦点边框色，(COLORREF)-1 = 不启用
    void     SetTextMargin(int nLeft, int nRight);// 文字左右内边距

    int      GetCornerRadius()     const { return m_nRadius; }
    COLORREF GetBkColor()          const { return m_crBk; }
    COLORREF GetTextColor()        const { return m_crText; }
    COLORREF GetBorderColor()      const { return m_crBorder; }
    int      GetBorderWidth()      const { return (int)(m_fBorderWidth + 0.5f); }
    COLORREF GetFocusBorderColor() const { return m_crFocusBorder; }

protected:
    virtual void PreSubclassWindow();
    virtual void PostNcDestroy();

    afx_msg int  OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void OnSize(UINT nType, int cx, int cy);
    afx_msg void OnDestroy();
    DECLARE_MESSAGE_MAP()

private:
    void     Init();
    void     DrawControl(HDC hdcTarget);
    void     BuildRoundedPath(Gdiplus::GraphicsPath& path,
                              const Gdiplus::RectF& rc, float radius) const;
    void     DrawParentBackground(CDC& dc, const CRect& rc);
    COLORREF GetCurrentBorderColor() const;

    static LRESULT CALLBACK SelfSubclassProc(HWND hWnd, UINT uMsg,
                                             WPARAM wParam, LPARAM lParam,
                                             UINT_PTR uIdSubclass,
                                             DWORD_PTR dwRefData);

    static LRESULT CALLBACK ParentSubclassProc(HWND hWnd, UINT uMsg,
                                               WPARAM wParam, LPARAM lParam,
                                               UINT_PTR uIdSubclass,
                                               DWORD_PTR dwRefData);

private:
    int      m_nRadius;
    float    m_fBorderWidth;
    COLORREF m_crBk;
    COLORREF m_crText;
    COLORREF m_crBorder;
    COLORREF m_crFocusBorder;

    HWND     m_hParent;
    bool     m_bInited;
    bool     m_bHasFocus;
};
