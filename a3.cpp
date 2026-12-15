void CMyStatic::DrawParentBackground(CDC& dc, const CRect& rc)
{
    CWnd* pParent = GetParent();
    if (!pParent || !pParent->GetSafeHwnd())
        return;

    CDC* pDC = &dc;

    // 关键：把 DC 原点映射成"父窗口客户区坐标"
    // 让父窗口按自己的坐标画时，正好落在自己的位置上
    CPoint pt(0, 0);
    MapWindowPoints(pParent, &pt);          // 自己在父窗口客户区中的左上角
    CPoint ptOld = pDC->GetViewportOrg();
    pDC->SetViewportOrg(ptOld.x - pt.x, ptOld.y - pt.y);

    pParent->SendMessage(WM_PRINTCLIENT,
                         (WPARAM)pDC->GetSafeHdc(), PRF_CLIENT);

    pDC->SetViewportOrg(ptOld);              // 还原，别影响后续画文字
}
