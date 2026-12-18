#include <dwmapi.h>
#pragma comment(lib, "dwmapi.lib")

// Win10 1809+：深色标题栏
BOOL bDark = TRUE;
::DwmSetWindowAttribute(m_hWnd, 20 /*DWMWA_USE_IMMERSIVE_DARK_MODE*/, &bDark, sizeof(bDark));

// Win11 (22000+)：自定义标题栏/文字/边框颜色
COLORREF crCaption = RGB(0, 120, 215);   // 标题栏背景
COLORREF crText    = RGB(255, 255, 255); // 标题文字
COLORREF crBorder  = RGB(0, 0, 0);       // 窗口边框
::DwmSetWindowAttribute(m_hWnd, 35 /*DWMWA_CAPTION_COLOR*/, &crCaption, sizeof(crCaption));
::DwmSetWindowAttribute(m_hWnd, 36 /*DWMWA_TEXT_COLOR*/,    &crText,    sizeof(crText));
::DwmSetWindowAttribute(m_hWnd, 34 /*DWMWA_BORDER_COLOR*/,  &crBorder,  sizeof(crBorder));
