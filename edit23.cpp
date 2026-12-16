void CMyEdit::OnPaint()
{
    CPaintDC dc(this);

    CRect rc;
    GetClientRect(&rc);
    const int cx = rc.Width();
    const int cy = rc.Height();
    if (cx <= 0 || cy <= 0)
        return;

    EnsureGdiPlusStarted();

    // ===== 双缓冲 =====
    CDC memDC;
    CBitmap bmp;
    CBitmap* pOldBmp = NULL;
    CDC* pDC = &dc;

    if (memDC.CreateCompatibleDC(&dc))
    {
        bmp.CreateCompatibleBitmap(&dc, cx, cy);
        pOldBmp = memDC.SelectObject(&bmp);
        pDC = &memDC;
    }

    // ===== 1) 父窗口背景（圆角外四角最终显示这个） =====
    DrawParentBackground(*pDC, rc);

    // ===== 2) 圆角背景（GDI+ 抗锯齿） =====
    {
        Gdiplus::Graphics g(pDC->GetSafeHdc());
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);

        Gdiplus::GraphicsPath path;
        BuildRoundedPath(path, rc, (float)m_nRadius);

        if (m_clrBack.GetAlpha() > 0)
        {
            Gdiplus::SolidBrush br(m_clrBack);
            g.FillPath(&br, &path);
        }
    }

    // ===== 3) Edit 内容：先画到 tempDC，再用圆角 clip 合成 =====
    // 这一步是修复"获得焦点后圆角消失"的关键：
    // 不让 Edit 直接刷到主 memDC，而是刷到 tempDC，然后只取圆角内部
    {
        CDC tempDC;
        CBitmap tempBmp;
        CBitmap* pOldTemp = NULL;
        bool bUseTemp = (tempDC.CreateCompatibleDC(pDC) != FALSE);

        if (bUseTemp)
        {
            tempBmp.CreateCompatibleBitmap(pDC, cx, cy);
            pOldTemp = tempDC.SelectObject(&tempBmp);
            // 预填背景色（无焦点时 Edit 可能不刷背景，避免露出垃圾）
            tempDC.FillSolidRect(0, 0, cx, cy, m_clrBack.ToCOLORREF());
        }

        CDC* pContentDC = bUseTemp ? &tempDC : pDC;

        // 让 Edit 自己的窗口过程把文字/选区/光标画到 pContentDC
        SendMessage(WM_PRINTCLIENT,
                    (WPARAM)pContentDC->GetSafeHdc(), PRF_CLIENT);

        if (bUseTemp)
        {
            // 用圆角 clip 限制，只把"圆角内部"合成到主 memDC
            int nSaved = pDC->SaveDC();

            int inset = (m_fBorderWidth > 0.0f)
                      ? (int)(m_fBorderWidth + 0.999f)
                      : 0;

            CRect rcInner(rc);
            rcInner.DeflateRect(inset, inset);

            if (rcInner.Width() > 0 && rcInner.Height() > 0)
            {
                int innerRadius = m_nRadius - inset;
                if (innerRadius < 0) innerRadius = 0;

                CRgn rgn;
                rgn.CreateRoundRectRgn(rcInner.left, rcInner.top,
                                       rcInner.right + 1, rcInner.bottom + 1,
                                       innerRadius * 2, innerRadius * 2);
                pDC->SelectClipRgn(&rgn);
            }

            pDC->BitBlt(0, 0, cx, cy, &tempDC, 0, 0, SRCCOPY);
            pDC->RestoreDC(nSaved);

            if (pOldTemp)
                tempDC.SelectObject(pOldTemp);
        }
    }

    // ===== 4) 边框（最后画，永远在最上层；有焦点时用焦点边框色） =====
    {
        const Gdiplus::Color clrBorder = GetCurrentBorderColor();
        if (clrBorder.GetAlpha() > 0 && m_fBorderWidth > 0)
        {
            Gdiplus::Graphics g(pDC->GetSafeHdc());
            g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
            g.SetPixelOffsetMode(Gdiplus::PixelOffsetModeHalf);

            CRect rcBorder(rc);
            rcBorder.DeflateRect((int)(m_fBorderWidth / 2),
                                 (int)(m_fBorderWidth / 2));

            Gdiplus::GraphicsPath pathBorder;
            BuildRoundedPath(pathBorder, rcBorder, (float)m_nRadius);

            Gdiplus::Pen pen(clrBorder, m_fBorderWidth);
            g.DrawPath(&pen, &pathBorder);
        }
    }

    // ===== 5) 一次性输出 =====
    if (pDC == &memDC)
    {
        dc.BitBlt(0, 0, cx, cy, &memDC, 0, 0, SRCCOPY);
        if (pOldBmp)
            memDC.SelectObject(pOldBmp);
    }
          }
