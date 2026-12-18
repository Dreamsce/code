#pragma once
#include <array>
#include <windows.h>

class CDarkMode
{
public:
    enum ColorRole
    {
        Back = 0, Fore, BackAlt, BackAlt2, Disabled,
        SelBack, SelFore, Border, Hover, Focus,
        ScrollTrack, ScrollThumb, ScrollArrow,
        HeaderBack, HeaderFore, MenuBack, MenuFore,
        TooltipBack, TooltipFore,
        RoleCount
    };

    static CDarkMode& Instance();

    COLORREF GetColour(ColorRole role) const
    {
        return m_colours[static_cast<int>(role)];
    }

    void SetColour(ColorRole role, COLORREF cr)
    {
        m_colours[static_cast<int>(role)] = cr;
    }

    bool IsDark() const { return m_dark; }
    void SetTheme(bool dark);

private:
    CDarkMode();
    void LoadDark();
    void LoadLight();

private:
    std::array<COLORREF, RoleCount> m_colours{};
    bool m_dark = true;
};
