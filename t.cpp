void CMyButton::PreSubclassWindow()
{
    ModifyStyle(0, BS_OWNERDRAW);   // 核心一步：让系统按钮彻底闭嘴
    CButton::PreSubclassWindow();
}

void CMyButton::DrawItem(LPDRAWITEMSTRUCT lp)
{
    CDC* pDC = CDC::FromHandle(lp->hDC);
    CRect rc = lp->rcItem;

    // 状态直接从系统拿，比原来自己判断更可靠
    BOOL bPressed  = (lp->itemState & ODS_SELECTED) != 0;
    BOOL bDisabled = (lp->itemState & ODS_DISABLED) != 0;
    BOOL bFocus    = (lp->itemState & ODS_FOCUS) != 0;

    // 双缓冲
    CDC memDC;
    memDC.CreateCompatibleDC(pDC);
    CBitmap bmp;
    bmp.CreateCompatibleBitmap(pDC, rc.Width(), rc.Height());
    CBitmap* pOld = memDC.SelectObject(&bmp);

    DrawButton(&memDC, rc, bDisabled, bPressed);

    // 焦点虚线框（不想要就删这四行）
    if (bFocus && !bDisabled)
    {
        CRect rcFocus = rc;
        rcFocus.DeflateRect(4, 4);
        memDC.DrawFocusRect(&rcFocus);
    }

    pDC->BitBlt(0, 0, rc.Width(), rc.Height(), &memDC, 0, 0, SRCCOPY);
    memDC.SelectObject(pOld);
}

void CMyButton::DrawButton(CDC* pDC, CRect rc, BOOL bDisabled, BOOL bPressed)
{
    if (rc.IsRectEmpty()) return;

    COLORREF cr = bDisabled ? RGB(160, 160, 160)
               : bPressed   ? m_crPressed
               : m_bHover   ? m_crHover
                            : m_crNormal;

    Graphics g(pDC->m_hDC);
    g.SetSmoothingMode(SmoothingModeAntiAlias);

    int r = min(m_nRadius, min(rc.Width(), rc.Height()) / 2);
    GraphicsPath path;
    path.AddArc(rc.left,       rc.top,            2 * r, 2 * r, 180, 90);
    path.AddArc(rc.right - 2*r, rc.top,            2 * r, 2 * r, 270, 90);
    path.AddArc(rc.right - 2*r, rc.bottom - 2*r,   2 * r, 2 * r, 0,  90);
    path.AddArc(rc.left,       rc.bottom - 2*r,   2 * r, 2 * r, 90,  90);
    path.CloseFigure();

    SolidBrush br(Color(255, GetRValue(cr), GetGValue(cr), GetBValue(cr)));
    g.FillPath(&br, &path);

    CString s;
    GetWindowText(s);
    CFont* pFont = GetFont();
    CFont* pOldFont = pFont ? pDC->SelectObject(pFont) : nullptr;
    pDC->SetBkMode(TRANSPARENT);
    pDC->SetTextColor(bDisabled ? RGB(200, 200, 200) : m_crText);
    pDC->DrawText(s, rc, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_END_ELLIPSIS);
    if (pOldFont) pDC->SelectObject(pOldFont);
}
