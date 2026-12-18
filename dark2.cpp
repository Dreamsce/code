// TitleBar.h
enum TitleBarMode { TB_CUSTOM, TB_DEFAULT };

void ApplyTitleBar(HWND hWnd, TitleBarMode mode)
{
    if (mode == TB_DEFAULT) {
        BOOL bDark = FALSE;
        ::DwmSetWindowAttribute(hWnd, 20, &bDark, sizeof(bDark));
        COLORREF def = DWMWA_COLOR_DEFAULT;
        ::DwmSetWindowAttribute(hWnd, 35, &def, sizeof(def));
        ::DwmSetWindowAttribute(hWnd, 36, &def, sizeof(def));
        ::DwmSetWindowAttribute(hWnd, 34, &def, sizeof(def));
    } else {
        BOOL bDark = TRUE;
        ::DwmSetWindowAttribute(hWnd, 20, &bDark, sizeof(bDark));
        COLORREF cr = RGB(0, 120, 215), tx = RGB(255, 255, 255), bd = RGB(0, 0, 0);
        ::DwmSetWindowAttribute(hWnd, 35, &cr, sizeof(cr));
        ::DwmSetWindowAttribute(hWnd, 36, &tx, sizeof(tx));
        ::DwmSetWindowAttribute(hWnd, 34, &bd, sizeof(bd));
    }
}

// CMainFrame::OnCreate 中
ApplyTitleBar(m_hWnd, TB_CUSTOM);

// 需要恢复时
ApplyTitleBar(m_hWnd, TB_DEFAULT);
