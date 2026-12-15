LRESULT CMyDlg::OnPrintClient(WPARAM wParam, LPARAM)
{
    CDC* pDC = CDC::FromHandle((HDC)wParam);
    CRect rc;
    ::GetClipBox(pDC->GetSafeHdc(), &rc);   // 这个 DC 实际能画的区域
    TRACE(L"printclient clip: %d,%d,%d,%d\n", rc.left, rc.top, rc.right, rc.bottom);
    pDC->FillSolidRect(&rc, RGB(255, 0, 0));  // 先全填红，别画卡片
    return 0;
}
