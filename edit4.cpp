#include "pch.h"
#include "CMyEdit.h"

IMPLEMENT_DYNAMIC(CMyEdit, CEdit)

BEGIN_MESSAGE_MAP(CMyEdit, CEdit)
    ON_WM_CREATE()
    ON_WM_SIZE()
    ON_WM_NCCALCSIZE()
    ON_WM_NCPAINT()
    ON_MESSAGE(OCM_CTLCOLOREDIT,   &CMyEdit::OnReflectCtlColorEdit)
    ON_MESSAGE(OCM_CTLCOLORSTATIC, &CMyEdit::OnReflectCtlColorStatic)
END_MESSAGE_MAP()

CMyEdit::CMyEdit()
    : m_fRadius(8.0f)
    , m_nBorder(1)
    , m_crBk(RGB(255, 255, 255))
    , m_crText(RGB(0, 0, 0))
    , m_crBorder(RGB(180, 180, 180))
{
    m_brushBk.CreateSolidBrush(m_crBk);
}

CMyEdit::~CMyEdit()
{
}

// ==================================================================
// 初始化：去掉系统边框，避免默认 NC 重绘干扰
// ==================================================================
void CMyEdit::InitStyle()
{
    ModifyStyle(WS_BORDER, 0);
    ModifyStyleEx(WS_EX_CLIENTEDGE, 0);
}

void CMyEdit::PreSubclassWindow()
{
    CEdit::PreSubclassWindow();
    InitStyle();
    OnFrameChanged();
}

int CMyEdit::OnCreate(LPCREATESTRUCT lpCreateStruct)
{
    if (CEdit::OnCreate(lpCreateStruct) == -1)
        return -1;

    InitStyle();
    OnFrameChanged();
    return 0;
}

// ==================================================================
// 属性设置
// ==================================================================
void CMyEdit::SetRadius(float fRadius)
{
    m_fRadius = max(0.0f, fRadius);
    OnFrameChanged();
}

void CMyEdit::SetBorder(int nBorder)
{
    m_nBorder = max(0, nBorder);
    OnFrameChanged();
}

void CMyEdit::SetBkColor(COLORREF crBk)
{
    if (m_crBk == crBk) return;
    m_crBk = crBk;

    CBrush newBrush;
    newBrush.CreateSolidBrush(m_crBk);
    m_brushBk.DeleteObject();
    m_brushBk.Attach(newBrush.Detach());

    RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE | RDW_ERASE);
}

void CMyEdit::SetTextColor(COLORREF crText)
{
    m_crText = crText;
    Invalidate();
}

void CMyEdit::SetBorderColor(COLORREF cr)
{
    m_crBorder = cr;
    RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE);
}

// ==================================================================
// 统一刷新（对应截图里的 OnFrameChanged）
// ==================================================================
LRESULT CMyEdit::OnFrameChanged(WPARAM, LPARAM)
{
    if (!m_hWnd)
        return 0;

    // 1) 挖边：强制触发 WM_NCCALCSIZE
    SetWindowPos(NULL, 0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);

    // 2) 真圆角：把整个窗口（含 NC 带和客户区）裁成圆角矩形
    CRect rc;
    GetWindowRect(&rc);
    int w = rc.Width();
    int h = rc.Height();

    if (m_fRadius > 0.0f && w > 0 && h > 0)
    {
        int r = (int)m_fRadius;
        r = min(r, min(w, h) / 2);

        CRgn rgn;
        rgn.CreateRoundRectRgn(0, 0, w + 1, h + 1, r * 2, r * 2);
        SetWindowRgn((HRGN)rgn.m_hObject, TRUE);
        rgn.Detach(); // 所有权交给系统，防止析构把系统区域删掉
    }
    else
    {
        SetWindowRgn(NULL, TRUE);
    }

    // 3) 文字左右边距避让圆角
    int nPad = (int)(m_fRadius * 0.4f) + 2;
    SendMessage(EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN,
                MAKELPARAM(nPad, nPad));

    // 4) 解决多行 Edit 文字贴顶/偏上
    UpdateTextPadding();

    // 5) 重画 NC 边框和客户区
    RedrawWindow(NULL, NULL,
        RDW_FRAME | RDW_INVALIDATE | RDW_ERASE | RDW_ALLCHILDREN);

    return 0;
}

// ==================================================================
// 客户区挖边：四周缩进 m_nBorder，露出 NC 带给 OnNcPaint 画边框
// ==================================================================
void CMyEdit::OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS* lpncsp)
{
    RECT* prc = bCalcValidRects ? &lpncsp->rgrc[0] : (RECT*)lpncsp;
    CEdit::OnNcCalcSize(bCalcValidRects, lpncsp);

    ::InflateRect(prc, -m_nBorder, -m_nBorder);
}

void CMyEdit::OnSize(UINT nType, int cx, int cy)
{
    CEdit::OnSize(nType, cx, cy);
    OnFrameChanged();
}

// ==================================================================
// 画环：在 NC 区铺底色并画圆角边框
// 不调用 CEdit::OnNcPaint()，避免系统默认 NC 绘制覆盖
// ==================================================================
void CMyEdit::OnNcPaint()
{
    CWindowDC dc(this);

    CRect rcWin;
    GetWindowRect(&rcWin);
    rcWin.OffsetRect(-rcWin.left, -rcWin.top); // 转为窗口坐标 (0,0,W,H)

    // NC 区先铺背景色
    dc.FillSolidRect(&rcWin, m_crBk);

    if (m_nBorder <= 0)
        return;

    // 路径向内缩 m_nBorder/2，笔宽 m_nBorder，刚好覆盖四周 NC 带
    int b = m_nBorder;
    int inset = b / 2;
    int r = max(0, (int)m_fRadius - inset);

    CPen pen(PS_SOLID, b, m_crBorder);
    CPen* pOldPen = dc.SelectObject(&pen);
    CBrush* pOldBrush = (CBrush*)dc.SelectStockObject(NULL_BRUSH);

    dc.RoundRect(inset, inset,
                 rcWin.Width() - inset,
                 rcWin.Height() - inset,
                 r * 2, r * 2);

    dc.SelectObject(pOldPen);
    dc.SelectObject(pOldBrush);
}

// ==================================================================
// 多行文字垂直内边距：把文本矩形往下压
// 单行 Edit 本身会在客户区内垂直居中，不需要 EM_SETRECTNP
// ==================================================================
void CMyEdit::UpdateTextPadding()
{
    if ((GetStyle() & ES_MULTILINE) == 0)
        return;

    CRect rc;
    GetClientRect(&rc);
    if (rc.IsRectEmpty())
        return;

    int vPad = max(2, m_nBorder + 2);
    if (rc.Height() > vPad * 2 + 10)
        rc.DeflateRect(0, vPad, 0, vPad);

    SendMessage(EM_SETRECTNP, 0, (LPARAM)&rc);
}

// ==================================================================
// 颜色反射
// ==================================================================
LRESULT CMyEdit::OnReflectCtlColorEdit(WPARAM wParam, LPARAM)
{
    CDC* pDC = CDC::FromHandle((HDC)wParam);
    if (pDC)
    {
        pDC->SetBkColor(m_crBk);
        pDC->SetTextColor(m_crText);
    }
    return (LRESULT)m_brushBk.GetSafeHandle();
}

LRESULT CMyEdit::OnReflectCtlColorStatic(WPARAM wParam, LPARAM)
{
    CDC* pDC = CDC::FromHandle((HDC)wParam);
    if (pDC)
    {
        pDC->SetBkColor(m_crBk);
        pDC->SetTextColor(m_crText);
    }
    return (LRESULT)m_brushBk.GetSafeHandle();
}
