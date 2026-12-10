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

    // ==========================================
    // 【关键修改】获取父窗口的背景，消除方形底色
    // ==========================================
    // 先把坐标映射到父窗口，获取父窗口对应区域的背景
    memDC.SetWindowOrg(rc.left, rc.top); 
    GetParent()->SendMessage(WM_ERASEBKGND, (WPARAM)memDC.GetSafeHdc(), 0);
    memDC.SetWindowOrg(0, 0); // 恢复坐标系

    // 2. 创建 GDI+ Graphics 并开启抗锯齿
    Graphics graphics(memDC.GetSafeHdc());
    graphics.SetSmoothingMode(SmoothingModeAntiAlias);

    // （注意：删除原来用 Graphics.FillRectangle 填充背景的代码）

    // 3. 尺寸计算（留 1 像素防裁剪）
    float margin = 1.0f;
    float diameter = min(rc.Width(), rc.Height()) - margin * 2;
    float x = (rc.Width() - diameter) / 2.0f;
    float y = (rc.Height() - diameter) / 2.0f;
    RectF ledRect(x, y, diameter, diameter);

    // 4. 状态判断与颜色选择
    BOOL bLit = (m_state == LedState::on) || (m_state == LedState::blink && m_bBlinkPhase);
    COLORREF clrLight = bLit ? m_clrOn : m_clrOff;

    // 边缘：高饱和度原色
    Color edgeColor(255, GetRValue(clrLight), GetGValue(clrLight), GetBValue(clrLight));
    
    // 中心：亮灯纯白，灭灯灰白
    Color centerColor;
    if (bLit) {
        centerColor = Color(255, 255, 255, 255); 
    } else {
        centerColor = Color(255, 200, 200, 200); 
    }

    // 5. 绘制 LED 主体（偏心渐变）
    GraphicsPath ledPath;
    ledPath.AddEllipse(ledRect);
    PathGradientBrush pthGrBrush(&ledPath);
    pthGrBrush.SetCenterColor(centerColor);
    int count = 1;
    pthGrBrush.SetSurroundColors(&edgeColor, &count);
    pthGrBrush.SetCenterPoint(PointF(ledRect.X + ledRect.Width * 0.35f, ledRect.Y + ledRect.Height * 0.35f));
    graphics.FillPath(&pthGrBrush, &ledPath);

    // 6. 绘制高光（玻璃反光）
    float hlW = ledRect.Width * 0.45f;
    float hlH = ledRect.Height * 0.25f;
    float hlX = ledRect.X + ledRect.Width * 0.15f;
    float hlY = ledRect.Y + ledRect.Height * 0.12f;
    SolidBrush highlightBrush(Color(180, 255, 255, 255));
    graphics.FillEllipse(&highlightBrush, hlX, hlY, hlW, hlH);

    // 7. 输出
    graphics.ReleaseHDC(memDC.GetSafeHdc());
    dc.BitBlt(0, 0, rc.Width(), rc.Height(), &memDC, 0, 0, SRCCOPY);
    memDC.SelectObject(pOldBmp);
}
