void CLedCtrl::OnPaint()
{
    CPaintDC dc(this);
    CRect rc;
    GetClientRect(&rc);
    if (rc.IsRectEmpty()) return;

    // 1. 双缓冲
    CDC memDC;
    memDC.CreateCompatibleDC(&dc);
    CBitmap bmp;
    bmp.CreateCompatibleBitmap(&dc, rc.Width(), rc.Height());
    CBitmap* pOldBmp = memDC.SelectObject(&bmp);

    // 2. 背景处理（消除方形底色，完美融入父窗口）
    memDC.SetWindowOrg(rc.left, rc.top); 
    GetParent()->SendMessage(WM_ERASEBKGND, (WPARAM)memDC.GetSafeHdc(), 0);
    memDC.SetWindowOrg(0, 0); 

    // 3. GDI+ 初始化与抗锯齿
    Graphics graphics(memDC.GetSafeHdc());
    graphics.SetSmoothingMode(SmoothingModeAntiAlias);

    // 4. 状态与基础颜色（沿用你原代码的逻辑）
    BOOL bLit = (m_state == LedState::on) || (m_state == LedState::blink && m_bBlinkPhase);
    COLORREF clrLight = bLit ? m_clrOn : m_clrOff;

    // 5. 尺寸计算（对应你原代码的 nRadius 和 ptCenter）
    int nRadius = min(rc.Width(), rc.Height()) / 2 - 2;
    float cx = rc.Width() / 2.0f;
    float cy = rc.Height() / 2.0f;

    // --- 画外圈底座（复刻你的 RGB(100,100,100) 和 RGB(60,60,60)）---
    RectF baseRect(cx - nRadius, cy - nRadius, nRadius * 2.0f, nRadius * 2.0f);
    SolidBrush baseBrush(Color(255, 100, 100, 100));
    Pen basePen(Color(255, 60, 60, 60), 1.0f);
    
    graphics.FillEllipse(&baseBrush, baseRect);
    graphics.DrawEllipse(&basePen, baseRect);

    // --- 画主体（复刻你的 for 循环：中心白，边缘基础色）---
    // 对应你代码的 nInnerRadius = nRadius - 1
    float innerRadius = nRadius - 1.0f;
    RectF innerRect(cx - innerRadius, cy - innerRadius, innerRadius * 2.0f, innerRadius * 2.0f);
    
    GraphicsPath path;
    path.AddEllipse(innerRect);

    // 中心颜色：纯白（对应你循环里 ratio 到 1 时的 255, 255, 255）
    Color centerColor(255, 255, 255, 255);
    // 边缘颜色：基础色（对应你循环里 ratio 到 0 时的 clrLight）
    Color edgeColor(255, GetRValue(clrLight), GetGValue(clrLight), GetBValue(clrLight));

    PathGradientBrush pthGrBrush(&path);
    pthGrBrush.SetCenterColor(centerColor);
    int count = 1;
    pthGrBrush.SetSurroundColors(&edgeColor, &count);
    
    // 你的原代码是画同心圆，所以中心点就是正中心，不需要偏移
    pthGrBrush.SetCenterPoint(PointF(cx, cy)); 

    // 一次性填充，替代你原来的 for 循环
    graphics.FillPath(&pthGrBrush, &path);

    // 6. 输出
    graphics.ReleaseHDC(memDC.GetSafeHdc());
    dc.BitBlt(0, 0, rc.Width(), rc.Height(), &memDC, 0, 0, SRCCOPY);
    memDC.SelectObject(pOldBmp);
}
