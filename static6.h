#pragma once

#include <afxwin.h>
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")

// CMyStatic：接管 Static 文本控件绘制
// 功能：圆角背景、边框、文字颜色、内边距、对齐方式、禁用态颜色、双缓冲
class CMyStatic : public CStatic
{
    DECLARE_DYNAMIC(CMyStatic)

public:
    CMyStatic();
    virtual ~CMyStatic();

    // ---- 外观配置（设置后自动重绘）----
    // 背景色：传 CLR_INVALID（或 alpha=0 的 Color）表示不画背景
    void SetBackgroundColor(COLORREF cr);
    void SetBackgroundColor(Gdiplus::Color clr);

    // 边框：clr alpha=0 或 fWidth<=0 表示无边框
    void SetBorder(COLORREF cr, float fWidth = 1.0f);
    void SetBorder(Gdiplus::Color clr, float fWidth = 1.0f);

    // 圆角半径，0 = 直角
    void SetCornerRadius(int nRadius);

    // 文字颜色
    void SetTextColor(COLORREF cr);
    void SetTextColor(Gdiplus::Color clr);

    // 禁用态文字颜色（默认系统灰）
    void SetDisabledTextColor(COLORREF cr);

    // 文字/内容相对控件边的内边距
    void SetTextPadding(int nLeft, int nTop, int nRight, int nBottom);

    // 对齐：DT_LEFT/DT_CENTER/DT_RIGHT | DT_TOP/DT_VCENTER/DT_BOTTOM
    // 传 0 = 跟随控件样式（SS_LEFT/SS_CENTER/SS_RIGHT/SS_CENTERIMAGE 等）
    void SetTextAlignment(UINT nFormat);

protected:
    afx_msg void    OnPaint();
    afx_msg BOOL    OnEraseBkgnd(CDC* pDC);
    afx_msg void    OnEnable(BOOL bEnable);
    afx_msg LRESULT OnSetText(WPARAM wParam, LPARAM lParam);
    DECLARE_MESSAGE_MAP()

private:
    void DrawParentBackground(CDC& dc, const CRect& rc);
    void BuildRoundedPath(Gdiplus::GraphicsPath& path, const CRect& rc, int nRadius) const;
    UINT GetFormatFromStyle() const;
    void DrawMyText(CDC& dc, const CRect& rcClient);

    Gdiplus::Color m_clrBack;        // 默认透明
    Gdiplus::Color m_clrBorder;      // 默认透明
    Gdiplus::Color m_clrText;        // 默认黑色
    COLORREF       m_clrTextDisabled;
    float          m_fBorderWidth;
    int            m_nRadius;
    int            m_nPadding[4];     // left, top, right, bottom
    UINT           m_nTextFormat;     // 0 = 跟随样式
};
