#pragma once
#include <array>
#include <windows.h>

class CDarkMode
{
public:
    enum ColorRole
    {
        Back = 0,        // 窗口/对话框背景
        Fore,            // 普通文字
        BackAlt,         // 次级背景（列表、输入框、按钮）
        BackAlt2,        // 更深一级背景（表头、分组）
        Disabled,        // 禁用文字
        SelBack,         // 选中背景
        SelFore,         // 选中文字
        Border,          // 边框
        Hover,           // 悬停背景
        Focus,           // 焦点框
        ScrollTrack,     // 滚动条轨道
        ScrollThumb,     // 滚动条滑块
        ScrollArrow,     // 滚动条箭头
        HeaderBack,      // 表头背景
        HeaderFore,      // 表头文字
        MenuBack,        // 菜单背景
        MenuFore,        // 菜单文字
        TooltipBack,     // 提示背景
        TooltipFore,     // 提示文字
        RoleCount
    };

    static CDarkMode& Instance()
    {
        static CDarkMode s;
        return s;
    }

    // 查询颜色
    COLORREF GetColour(ColorRole role) const
    {
        return m_colours[static_cast<int>(role)];
    }

    // 单独修改某个角色（可用于局部微调）
    void SetColour(ColorRole role, COLORREF cr)
    {
        m_colours[static_cast<int>(role)] = cr;
    }

    bool IsDark() const { return m_dark; }

    // 切换主题
    void SetTheme(bool dark)
    {
        if (m_dark == dark)
            return;
        m_dark = dark;
        if (dark)
            LoadDark();
        else
            LoadLight();
    }

private:
    CDarkMode() { LoadDark(); }

    void LoadDark()
    {
        m_colours[Back]        = RGB(32, 32, 32);
        m_colours[Fore]        = RGB(230, 230, 230);
        m_colours[BackAlt]     = RGB(45, 45, 45);
        m_colours[BackAlt2]    = RGB(56, 56, 56);
        m_colours[Disabled]    = RGB(120, 120, 120);
        m_colours[SelBack]     = RGB(0, 120, 215);
        m_colours[SelFore]     = RGB(255, 255, 255);
        m_colours[Border]      = RGB(70, 70, 70);
        m_colours[Hover]       = RGB(64, 64, 64);
        m_colours[Focus]       = RGB(0, 120, 215);
        m_colours[ScrollTrack] = RGB(40, 40, 40);
        m_colours[ScrollThumb] = RGB(100, 100, 100);
        m_colours[ScrollArrow] = RGB(200, 200, 200);
        m_colours[HeaderBack]  = RGB(50, 50, 50);
        m_colours[HeaderFore]  = RGB(220, 220, 220);
        m_colours[MenuBack]    = RGB(40, 40, 40);
        m_colours[MenuFore]    = RGB(230, 230, 230);
        m_colours[TooltipBack] = RGB(60, 60, 60);
        m_colours[TooltipFore] = RGB(240, 240, 240);
    }

    void LoadLight()
    {
        m_colours[Back]        = RGB(255, 255, 255);
        m_colours[Fore]        = RGB(0, 0, 0);
        m_colours[BackAlt]     = RGB(245, 245, 245);
        m_colours[BackAlt2]    = RGB(235, 235, 235);
        m_colours[Disabled]    = RGB(150, 150, 150);
        m_colours[SelBack]     = RGB(0, 120, 215);
        m_colours[SelFore]     = RGB(255, 255, 255);
        m_colours[Border]      = RGB(200, 200, 200);
        m_colours[Hover]       = RGB(230, 230, 230);
        m_colours[Focus]       = RGB(0, 120, 215);
        m_colours[ScrollTrack] = RGB(240, 240, 240);
        m_colours[ScrollThumb] = RGB(160, 160, 160);
        m_colours[ScrollArrow] = RGB(80, 80, 80);
        m_colours[HeaderBack]  = RGB(240, 240, 240);
        m_colours[HeaderFore]  = RGB(0, 0, 0);
        m_colours[MenuBack]    = RGB(255, 255, 255);
        m_colours[MenuFore]    = RGB(0, 0, 0);
        m_colours[TooltipBack] = RGB(255, 255, 220);
        m_colours[TooltipFore] = RGB(0, 0, 0);
    }

private:
    std::array<COLORREF, RoleCount> m_colours{};
    bool m_dark = true;
};
