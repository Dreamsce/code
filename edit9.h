#pragma once
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")

class CMyEdit : public CEdit
{
    DECLARE_DYNAMIC(CMyEdit)

public:
    CMyEdit();
    virtual ~CMyEdit();

    // ==================== 一键默认风格 ====================
    // 在 OnInitDialog 中调用一次即可完成全部默认配置：
    //   背景白、文字黑、只读灰、边框蓝灰、圆角 8、边框 1px
    void SetDefaultStyle();

    // ==================== 颜色 ====================
    void     SetBkColor(COLORREF clr);          // 背景色
    void     SetTextColor(COLORREF clr);        // 文字色
    void     SetBorderColor(COLORREF clr);      // 边框色
    void     SetReadOnlyBkColor(COLORREF clr);  // 只读背景色
    COLORREF GetBkColor() const        { return m_clrBk; }
    COLORREF GetTextColor() const      { return m_clrText; }
    COLORREF GetBorderColor() const    { return m_clrBorder; }
    COLORREF GetReadOnlyBkColor() const{ return m_clrReadOnlyBk; }

    // ==================== 圆角 ====================
    void SetRadius(int nRadius);                // 圆角半径，0 = 直角
    int  GetRadius() const             { return m_nRadius; }

    // ==================== 边框 ====================
    void SetBorderWidth(int nWidth);
    int  GetBorderWidth() const        { return m_nBorderWidth; }
    void EnableBorder(BOOL bEnable = TRUE);

    // ==================== 应用 / 绘制 ====================
    void Apply();                               // 属性修改后统一刷新（一般无需手动调用）
    void DrawRoundFrame(CDC* pDC);              // 在父窗口 OnPaint 中调用（抗锯齿圆角边框）

protected:
    virtual void PreSubclassWindow();

    afx_msg int    OnCreate(LPCREATESTRUCT lpCreateStruct);
    afx_msg void   OnSize(UINT nType, int cx, int cy);
    afx_msg HBRUSH CtlColor(CDC* pDC, UINT nCtlColor);
    afx_msg void   OnDestroy();
    afx_msg void   OnSetFocus();
    afx_msg void   OnKillFocus();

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
