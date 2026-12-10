// 确保文件顶部有：
// #include <gdiplus.h>
// #pragma comment(lib, "gdiplus.lib")
// using namespace Gdiplus;

void CLedCtrl::OnPaint()
{
    CPaintDC dc(this); 
    CRect rc;
    GetClientRect(&rc);
    if (rc.IsRectEmpty()) return;

    // ==========================================
    // 1. 创建双缓冲 DC 和位图
    // ==========================================
    CDC memDC;
    memDC.CreateCompatibleDC(&dc);
    CBitmap bmp;
    bmp.CreateCompatibleBitmap(&dc, rc.Width(), rc.Height());
    CBitmap* pOldBmp = memDC.SelectObject(&bmp);

    // ==========================================
    // 2. 获取父窗口背景（完美消除方形边框）
    // ==========================================
    memDC.SetWindowOrg(rc.left, rc.top); 
    GetParent()->SendMessage(WM_ERASEBKGND, (WPARAM)memDC.GetSafeHdc(), 0);
    memDC.SetWindowOrg(0, 0); 

    // ==========================================
    // 3. 创建 GDI+ Graphics，开启抗锯齿
    // ==========================================
    Graphics graphics(memDC.GetSafeHdc());
    graphics.SetSmoothingMode(SmoothingModeAntiAlias);

    // ==========================================
    // 4. 尺寸计算
    // ==========================================
    float margin = 1.0f;
    float diameter = (float)min(rc.Width(), rc.Height()) - margin * 2;
    float x = (rc.Width() - diameter) / 2.0f;
    float y = (rc.Height() - diameter) / 2.0f;
    RectF ledRect(x, y, diameter, diameter);

    // ==========================================
    // 5. 状态判断与颜色准备（不压暗，高饱和）
    // ==========================================
    BOOL bLit = (m_state == LedState::on) || (m_state == LedState::blink && m_bBlinkPhase);
    COLORREF clrLight = bLit ? m_clrOn : m_clrOff;

    // 边缘颜色：完全保留原色，保证高饱和度
    Color edgeColor(255, GetRValue(clrLight), GetGValue(clrLight), GetBValue(clrLight));
    Color centerColor;
    
    if (bLit) {
        // 亮灯：中心向白色提亮，模拟发光
        centerColor = Color(255, 
            min(255, GetRValue(clrLight) + 120), 
            min(255, GetGValue(clrLight) + 120), 
            min(255, GetBValue(clrLight) + 120));
    } else {
        // 灭灯：中心浅灰，边缘是原始底色
        centerColor = Color(255, 220, 220, 220); 
    }

    // ==========================================
    // 6. 绘制 LED 球体主体（偏心渐变）
    // ==========================================
    GraphicsPath ledPath;
    ledPath.AddEllipse(ledRect);

    PathGradientBrush pthGrBrush(&ledPath);
    pthGrBrush.SetCenterColor(centerColor);
    int count = 1;
    pthGrBrush.SetSurroundColors(&edgeColor, &count);
    
    // 光心偏左上
    pthGrBrush.SetCenterPoint(PointF(ledRect.X + ledRect.Width * 0.35f, 
                                     ledRect.Y + ledRect.Height * 0.35f));
    graphics.FillPath(&pthGrBrush, &ledPath);

    // ==========================================
    // 7. 绘制实体轮廓线（解决“糊”的问题）
    // ==========================================
    // 用原色稍微加深一点（80%）的细线勾边
    Pen rimPen(Color(255, 
        (BYTE)(GetRValue(clrLight) * 0.8), 
        (BYTE)(GetGValue(clrLight) * 0.8), 
        (BYTE)(GetBValue(clrLight) * 0.8)), 1.0f);
    graphics.DrawEllipse(&rimPen, ledRect);

    // ==========================================
    // 8. 绘制顶部玻璃反光（柔和渐变，不假）
    // ==========================================
    RectF hlRect(ledRect.X + diameter * 0.15f, ledRect.Y + diameter * 0.1f, diameter * 0.6f, diameter * 0.35f);
    GraphicsPath hlPath;
    hlPath.AddEllipse(hlRect);
    
    PathGradientBrush hlBrush(&hlPath);
    hlBrush.SetCenterColor(Color(150, 255, 255, 255)); // 中心半透明白
    Color hlEdge(0, 255, 255, 255); // 边缘完全透明，实现柔和过渡
    int hlCount = 1;
    hlBrush.SetSurroundColors(&hlEdge, &hlCount);
    graphics.FillPath(&hlBrush, &hlPath);

    // ==========================================
    // 9. 绘制底部折射光（通透感的核心）
    // ==========================================
    RectF bottomRect(ledRect.X + diameter * 0.2f, ledRect.Y + diameter * 0.65f, diameter * 0.6f, diameter * 0.25f);
    GraphicsPath bottomPath;
    bottomPath.AddEllipse(bottomRect);
    
    PathGradientBrush bottomBrush(&bottomPath);
    bottomBrush.SetCenterColor(Color(80, 255, 255, 255)); // 淡白色
    Color bottomEdge(0, 255, 255, 255);
    int bCount = 1;
    bottomBrush.SetSurroundColors(&bottomEdge, &bCount);
    graphics.FillPath(&bottomBrush, &bottomPath);

    // ==========================================
    // 10. 清理并输出
    // ==========================================
    graphics.ReleaseHDC(memDC.GetSafeHdc());
    dc.BitBlt(0, 0, rc.Width(), rc.Height(), &memDC, 0, 0, SRCCOPY);
    memDC.SelectObject(pOldBmp);
}
