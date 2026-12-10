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

    Graphics graphics(memDC.GetSafeHdc());
    graphics.SetSmoothingMode(SmoothingModeAntiAlias); // 抗锯齿

    // 填充背景（保持和对话框一致）
    COLORREF sysBg = GetSysColor(COLOR_3DFACE);
    SolidBrush bgBrush(Color(255, GetRValue(sysBg), GetGValue(sysBg), GetBValue(sysBg)));
    graphics.FillRectangle(&bgBrush, 0, 0, rc.Width(), rc.Height());

    // 2. 尺寸计算（留 1 像素防裁剪）
    float margin = 1.0f;
    float diameter = min(rc.Width(), rc.Height()) - margin * 2;
    float x = (rc.Width() - diameter) / 2.0f;
    float y = (rc.Height() - diameter) / 2.0f;
    RectF ledRect(x, y, diameter, diameter);

    // 3. 状态判断与颜色选择
    BOOL bLit = (m_state == LedState::on) || (m_state == LedState::blink && m_bBlinkPhase);
    COLORREF clrLight = bLit ? m_clrOn : m_clrOff;

    // 亮灯：中心偏向亮色/白色；灭灯：中心是灰白，边缘是深灰
    Color edgeColor(255, 
        (BYTE)(GetRValue(clrLight) * 0.4), // 边缘稍暗
        (BYTE)(GetGValue(clrLight) * 0.4), 
        (BYTE)(GetBValue(clrLight) * 0.4));

    Color centerColor;
    if (bLit) {
        centerColor = Color(255, 
            min(255, GetRValue(clrLight) + 80), // 中心提亮
            min(255, GetGValue(clrLight) + 80), 
            min(255, GetBValue(clrLight) + 80));
    } else {
        centerColor = Color(255, 180, 180, 180); // 灭灯时中心灰白
    }

    // 4. 绘制 LED 主体（偏心渐变）
    GraphicsPath ledPath;
    ledPath.AddEllipse(ledRect);

    PathGradientBrush pthGrBrush(&ledPath);
    pthGrBrush.SetCenterColor(centerColor);
    int count = 1;
    pthGrBrush.SetSurroundColors(&edgeColor, &count);
    
    // 【核心】光源点偏向左上角 (35%位置)
    pthGrBrush.SetCenterPoint(PointF(ledRect.X + ledRect.Width * 0.35f, 
                                     ledRect.Y + ledRect.Height * 0.35f));
    graphics.FillPath(&pthGrBrush, &ledPath);

    // 5. 绘制高光（左上角的半透明白色椭圆，模拟玻璃反光）
    float hlW = ledRect.Width * 0.45f;
    float hlH = ledRect.Height * 0.25f;
    float hlX = ledRect.X + ledRect.Width * 0.15f;
    float hlY = ledRect.Y + ledRect.Height * 0.12f;
    
    SolidBrush highlightBrush(Color(180, 255, 255, 255)); // 180 是透明度，越大越亮
    graphics.FillEllipse(&highlightBrush, hlX, hlY, hlW, hlH);

    // 6. 输出
    graphics.ReleaseHDC(memDC.GetSafeHdc());
    dc.BitBlt(0, 0, rc.Width(), rc.Height(), &memDC, 0, 0, SRCCOPY);
    memDC.SelectObject(pOldBmp);
}
