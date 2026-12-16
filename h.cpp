// MyGridListCtrlEx.h
class CMyGridListCtrlEx : public CGridListCtrlEx
{
protected:
    virtual void OnCustomDraw(NMHDR* pNMHDR, LRESULT* pResult); // 新增
    // ... 其他代码
};


// MyGridListCtrlEx.cpp
void CMyGridListCtrlEx::OnCustomDraw(NMHDR* pNMHDR, LRESULT* pResult)
{
    NMLVCUSTOMDRAW* pLVCD = reinterpret_cast<NMLVCUSTOMDRAW*>(pNMHDR);

    // 先让基类处理默认绘制
    CGridListCtrlEx::OnCustomDraw(pNMHDR, pResult);

    // 在整体绘制开始前，插入我们的绘制逻辑
    if (pLVCD->nmcd.dwDrawStage == CDDS_PREPAINT)
    {
        CDC* pDC = CDC::FromHandle(pLVCD->nmcd.hdc);
        CRect rcClient;
        GetClientRect(&rcClient);

        // 获取表头控件，以确定数据区的起始Y坐标
        CHeaderCtrl* pHeader = GetHeaderCtrl();
        if (pHeader)
        {
            CRect rcHeader;
            pHeader->GetWindowRect(&rcHeader);
            ScreenToClient(&rcHeader); // 转换为客户区坐标

            // 数据区第一行的起始Y坐标就是表头的底部
            int y = rcHeader.bottom;

            // 绘制一条横贯整个客户区的分隔线
            CPen pen(PS_SOLID, 1, RGB(200, 200, 200)); // 可根据需要调整颜色
            CPen* pOldPen = pDC->SelectObject(&pen);
            pDC->MoveTo(rcClient.left, y);
            pDC->LineTo(rcClient.right, y);
            pDC->SelectObject(pOldPen);
        }
    }
}
