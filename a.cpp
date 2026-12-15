    // 防止画卡片时盖住上面的标签
    ModifyStyle(0, WS_CLIPCHILDREN);

    // 占位框定位卡片矩形
    CWnd* pHolder = GetDlgItem(IDC_CARD_PLACEHOLDER);
    CRect rcCard;
    pHolder->GetWindowRect(&rcCard);     // 屏幕坐标
    ScreenToClient(&rcCard);              // 转成对话框客户区坐标
    m_card.SetRect(rcCard);
    pHolder->ShowWindow(SW_HIDE);         // 占位框只用来定位，藏掉

    // 卡片外观
    m_card.SetBackgroundColor(Gdiplus::Color(255, 255, 255, 255));
    m_card.SetCornerRadius(12.0f);
    m_card.SetBorder(Gdiplus::Color(255, 225, 228, 232), 1.0f);
HBRUSH CMyDlg::OnCtlColor(CDC* pDC, CWnd* pWnd, UINT nCtlColor)
{
    HBRUSH hbr = CDialogEx::OnCtlColor(pDC, pWnd, nCtlColor);

    UINT nID = pWnd->GetDlgCtrlID();
    if (nCtlColor == CTLCOLOR_STATIC &&
        (nID == IDC_LABEL_TITLE || nID == IDC_LABEL_SUB))
    {
        pDC->SetBkMode(TRANSPARENT);
        pDC->SetTextColor(RGB(50, 56, 64));
        return (HBRUSH)::GetStockObject(NULL_BRUSH);
    }
    return hbr;
}
// 头文件加 afx_msg void OnSize(UINT nType, int cx, int cy);，消息映射加 ON_WM_SIZE()
void CMyDlg::OnSize(UINT nType, int cx, int cy)
{
    CDialogEx::OnSize(nType, cx, cy);
    if (m_card.m_rc... ) // 若用占位框，这里不重算也行——占位框已隐藏且坐标不变
    Invalidate();
}
