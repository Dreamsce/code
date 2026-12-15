#include "pch.h"
#include "RoundEdit.h"

IMPLEMENT_DYNAMIC(CRoundEdit, CEdit)

BEGIN_MESSAGE_MAP(CRoundEdit, CEdit)
    ON_WM_SIZE()
    ON_MESSAGE(OCM_CTLCOLOREDIT,   &CRoundEdit::OnReflectCtlColorEdit)
    ON_MESSAGE(OCM_CTLCOLORSTATIC, &CRoundEdit::OnReflectCtlColorStatic)
    ON_WM_PAINT()
END_MESSAGE_MAP()

// ------------------------------------------------------------------
CRoundEdit::CRoundEdit()
    : m_nRadius(8)
    , m_crBk(RGB(255, 255, 255))
    , m_crText(RGB(0, 0, 0))
    , m_crBorder(RGB(200, 200, 200))
    , m_nBorderWidth(1)
    , m_bRound(true)
{
    m_brushBk.CreateSolidBrush(m_crBk);
}

CRoundEdit::~CRoundEdit()
{
}

// ------------------------------------------------------------------
// 控件被 DDX_Control / SubclassDlgItem 挂接时自动去掉系统边框
// 之后由 OnPaint 自绘圆角边框
void CRoundEdit::PreSubclassWindow()
{
    CEdit::PreSubclassWindow();

    ModifyStyle(WS_BORDER, 0);
    ModifyStyleEx(WS_EX_CLIENTEDGE, 0);
}

// ------------------------------------------------------------------
void CRoundEdit::SetCornerRadius(int nRadius)
{
    m_nRadius = max(0, nRadius);
    UpdateRoundRegion();
    Invalidate();
}

void CRoundEdit::EnableRound(bool bEnable)
{
    m_bRound = bEnable;
    UpdateRoundRegion();
    Invalidate();
}

void CRoundEdit::SetBkColor(COLORREF crBk)
{
    if (m_crBk == crBk)
        return;

    m_crBk = crBk;

    // 先创建新画刷，再替换旧画刷，避免正在使用时被删除
    CBrush newBrush;
    newBrush.CreateSolidBrush(m_crBk);
    m_brushBk.DeleteObject();
    m_brushBk.Attach(newBrush.Detach());

    Invalidate();
}

void CRoundEdit::SetTextColor(COLORREF crText)
{
    m_crText = crText;
    Invalidate();
}

void CRoundEdit::SetBorderColor(COLORREF crBorder)
{
    m_crBorder = crBorder;
    Invalidate();
}

void CRoundEdit::SetBorderWidth(int nWidth)
{
    m_nBorderWidth = max(0, nWidth);
    Invalidate();
}

void CRoundEdit::Refresh()
{
    UpdateRoundRegion();
    Invalidate();
}

// ------------------------------------------------------------------
// 通过 SetWindowRgn 把窗口裁剪成圆角矩形
void CRoundEdit::UpdateRoundRegion()
{
    if (!m_bRound || m_nRadius <= 0)
    {
        SetWindowRgn(NULL, TRUE);
        return;
    }

    CRect rc;
    GetClientRect(&rc);
    if (rc.IsRectEmpty())
        return;

    int r = min(m_nRadius, min(rc.Width(), rc.Height()) / 2);
    if (r <= 0)
    {
        SetWindowRgn(NULL, TRUE);
        return;
    }

    // 注意：right/bottom 要 +1，否则会在右侧/底部少一像素
    CRgn rgn;
    rgn.CreateRoundRectRgn(0, 0, rc.Width() + 1, rc.Height() + 1,
                           r * 2, r * 2);
    SetWindowRgn(rgn, TRUE);
    rgn.Detach();   // 区域已交给系统，避免析构时销毁
}

// ------------------------------------------------------------------
void CRoundEdit::OnSize(UINT nType, int cx, int cy)
{
    CEdit::OnSize(nType, cx, cy);
    UpdateRoundRegion();
}

// ------------------------------------------------------------------
// 反射的 WM_CTLCOLOREDIT：设置普通 Edit 的背景色/文字色
LRESULT CRoundEdit::OnReflectCtlColorEdit(WPARAM wParam, LPARAM /*lParam*/)
{
    CDC* pDC = CDC::FromHandle((HDC)wParam);
    if (pDC != NULL)
    {
        pDC->SetBkColor(m_crBk);
        pDC->SetTextColor(m_crText);
    }
    return (LRESULT)m_brushBk.GetSafeHandle();
}

// 反射的 WM_CTLCOLORSTATIC：只读 Edit 使用此消息
LRESULT CRoundEdit::OnReflectCtlColorStatic(WPARAM wParam, LPARAM /*lParam*/)
{
    CDC* pDC = CDC::FromHandle((HDC)wParam);
    if (pDC != NULL)
    {
        pDC->SetBkColor(m_crBk);
        pDC->SetTextColor(m_crText);
    }
    return (LRESULT)m_brushBk.GetSafeHandle();
}

// ------------------------------------------------------------------
void CRoundEdit::OnPaint()
{
    // 让 Edit 控件自己绘制背景与文字
    // 基类 OnPaint -> DefWindowProc(WM_PAINT)，内部完成 BeginPaint/EndPaint
    CEdit::OnPaint();

    // 再叠加一层圆角边框
    if (m_nBorderWidth > 0 && m_crBorder != CLR_NONE)
    {
        CClientDC dc(this);

        CRect rc;
        GetClientRect(&rc);

        int r = m_bRound
                  ? min(m_nRadius, min(rc.Width(), rc.Height()) / 2)
                  : 0;

        CPen pen(PS_SOLID, m_nBorderWidth, m_crBorder);
        CPen* pOldPen = dc.SelectObject(&pen);
        CBrush* pOldBrush = (CBrush*)dc.SelectStockObject(NULL_BRUSH);

        if (r > 0)
        {
            // RoundRect 的圆角参数是椭圆的宽、高，即半径 * 2
            dc.RoundRect(&rc, CPoint(r * 2, r * 2));
        }
        else
        {
            dc.Rectangle(&rc);
        }

        dc.SelectObject(pOldPen);
        dc.SelectObject(pOldBrush);
    }
}
