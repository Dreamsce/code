BOOL CMyDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();
    // ...原有初始化...

    // 卡片1：白卡片
    BindCard(m_card1, IDC_CARD_PLACEHOLDER_1,
             Gdiplus::Color(255, 255, 255, 255));

    // 卡片2：比如浅灰卡片，圆角大一点
    BindCard(m_card2, IDC_CARD_PLACEHOLDER_2,
             Gdiplus::Color(255, 247, 248, 250),
             16.0f);

    return TRUE;
}

void CMyDlg::BindCard(CCard& card, UINT nPlaceholderID,
                       const Gdiplus::Color& clrBack,
                       float fRadius,
                       const Gdiplus::Color& clrBorder,
                       float fBorderWidth)
{
    CWnd* pHolder = GetDlgItem(nPlaceholderID);
    if (pHolder == NULL)
        return;

    CRect rcCard;
    pHolder->GetWindowRect(&rcCard);   // 屏幕坐标
    ScreenToClient(&rcCard);            // 转成对话框客户区坐标
    card.SetRect(rcCard);
    card.SetBackgroundColor(clrBack);
    card.SetCornerRadius(fRadius);
    card.SetBorder(clrBorder, fBorderWidth);

    pHolder->ShowWindow(SW_HIDE);       // 占位框只用来定位，藏掉
}

#include "Card.h"

class CMyDlg : public CDialogEx
{
    // ...原有内容...
protected:
    CCard m_card1;
    CCard m_card2;       // 有几张卡就声明几个（或用 CCard m_cards[2]）

    void BindCard(CCard& card, UINT nPlaceholderID,
                  const Gdiplus::Color& clrBack,
                  float fRadius = 12.0f,
                  const Gdiplus::Color& clrBorder = Gdiplus::Color(255, 225, 228, 232),
                  float fBorderWidth = 1.0f);
    // ...
};
