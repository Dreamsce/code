#pragma once
#include <afxcmn.h>          // CRichEditCtrl
#include <gdiplus.h>
using namespace Gdiplus;

class CMyRichEdit : public CRichEditCtrl
{
    DECLARE_DYNAMIC(CMyRichEdit)

public:
    // 外观参数
    int      m_nBorder  = 4;                 // 环距文字的边距
    REAL     m_fRadius  = 6.0f;             // 圆角半径
    COLORREF m_crIdle   = RGB(120,120,120); // 常态环
    COLORREF m_crFocus  = RGB(0,120,215);    // 聚焦环

protected:
    afx_msg void PreSubclassWindow();
    afx_msg BOOL OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS* lpncsp);
    afx_msg void OnNcPaint();
    afx_msg void OnSetFocus(CWnd* pOldWnd);
    afx_msg void OnKillFocus(CWnd* pNewWnd);
    void RedrawFrame();

    DECLARE_MESSAGE_MAP()
};
