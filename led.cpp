// 确保文件顶部有：using namespace Gdiplus;

void CLedCtrl::OnPaint()
{
    CPaintDC dc(this);
    CRect rc;
    GetClientRect(&rc);
    if (rc.IsRectEmpty()) return;

    // ==========================================
    // 1. 保留你的双缓冲逻辑
    // ==========================================
    CDC memDC;
    memDC.CreateCompatibleDC(&dc);
    CBitmap bmp;
    bmp.CreateCompatibleBitmap(&dc, rc.Width(), rc.Height());
    CBitmap* pOldBmp = memDC.SelectObject(&bmp);

    // 将 memDC 包装为 GDI+ 的 Graphics 对象
    Graphics graphics(memDC.GetSafeHdc());
    graphics.SetSmoothingMode(SmoothingModeAntiAlias); // 【关键】开启抗锯齿，边缘瞬间平滑

    // ==========================================
    // 2. 填充背景（防止抗锯齿边缘出现黑边）
    // ==========================================
    Color backColor(255, GetRValue(GetSysColor(COLOR_3DFACE)), 
                         GetGValue(GetSysColor(COLOR_3DFACE)), 
                         GetBValue(GetSysColor(COLOR_3DFACE)));
    SolidBrush bgBrush(backColor);
    graphics.FillRectangle(&bgBrush, 0, 0, rc.Width(), rc.Height());

    // ==========================================
    // 3. 状态与基础颜色准备
    // ==========================================
    BOOL bLit = (m_state == LedState::on) || (m_state == LedState::blink && m_bBlinkPhase);
    COLORREF clrLight = bLit ? m_clrOn : m_clrOff;

    // 为了抗锯齿更好看，使用 float 类型的矩形
    float margin = 2.0f;
    float diameter = min(rc.Width(), rc.Height()) - margin * 2;
    float x = (rc.Width() - diameter) / 2.0f;
    float y = (rc.Height() - diameter) / 2.0f;
    RectF ellipseRect(x, y, diameter, diameter);

    // ==========================================
    // 4. 画外圈底座
    // ==========================================
    SolidBrush baseBrush(Color(255, 100, 100, 100));
    graphics.FillEllipse(&baseBrush, ellipseRect);

    // ==========================================
    // 5. 画主体：用 PathGradientBrush 替代你的 for 循环
    // ==========================================
    // 主体比底座小一点
    RectF innerRect(x + 1.0f, y + 1.0f, diameter - 2.0f, diameter - 2.0f);
    
    GraphicsPath path;
    path.AddEllipse(innerRect);

    // 提取 COLORREF 的 RGB 分量，构建 GDI+ 颜色
    Color centerColor(255, GetRValue(clrLight), GetGValue(clrLight), GetBValue(clrLight));
    // 边缘颜色：在原色基础上提亮（模拟你原来代码中 ratio 趋向 255 的效果）
    // 这里用白色做边缘，渐变效果最自然、最有立体感
    Color edgeColor(255, 255, 255, 255); 

    // 使用路径渐变画刷
    PathGradientBrush pthGrBrush(&path);
    pthGrBrush.SetCenterColor(centerColor); // 设置中心颜色
    int count = 1;
    pthGrBrush.SetSurroundColors(&edgeColor, &count); // 设置边缘颜色
    // 默认中心点在中间，如果想让高光偏左上，可以设置中心点：
    // pthGrBrush.SetCenterPoint(PointF(x + diameter * 0.3f, y + diameter * 0.3f)); 

    graphics.FillPath(&pthGrBrush, &path);

    // ==========================================
    // 6. 画高光（水晶玻璃质感）
    // ==========================================
    // 在原图截断的地方，通常这里会加高光。GDI+ 画高光非常简单：
    float hlW = diameter * 0.6f;
    float hlH = diameter * 0.3f;
    float hlX = x + (diameter - hlW) / 2.0f;
    float hlY = y + diameter * 0.15f; // 靠上方
    RectF highlightRect(hlX, hlY, hlW, hlH);

    // 填充半透明白色
    SolidBrush hlBrush(Color(100, 255, 255, 255)); // 100 是透明度
    graphics.FillEllipse(&hlBrush, highlightRect);

    // ==========================================
    // 7. 还原并输出
    // ==========================================
    // 必须释放 Graphics 对 HDC 的占用，否则下面 BitBlt 会失败
    graphics.ReleaseHDC(memDC.GetSafeHdc()); 
    
    dc.BitBlt(0, 0, rc.Width(), rc.Height(), &memDC, 0, 0, SRCCOPY);
    memDC.SelectObject(pOldBmp);
}
