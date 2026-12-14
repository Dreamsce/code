public:
    // 应用默认外观（现代 UI 风格）
    void UseDefaultStyle();

void CMyStatic::UseDefaultStyle()
{
    // 背景：浅灰白，圆角 8px，无边框
    SetBackgroundColor(RGB(244, 246, 248));
    SetBorder(Gdiplus::Color(0, 0, 0, 0), 0.0f);

    // 圆角半径（像素）
    SetCornerRadius(8);

    // 文字颜色
    SetTextColor(RGB(50, 56, 64));        // 深灰，接近 #323840
    SetDisabledTextColor(RGB(170, 173, 178));

    // 内边距（左、上、右、下），文字距边框的距离
    SetTextPadding(12, 6, 12, 6);

    // 对齐：0 = 跟随资源编辑器里的 Static 样式
    SetTextAlignment(0);
}
