#include "DarkMode.h"

CDarkMode& CDarkMode::Instance()
{
    static CDarkMode s;
    return s;
}

CDarkMode::CDarkMode()
{
    LoadDark();
}

void CDarkMode::SetTheme(bool dark)
{
    if (m_dark == dark)
        return;
    m_dark = dark;
    if (dark) LoadDark();
    else      LoadLight();
}

void CDarkMode::LoadDark()
{
    m_colours[Back]        = RGB(32, 32, 32);
    m_colours[Fore]        = RGB(230, 230, 230);
    // ...
}

void CDarkMode::LoadLight()
{
    m_colours[Back]        = RGB(255, 255, 255);
    m_colours[Fore]        = RGB(0, 0, 0);
    // ...
}
