#pragma once
#include <atltypes.h>
#include <gdiplus.h>
using namespace Gdiplus;
#pragma comment(lib, "gdiplus.lib")

class CCard
{
public:
    CCard();
    virtual ~CCard() {}

    void SetRect(const CRect& rc)            { m_rc = rc; }
    void SetBackgroundColor(const Color& c) { m_clrBack = c; }
    void SetCornerRadius(float r)           { m_fRadius = r; }
    void SetBorder(const Color& c, float w) { m_clrBorder = c; m_fBorderWidth = w; }

    void Draw(CDC* pDC);

private:
    static void BuildRoundedPath(GraphicsPath& path, const RectF& rc, float radius);

    CRect   m_rc;
    Color   m_clrBack;
    Color   m_clrBorder;
    float   m_fRadius;
    float   m_fBorderWidth;
};
