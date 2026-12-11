void CMyButton::EnableTransparent(BOOL bRepaint)
{
    m_bDrawTransparent = TRUE;
    RefreshTransparentCache(bRepaint);
}

void CMyButton::RefreshTransparentCache(BOOL bRepaint)
{
    if (m_dcBk.m_hDC && m_pbmpOldBk)
        m_dcBk.SelectObject(m_pbmpOldBk);
    m_bmpBk.DeleteObject();
    m_dcBk.DeleteDC();
    if (bRepaint) Invalidate(FALSE);
}

void CMyButton::PaintBk(CDC* pDC)
{
    CClientDC clDC(GetParent());
    CRect rc, rcInParent;
    GetClientRect(rc);
    GetWindowRect(rcInParent);
    GetParent()->ScreenToClient(&rcInParent);

    if (m_dcBk.m_hDC == NULL)
    {
        m_dcBk.CreateCompatibleDC(&clDC);
        m_bmpBk.CreateCompatibleBitmap(&clDC, rc.Width(), rc.Height());
        m_pbmpOldBk = m_dcBk.SelectObject(&m_bmpBk);
        m_dcBk.BitBlt(0, 0, rc.Width(), rc.Height(),
                      &clDC, rcInParent.left, rcInParent.top, SRCCOPY);
    }
    pDC->BitBlt(0, 0, rc.Width(), rc.Height(), &m_dcBk, 0, 0, SRCCOPY);
}
