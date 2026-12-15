#include "stdafx.h"
#include "Card.h"

CCard::CCard()
    : m_rc(0, 0, 0, 0)
    , m_clrBack(255, 255, 255, 255)      // 白卡片
    , m_clrBorder(255, 225, 228, 232)    // 浅灰边
    , m_fRadius(12.0f)
    , m_fBorderWidth(1.0f)
{
}

void CCard::BuildRoundedPath(GraphicsPath& path, const RectF& rc, float radius)
{
    if (radius < 1.0f)
    {
        path.AddRectangle(rc);
        return;
    }
    float d = radius * 2;
    path.AddArc(rc.X, rc.Y, d, d, 180, 90);                                  // 左上
    path.AddArc(rc.X + rc.Width - d, rc.Y, d, d, 270, 90);                   // 右上
    path.AddArc(rc.X + rc.Width - d, rc.Y + rc.Height - d, d, d, 0, 90);    // 右下
    path.AddArc(rc.X, rc.Y + rc.Height - d, d, d, 90, 90);                  // 左下
    path.CloseFigure();
}

void CCard::Draw(CDC* pDC)
{
    if (m_rc.IsRectEmpty())
        return;

    Graphics g(pDC->GetSafeHdc());
    g.SetSmoothingMode(SmoothingModeAntiAlias);

    RectF rc((Gdiplus::REAL)m_rc.left, (Gdiplus::REAL)m_rc.top,
             (Gdiplus::REAL)m_rc.Width(), (Gdiplus::REAL)m_rc.Height());

    GraphicsPath path;
    BuildRoundedPath(path, rc, m_fRadius);

    SolidBrush br(m_clrBack);
    g.FillPath(&br, &path);

    if (m_fBorderWidth > 0.0f && m_clrBorder.GetAlpha() > 0)
    {
        Pen pen(m_clrBorder, m_fBorderWidth);
        g.DrawPath(&pen, &path);
    }
}
