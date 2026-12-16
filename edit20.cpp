#include "pch.h"          // 或 "stdafx.h"
#include "MyEdit.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

IMPLEMENT_DYNAMIC(CMyEdit, CEdit)

// ---- 默认值 ----------------------------------------------------------
CMyEdit::CMyEdit()
    : m_nRadius(8)
    , m_nBorderWidth(1)
    , m_crBk(RGB(255, 255, 255))
    , m_crText(RGB(0, 0, 0))
    , m_crBorder(RGB(190, 190, 190))
    , m_crBrushColor((COLORREF)-1)
    , m_hParent(NULL)
    , m_bInited(false)
{
}

CMyEdit::~CMyEdit()
{
    if (m_hParent && ::IsWindow(m_hParent))
        RemoveWindowSubclass(m_hParent, ParentSubclassProc, (UINT_PTR)this);
}

BEGIN_MESSAGE_MAP(CMyEdit, CEdit)
    ON_WM_CREATE()
    ON_WM_SIZE()
    ON_WM_NCCALCSIZE()
    ON_WM_NCPAINT()
    ON_WM_DESTROY()
END_MESSAGE_MAP()

// ---- 一键默认风格 ----------------------------------------------------
// 在 OnInitDialog 中调用一次即可：
//   m_edit.SetDefaultStyle();
void CMyEdit::SetDefaultStyle()
{
    SetCornerRadius(8);                    // 8px 圆角
    SetBkColor(RGB(245, 247, 250));        // 浅灰背景
    SetTextColor(RGB(30, 30, 30));         // 深灰文字
    SetBorderColor(RGB(200, 200, 200));    // 灰色边框
    SetBorderWidth(1);                     // 1px 边框
    SetTextMargin(8, 8);                   // 文字左右留白
}

// ---- 初始化 ----------------------------------------------------------
void CMyEdit::PreSubclassWindow()
{
    CEdit::PreSubclassWindow();
    Init();                       // 对话框 DDX_Control / SubclassDlgItem 走这里
}

int CMyEdit::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CEdit::OnCreate(lpCreateStruct) == -1)
        return -1;
    Init();                       // 动态 Create 走这里
    return 0;
}

void CMyEdit::Init()
{
    if (m_bInited) return;
    m_bInited = true;

    // 移除系统边框，边框改由我们自己绘制
    ModifyStyle(WS_BORDER, 0);
    ModifyStyleEx(WS_EX_CLIENTEDGE | WS_EX_STATICEDGE, 0);

    // 子类化父窗口，拦截 WM_CTLCOLOREDIT
    CWnd* pParent = GetParent();
    if (pParent && pParent->GetSafeHwnd() != m_hParent)
    {
        m_hParent = pParent->GetSafeHwnd();
        SetWindowSubclass(m_hParent, ParentSubclassProc,
                          (UINT_PTR)this, (DWORD_PTR)this);
    }

    UpdateRgn();
}

// ---- 圆角区域 --------------------------------------------------------
void CMyEdit::UpdateRgn()
{
    if (!::IsWindow(m_hWnd)) return;

    CRect rc;
    GetWindowRect(&rc);
    int w = rc.Width();
    int h = rc.Height();
    if (w <= 0 || h <= 0) return;

    int r = m_nRadius;
    if (r > w / 2) r = w / 2;
    if (r > h / 2) r = h / 2;

    HRGN hRgn = (r > 0)
        ? ::CreateRoundRectRgn(0, 0, w + 1, h + 1, r * 2, r * 2)
        : ::CreateRectRgn(0, 0, w, h);

    SetWindowRgn(hRgn, TRUE);    // 系统接管 hRgn，无需 DeleteObject
}

void CMyEdit::OnSize(UINT nType, int cx, int cy)
{
    CEdit::OnSize(nType, cx, cy);
    UpdateRgn();
}

// ---- 边框：扩大非客户区 ---------------------------------------------
void CMyEdit::OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS* lpncsp)
{
    CEdit::OnNcCalcSize(bCalcValidRects, lpncsp);

    if (m_nBorderWidth > 0)
    {
        lpncsp->rgrc[0].left   += m_nBorderWidth;
        lpncsp->rgrc[0].top    += m_nBorderWidth;
        lpncsp->rgrc[0].right  -= m_nBorderWidth;
        lpncsp->rgrc[0].bottom -= m_nBorderWidth;
    }
}

// ---- 边框：绘制非客户区 ---------------------------------------------
void CMyEdit::OnNcPaint()
{
    if (m_nBorderWidth <= 0)
        return;

    CWindowDC dc(this);          // 原点 = 窗口左上角
    CRect rcWin;
    GetWindowRect(&rcWin);
    int w = rcWin.Width();
    int h = rcWin.Height();

    CRect rcClient;
    GetClientRect(&rcClient);
    CPoint ptClient(0, 0);
    ClientToScreen(&ptClient);
    int cLeft = ptClient.x - rcWin.left;
    int cTop  = ptClient.y - rcWin.top;

    // 非客户区 = 窗口矩形 - 客户区矩形
    CRgn rgnWin, rgnClient;
    rgnWin.CreateRectRgn(0, 0, w, h);
    rgnClient.CreateRectRgn(cLeft, cTop,
                            cLeft + rcClient.Width(),
                            cTop  + rcClient.Height());
    rgnWin.CombineRgn(&rgnWin, &rgnClient, RGN_DIFF);

    dc.SelectClipRgn(&rgnWin);
    CBrush br(m_crBorder);
    dc.FillRgn(&rgnWin, &br);
    dc.SelectClipRgn(NULL);
}

void CMyEdit::OnDestroy()
{
    if (m_hParent && ::IsWindow(m_hParent))
    {
        RemoveWindowSubclass(m_hParent, ParentSubclassProc, (UINT_PTR)this);
        m_hParent = NULL;
    }
    CEdit::OnDestroy();
}

// ---- 父窗口子类化：拦截 WM_CTLCOLOREDIT -----------------------------
LRESULT CALLBACK CMyEdit::ParentSubclassProc(HWND hWnd, UINT uMsg,
                                             WPARAM wParam, LPARAM lParam,
                                             UINT_PTR /*uIdSubclass*/,
                                             DWORD_PTR dwRefData)
{
    CMyEdit* pThis = reinterpret_cast<CMyEdit*>(dwRefData);

    if (pThis && ::IsWindow(pThis->m_hWnd))
    {
        if ((uMsg == WM_CTLCOLOREDIT || uMsg == WM_CTLCOLORSTATIC)
            && (HWND)lParam == pThis->m_hWnd)
        {
            CDC* pDC = CDC::FromHandle((HDC)wParam);
            if (pDC)
            {
                pDC->SetBkColor(pThis->m_crBk);
                pDC->SetTextColor(pThis->m_crText);
            }
            return (LRESULT)pThis->GetBkBrush();
        }
    }

    return DefSubclassProc(hWnd, uMsg, wParam, lParam);
}

HBRUSH CMyEdit::GetBkBrush()
{
    if (m_brushBk.GetSafeHandle() == NULL || m_crBrushColor != m_crBk)
    {
        if (m_brushBk.GetSafeHandle())
            m_brushBk.DeleteObject();
        m_brushBk.CreateSolidBrush(m_crBk);
        m_crBrushColor = m_crBk;
    }
    return (HBRUSH)m_brushBk.GetSafeHandle();
}

// ---- 属性接口 --------------------------------------------------------
void CMyEdit::SetCornerRadius(int nRadius)
{
    if (nRadius < 0) nRadius = 0;
    if (m_nRadius == nRadius) return;
    m_nRadius = nRadius;
    UpdateRgn();
    Invalidate();
}

void CMyEdit::SetBkColor(COLORREF crBk)
{
    if (m_crBk == crBk) return;
    m_crBk = crBk;
    Invalidate();
}

void CMyEdit::SetTextColor(COLORREF crText)
{
    if (m_crText == crText) return;
    m_crText = crText;
    Invalidate();
}

void CMyEdit::SetBorderColor(COLORREF crBorder)
{
    if (m_crBorder == crBorder) return;
    m_crBorder = crBorder;
    RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE | RDW_UPDATENOW);
}

void CMyEdit::SetBorderWidth(int nWidth)
{
    if (nWidth < 0) nWidth = 0;
    if (m_nBorderWidth == nWidth) return;
    m_nBorderWidth = nWidth;
    // 触发 WM_NCCALCSIZE 重新计算客户区
    SetWindowPos(NULL, 0, 0, 0, 0,
                 SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);
    RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE | RDW_UPDATENOW);
}

void CMyEdit::SetTextMargin(int nLeft, int nRight)
{
    SendMessage(EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN,
                MAKELONG(nLeft, nRight));
}
