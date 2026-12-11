#include "pch.h"
#include "CMyRichEdit.h"

IMPLEMENT_DYNAMIC(CMyRichEdit, CRichEditCtrl)

CMyRichEdit::CMyRichEdit()
{
}

BEGIN_MESSAGE_MAP(CMyRichEdit, CRichEditCtrl)
    ON_MESSAGE(UM_FRAMECHANGED, &CMyRichEdit::OnFrameChanged)
    ON_WM_NCCALCSIZE()
    ON_WM_NCPAINT()
    ON_WM_SETFOCUS()
    ON_WM_KILLFOCUS()
    ON_WM_SIZE()
END_MESSAGE_MAP()

// ============ 子类化 ============
// 注意：这里不能直接 SetWindowPos(FRAMECHANGED)——此时 MFC 钩子还没装上，
// 触发的 NCCALCSIZE 会被原 rich edit 过程吃掉。用 PostMessage 排队，
// 钩子装好后消息循环再处理，NCCALCSIZE 才能进到我们的映射。
void CMyRichEdit::PreSubclassWindow()
{
    CRichEditCtrl::PreSubclassWindow();
    SetBackgroundColor(FALSE, RGB(255, 255, 255));
    PostMessage(UM_FRAMECHANGED);
}

// ============ 非客户区重算：挖边 + 真圆角 + 文字内边距 ============
LRESULT CMyRichEdit::OnFrameChanged(WPARAM, LPARAM)
{
    // 1) 挖边：客户区四周缩进 m_nBorder，露出 NC 带
    SetWindowPos(NULL, 0, 0, 0, 0,
        SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_FRAMECHANGED);

    // 2) 真圆角：把整个窗口（含客户区白底）裁成圆角矩形
    CRect rc;
    GetWindowRect(&rc);
    CRgn rgn;
    rgn.CreateRoundRectRgn(0, 0, rc.Width() + 1, rc.Height() + 1,
                           m_fRadius * 2, m_fRadius * 2);
    SetWindowRgn((HRGN)rgn.m_hObject, TRUE);
    rgn.Detach();   // ★ 关键：区域所有权已交给系统，防止 CRgn 析构时
                    //   DeleteObject 把系统正在用的区域删掉（否则圆角失效）

    // 3) 文字离圆角远一点：左右内边距随圆角走
    //   （EM_SETMARGINS 直发消息，CRichEditCtrl 没有 SetMargins 封装）
    int nPad = (int)(m_fRadius * 0.4) + 2;
    SendMessage(EM_SETMARGINS, EC_LEFTMARGIN | EC_RIGHTMARGIN, MAKELPARAM(nPad, nPad));
    return 0;
}

// ============ 客户区挖边 ============
void CMyRichEdit::OnNcCalcSize(BOOL bCalcValidRects, NCCALCSIZE_PARAMS* lpncsp)
{
    RECT* prc = bCalcValidRects ? &lpncsp->rgrc[0] : (RECT*)lpncsp;
    CRichEditCtrl::OnNcCalcSize(bCalcValidRects, lpncsp);
    ::InflateRect(prc, -m_nBorder, -m_nBorder);
}

// ============ 画环 ============
void CMyRichEdit::OnNcPaint()
{
    Default();

    CWindowDC dc(this);
    CRect rc; GetWindowRect(&rc); rc.OffsetRect(-rc.TopLeft());

    // ① 只刷四条 NC 边带，不碰客户区（否则文字区会闪底色）
    dc.FillSolidRect(rc.left, rc.top, rc.Width(), m_nBorder, m_crAround);
    dc.FillSolidRect(rc.left, rc.bottom - m_nBorder, rc.Width(), m_nBorder, m_crAround);
    dc.FillSolidRect(rc.left, rc.top + m_nBorder, m_nBorder,
                     rc.Height() - 2 * m_nBorder, m_crAround);
    dc.FillSolidRect(rc.right - m_nBorder, rc.top + m_nBorder, m_nBorder,
                     rc.Height() - 2 * m_nBorder, m_crAround);

    // ② 高质量圆角环：抗锯齿 + 半像素对齐
    //    环整体向内挪 1px、半径同步减 1，避开窗口区域的裁剪线
    //    （否则描边外半边被裁掉，只剩看不见的半像素虚影）
    Graphics g(dc);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHighQuality);

    CRect rcRing = rc;
    rcRing.DeflateRect(1, 1);
    GraphicsPath* pPath = BuildRoundPath(rcRing, m_fRadius - 1);
    Pen pen(m_bFocused ? m_crActive : m_crIdle, 1.5f);
    g.DrawPath(&pen, pPath);
    delete pPath;
}

// ============ 圆角路径（RectF 重载 + 全 REAL 参数，无重载歧义） ============
GraphicsPath* CMyRichEdit::BuildRoundPath(const CRect& rc, int radius)
{
    GraphicsPath* p = new GraphicsPath();
    REAL d = (REAL)(radius * 2);    // 圆弧外接矩形边长 = 直径
    RectF rf((REAL)rc.left + 0.5f, (REAL)rc.top + 0.5f,
             (REAL)rc.Width() - 1.0f, (REAL)rc.Height() - 1.0f);

    RectF arc(rf.X, rf.Y, d, d);                                        // 左上
    p->AddArc(arc, 180.0f, 90.0f);
    arc = RectF(rf.X + rf.Width - d, rf.Y, d, d);                       // 右上
    p->AddArc(arc, 270.0f, 90.0f);
    arc = RectF(rf.X + rf.Width - d, rf.Y + rf.Height - d, d, d);       // 右下
    p->AddArc(arc, 0.0f, 90.0f);
    arc = RectF(rf.X, rf.Y + rf.Height - d, d, d);                      // 左下
    p->AddArc(arc, 90.0f, 90.0f);

    p->CloseFigure();
    return p;
}

// ============ 聚焦变色 ============
void CMyRichEdit::OnSetFocus(CWnd* pOldWnd)
{
    CRichEditCtrl::OnSetFocus(pOldWnd);
    m_bFocused = TRUE;
    RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE);
}

void CMyRichEdit::OnKillFocus(CWnd* pNewWnd)
{
    CRichEditCtrl::OnKillFocus(pNewWnd);
    m_bFocused = FALSE;
    RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE);
}

// ============ 尺寸变化时重算区域 ============
void CMyRichEdit::OnSize(UINT nType, int cx, int cy)
{
    CRichEditCtrl::OnSize(nType, cx, cy);
    PostMessage(UM_FRAMECHANGED);   // 区域、挖边、内边距全部重算
}

// ============ 对外设置接口 ============
void CMyRichEdit::SetAroundColor(COLORREF cr)
{
    m_crAround = cr;
    RedrawWindow(NULL, NULL, RDW_FRAME | RDW_INVALIDATE);
}

void CMyRichEdit::SetRadius(int nRadius)
{
    m_fRadius = nRadius;
    PostMessage(UM_FRAMECHANGED);
}
