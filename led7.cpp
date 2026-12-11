// ==========================================
// 5. 绘制主体（底层纯色 + 顶层高光渐变）
// ==========================================
float innerRadius = nRadius - 0.5f; 
RectF innerRect(cx - innerRadius, cy - innerRadius, innerRadius * 2.0f, innerRadius * 2.0f);
GraphicsPath path;
path.AddEllipse(innerRect);

// 【第一层】：直接用你的高饱和度原色铺满整个圆（极度艳丽）
Color solidColor(255, GetRValue(clrLight), GetGValue(clrLight), GetBValue(clrLight));
SolidBrush baseBrush(solidColor);
graphics.FillPath(&baseBrush, &path); 

// 【第二层】：叠加“中心纯白 -> 边缘透明”的渐变高光
// 边缘是透明的(Alpha=0)，意味着底层的鲜艳原色会毫无保留地透出来
Color centerWhite(255, 255, 255, 255);       // 中心纯白
Color edgeTransparent(0, 255, 255, 255);     // 边缘完全透明

PathGradientBrush pthGrBrush(&path);
pthGrBrush.SetCenterColor(centerWhite);
int count = 1;
pthGrBrush.SetSurroundColors(&edgeTransparent, &count);

// 中心点依然在正中央
pthGrBrush.SetCenterPoint(PointF(cx, cy)); 

// 叠加渐变（会跟底层的鲜艳原色完美融合）
graphics.FillPath(&pthGrBrush, &path);
