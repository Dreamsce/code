GraphicsPath* CMyRichEdit::BuildRoundPath(const CRect& rc, int radius)
{
    GraphicsPath* p = new GraphicsPath();
    REAL d = (REAL)(radius * 2);    // 圆弧外接矩形边长 = 直径
    RectF rf((REAL)rc.left + 0.5f, (REAL)rc.top + 0.5f,
             (REAL)rc.Width() - 1.0f, (REAL)rc.Height() - 1.0f);

    RectF arc(rf.X, rf.Y, d, d);                                        // 左上角外接矩形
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
