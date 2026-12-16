#pragma once

// 前向声明，避免头文件里直接包含 gdiplus.h
namespace Gdiplus { class GraphicsPath; }

class CMyEdit : public CEdit
{
    DECLARE_DYNAMIC(CMyEdit)

public:
    CMyEdit();
    virtual ~CMyEdit();

    // ===== 一键默认风格（OnInitDialog 里直接调用） =====
    // 圆角 8px + 浅灰背景 + 灰色 1px 边框 + 深灰文字 + 焦点蓝色边框
    void     SetDefaultStyle();

    // ===== 属性设置 =====
    void     SetCornerRadius(int nRadius);        // 圆角半径(像素)，0 = 直角
    void     SetBkColor(COLORREF crBk);           // 背景色
    void     SetTextColor(COLORREF crText);       // 文字色
    void     SetBorderColor(COLORREF crBorder);   // 边框色
    void     SetBorderWidth(int nWidth);          // 边框宽度，0 = 无边框
    void     SetFocusBorderColor(COLORREF cr);    // 获得焦点时边框色，(COLORREF)-1 = 不启用
    void     SetTextMargin(int nLeft, int nRight);// 文字左右内边距

    int      GetCornerRadius()     const { return m_nRadius; }
    COLORREF GetBkColor()          const { return m_crBk; }
    COLORREF GetTextColor()        const { return m_crText; }
    COLORREF GetBorderColor()      const { return m_crBorder; }
    int      GetBorderWidth()      const { return m_nBorderWidth; }
    COLORREF GetFocusBorderColor() const { return m_crFocusBorder; }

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
    DECLARE_MESSAGE_MAP()

private:
    void     Init();
    void     BuildRoundPath(Gdiplus::GraphicsPath& path, float w, float h, float d) const;
    void     DrawParentBackground(CDC& dc, const CRect& rc);
    HBRUSH   GetBkBrush();
    COLORREF GetCurrentBorderColor() const;

    static LRESULT CALLBACK ParentSubclassProc(HWND hWnd, UINT uMsg, WPARAM wParam,
                                               LPARAM lParam, UINT_PTR uIdSubclass,
                                               DWORD_PTR dwRefData);

private:
    int      m_nRadius;
    int      m_nBorderWidth;
    COLORREF m_crBk;
    COLORREF m_crText;
    COLORREF m_crBorder;
    COLORREF m_crFocusBorder;

    CBrush   m_brushBk;
    COLORREF m_crBrushColor;

    HWND     m_hParent;
    bool     m_bInited;
    bool     m_bHasFocus;
};
