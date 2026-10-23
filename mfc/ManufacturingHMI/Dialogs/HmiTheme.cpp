#include "pch.h"
#include "HmiTheme.h"
#include <algorithm>
#include <cmath>

namespace Hmi
{
COLORREF Foreground(Tone t)
{
    switch (t) { case Tone::Blue: return Blue; case Tone::Green: return Green;
    case Tone::Red: return Red; case Tone::Amber: return Amber; default: return Ink; }
}
COLORREF Background(Tone t)
{
    switch (t) { case Tone::Blue: return RGB(230, 242, 253); case Tone::Green: return RGB(225, 244, 233);
    case Tone::Red: return RGB(252, 231, 233); case Tone::Amber: return RGB(255, 245, 224);
    default: return RGB(245, 248, 251); }
}
void Font(CFont& font, double points, bool bold)
{
    if (font.GetSafeHandle()) font.DeleteObject();
    // Layout coordinates already use device pixels; avoid applying display scaling twice.
    font.CreateFontW(-static_cast<int>(std::lround(points * 96.0 / 72.0)), 0, 0, 0,
        bold ? FW_BOLD : FW_NORMAL, FALSE, FALSE, 0, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
        CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"맑은 고딕");
}
void Label(CDC& dc, const CString& text, CRect r, CFont& font, COLORREF color, UINT format)
{
    CFont* previous = dc.SelectObject(&font);
    dc.SetBkMode(TRANSPARENT); dc.SetTextColor(color);
    dc.DrawText(text, r, format | DT_NOPREFIX);
    dc.SelectObject(previous);
}
}

void CHmiButton::SetNotificationCount(unsigned count)
{
    if (m_notificationCount == count) return;
    m_notificationCount = count;
    if (GetSafeHwnd()) Invalidate(FALSE);
}

void CHmiButton::DrawItem(LPDRAWITEMSTRUCT item)
{
    CDC dc; dc.Attach(item->hDC);
    CRect r(item->rcItem);
    const bool disabled = (item->itemState & ODS_DISABLED) != 0;
    const bool down = (item->itemState & ODS_SELECTED) != 0;
    if (navigation) dc.FillSolidRect(r, Hmi::Navy);
    const bool solid = tone != Hmi::Tone::Neutral || selected;
    COLORREF bg = solid ? Hmi::Foreground(selected ? Hmi::Tone::Blue : tone) : RGB(247, 250, 253);
    if (navigation) bg = selected ? Hmi::NavSelected : Hmi::Navy;
    else if (outlined) bg = Hmi::Background(tone);
    if (disabled) bg = RGB(231, 236, 241);
    else if (down) bg = Hmi::Navy;
    CBrush brush(bg); CPen pen(PS_SOLID, 1, outlined && !disabled ? Hmi::Foreground(tone) : solid || navigation ? bg : Hmi::Line);
    auto oldBrush = dc.SelectObject(&brush); auto oldPen = dc.SelectObject(&pen);
    dc.RoundRect(r, CPoint(5, 5));
    dc.SelectObject(oldPen); dc.SelectObject(oldBrush);
    CString caption; GetWindowText(caption);
    CFont* font = GetFont(); CFont* oldFont = font ? dc.SelectObject(font) : nullptr;
    dc.SetTextColor(disabled ? RGB(152, 163, 176) : navigation ? RGB(232,241,251) : down || (solid && !outlined) ? RGB(255,255,255) : Hmi::Foreground(tone));
    dc.SetBkMode(TRANSPARENT);
    const CRect bounds = r;
    CRect badge;
    if (m_notificationCount)
    {
        const int height = (std::min)(22, (std::max)(16, r.Height() - 8));
        const int width = height + (m_notificationCount >= 10 ? 6 : 0) + (m_notificationCount > 99 ? 4 : 0);
        badge = CRect(r.right - width - 5, r.top + (r.Height() - height) / 2,
            r.right - 5, r.top + (r.Height() + height) / 2);
        r.right = badge.left - 2;
    }
    r.DeflateRect(5, 1); dc.DrawText(caption, r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX);
    if (!badge.IsRectEmpty())
    {
        CBrush badgeBrush(RGB(224, 49, 67)); CPen badgePen(PS_SOLID, 1, RGB(224, 49, 67));
        auto previousBrush = dc.SelectObject(&badgeBrush); auto previousPen = dc.SelectObject(&badgePen);
        dc.RoundRect(badge, CPoint(badge.Height(), badge.Height()));
        dc.SelectObject(previousPen); dc.SelectObject(previousBrush);
        CString count; if (m_notificationCount > 99) count = L"99+"; else count.Format(L"%u", m_notificationCount);
        CFont badgeFont; Hmi::Font(badgeFont, badge.Height() >= 20 ? 9 : 8, true);
        Hmi::Label(dc, count, badge, badgeFont, RGB(255, 255, 255), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    r = bounds;
    if (item->itemState & ODS_FOCUS) { r.DeflateRect(2, 2); dc.DrawFocusRect(r); }
    if (oldFont) dc.SelectObject(oldFont); dc.Detach();
}

BEGIN_MESSAGE_MAP(CHmiLiveView, CStatic)
    ON_WM_PAINT()
    ON_MESSAGE(WM_PRINTCLIENT, &CHmiLiveView::OnPrintClient)
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()
BOOL CHmiLiveView::OnEraseBkgnd(CDC*) { return TRUE; }
void CHmiLiveView::OnPaint() { CPaintDC dc(this); DrawCanvas(dc); }
LRESULT CHmiLiveView::OnPrintClient(WPARAM w, LPARAM)
{
    CDC dc; dc.Attach(reinterpret_cast<HDC>(w)); DrawCanvas(dc); dc.Detach(); return 0;
}
void CHmiLiveView::SetFrame(const CameraFrameSnapshot* frame, bool applicable, ULONGLONG nowTick)
{
    const bool validChannel = frame && frame->channel == channel;
    const bool live = validChannel && frame->connected && frame->sequence != 0
        && frame->receivedTick != 0 && nowTick >= frame->receivedTick && nowTick - frame->receivedTick <= 2000;
    const bool demo = validChannel && frame->demo;
    CString notice;
    if (!validChannel || !frame->connected) notice = L"미연결 · 영상 수신 대기";
    else if (!live) notice = L"영상 수신 중단 / 대기";
    if (demo) notice = L"시연 영상 · 실제 카메라 수신 아님";
    if (!applicable && notice.IsEmpty()) notice = L"측면 검사 해당 없음 (N/A)";
    auto bytes = live ? frame->encodedImage : nullptr;
    bool changed = m_demo != demo || m_applicable != applicable || m_notice != notice;
    if (m_sequence != (validChannel ? frame->sequence : 0) || m_bytes != bytes)
    {
        m_image.Destroy(); m_overlays.clear(); m_bytes = bytes;
        m_sequence = validChannel ? frame->sequence : 0;
        if (bytes && !bytes->empty() && bytes->size() <= 24 * 1024 * 1024)
        {
            HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, bytes->size());
            if (memory)
            {
                void* target = GlobalLock(memory);
                if (target)
                {
                    memcpy(target, bytes->data(), bytes->size()); GlobalUnlock(memory);
                    IStream* stream = nullptr;
                    if (SUCCEEDED(CreateStreamOnHGlobal(memory, TRUE, &stream)))
                    {
                        if (FAILED(m_image.Load(stream))) m_image.Destroy();
                        stream->Release(); // Also frees the HGLOBAL buffer.
                    }
                    else GlobalFree(memory);
                }
                else GlobalFree(memory);
            }
        }
        changed = true;
    }
    if (live && m_image.IsNull()) { notice = L"영상 디코딩 대기 / 오류"; changed = changed || notice != m_notice; }
    if (live && applicable && !demo) m_overlays = frame->overlays;
    else m_overlays.clear();
    const bool fresh = live && !demo && !m_image.IsNull();
    changed = changed || m_fresh != fresh;
    m_fresh = fresh; m_demo = demo; m_applicable = applicable; m_notice = notice;
    if (changed) Invalidate(FALSE);
}
void CHmiLiveView::DrawCanvas(CDC& target)
{
    CRect bounds; GetClientRect(bounds); if (bounds.IsRectEmpty()) return;
    CDC dc; dc.CreateCompatibleDC(&target); CBitmap bitmap;
    bitmap.CreateCompatibleBitmap(&target, bounds.Width(), bounds.Height()); auto old = dc.SelectObject(&bitmap);
    dc.FillSolidRect(bounds, Hmi::Video);
    CFont smallFont, normal; Hmi::Font(smallFont, 8); Hmi::Font(normal, 10, true);
    if (!m_image.IsNull())
    {
        const double scale = (std::min)(bounds.Width() / static_cast<double>(m_image.GetWidth()),
            bounds.Height() / static_cast<double>(m_image.GetHeight()));
        const int width = static_cast<int>(m_image.GetWidth() * scale), height = static_cast<int>(m_image.GetHeight() * scale);
        const int x = (bounds.Width() - width) / 2, y = (bounds.Height() - height) / 2;
        const int mode = dc.SetStretchBltMode(HALFTONE); m_image.Draw(dc, x, y, width, height); dc.SetStretchBltMode(mode);
        CPen pen(PS_SOLID, 2, RGB(84,208,163)); auto previousPen = dc.SelectObject(&pen); auto previousBrush = dc.SelectStockObject(NULL_BRUSH);
        for (const auto& overlay : m_overlays)
        {
            CRect clipped; CRect imageBounds(0, 0, m_image.GetWidth(), m_image.GetHeight());
            if (clipped.IntersectRect(overlay, imageBounds))
                dc.Rectangle(x + static_cast<int>(clipped.left * scale), y + static_cast<int>(clipped.top * scale),
                    x + static_cast<int>(clipped.right * scale), y + static_cast<int>(clipped.bottom * scale));
        }
        dc.SelectObject(previousBrush); dc.SelectObject(previousPen);
    }
    CString center = m_notice;
    if (!m_applicable && m_image.IsNull()) center = L"측면 검사 해당 없음 (N/A)\n" + m_notice;
    if (!center.IsEmpty())
    {
        CRect message(12, bounds.Height() / 3, bounds.right - 12, bounds.Height() * 2 / 3);
        Hmi::Label(dc, center, message, normal, RGB(201,214,228), DT_CENTER | DT_VCENTER | DT_WORDBREAK);
    }
    target.BitBlt(0, 0, bounds.Width(), bounds.Height(), &dc, 0, 0, SRCCOPY); dc.SelectObject(old);
}

BEGIN_MESSAGE_MAP(CHmiInspectionView, CStatic)
    ON_WM_PAINT()
    ON_MESSAGE(WM_PRINTCLIENT, &CHmiInspectionView::OnPrintClient)
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()
BOOL CHmiInspectionView::OnEraseBkgnd(CDC*) { return TRUE; }
void CHmiInspectionView::SetResult(const CString& p, const CString& s)
{
    SetFrame(L"", p, s, L"", L"", false);
}
void CHmiInspectionView::SetFrame(const CString& id, const CString& p,
    const CString& s, const CString& path, const CString& imageId, bool demo)
{
    if (m_inspectionId == id && product == p && status == s && m_path == path
        && m_imageInspectionId == imageId && m_demo == demo) return;
    m_image.Destroy(); m_regions.clear(); m_imageNotice.Empty();
    m_inspectionId = id; product = p; status = s; m_path = path;
    m_imageInspectionId = imageId; m_demo = demo;
    if (!path.IsEmpty() && (s == L"PASS" || s == L"DEFECT"))
    {
        if (id.IsEmpty() || imageId != id) m_imageNotice = L"검사 ID 불일치 · 이미지 대기";
        else if (FAILED(m_image.Load(path))) m_imageNotice = L"이미지 표시 실패";
    }
    Invalidate(FALSE);
}
void CHmiInspectionView::SetDefectRegions(const std::vector<CRect>& regions)
{
    m_regions = regions;
    Invalidate(FALSE);
}
void CHmiInspectionView::OnPaint() { CPaintDC dc(this); DrawCanvas(dc); }
LRESULT CHmiInspectionView::OnPrintClient(WPARAM w, LPARAM) { CDC dc; dc.Attach(reinterpret_cast<HDC>(w)); DrawCanvas(dc); dc.Detach(); return 0; }
void CHmiInspectionView::DrawCanvas(CDC& target)
{ CRect rc; GetClientRect(rc); if (rc.IsRectEmpty()) return;
    CDC dc; dc.CreateCompatibleDC(&target); CBitmap bitmap; bitmap.CreateCompatibleBitmap(&target, rc.Width(), rc.Height());
    auto oldBitmap = dc.SelectObject(&bitmap); dc.FillSolidRect(rc, RGB(35, 53, 65));
    const int w = rc.Width(), h = rc.Height();
    CFont smallFont, title; Hmi::Font(smallFont, (std::max)(7.0, (std::min)(w / 43.0, h / 13.0)));
    Hmi::Font(title, (std::max)(8.0, (std::min)(w / 38.0, h / 12.0)), true);
    const bool na = status == L"NOT_APPLICABLE";
    const bool pending = status.IsEmpty() || status == L"PENDING";
    const bool error = status == L"ERROR" || (!na && !pending && status != L"PASS" && status != L"DEFECT");
    if (na || pending || error || !m_imageNotice.IsEmpty() || (m_image.IsNull() && !m_demo))
    {
        CString msg = na ? L"해당 없음 (N/A)" : error ? L"촬영 / 검사 오류" : pending ? L"검사 대기" :
            !m_imageNotice.IsEmpty() ? m_imageNotice : L"이미지 수신 대기";
        Hmi::Label(dc, msg, CRect(5, h/3, w-5, h*2/3), title, RGB(193,209,220), DT_CENTER | DT_VCENTER | DT_SINGLELINE);
    }
    else if (!m_image.IsNull())
    {
        const double scale = (std::min)((w - 12.0) / m_image.GetWidth(), (h - 56.0) / m_image.GetHeight());
        const int iw = static_cast<int>(m_image.GetWidth() * scale), ih = static_cast<int>(m_image.GetHeight() * scale);
        const int x = (w - iw) / 2, y = 31 + (h - 56 - ih) / 2;
        const int oldMode = dc.SetStretchBltMode(HALFTONE);
        m_image.Draw(dc, x, y, iw, ih); dc.SetStretchBltMode(oldMode);
        CPen pen(PS_SOLID, 2, Hmi::Red); auto oldPen = dc.SelectObject(&pen);
        auto oldBrush = dc.SelectStockObject(NULL_BRUSH);
        for (const auto& box : m_regions)
        {
            CRect clipped; CRect bounds(0, 0, m_image.GetWidth(), m_image.GetHeight());
            if (clipped.IntersectRect(box, bounds))
                dc.Rectangle(x + static_cast<int>(clipped.left * scale), y + static_cast<int>(clipped.top * scale),
                    x + static_cast<int>(clipped.right * scale), y + static_cast<int>(clipped.bottom * scale));
        }
        dc.SelectObject(oldBrush); dc.SelectObject(oldPen);
    }
    else
    {
        CPen grid(PS_SOLID, 1, RGB(46,67,79)); auto oldPen = dc.SelectObject(&grid);
        for (int x=0; x<w; x+=24) { dc.MoveTo(x,0); dc.LineTo(x,h); }
        for (int y=0; y<h; y+=24) { dc.MoveTo(0,y); dc.LineTo(w,y); }
        dc.SelectObject(oldPen);
        const bool camera = product.Find(L"카메라") >= 0 || product.Find(L"CAMERA") >= 0;
        if (view == L"TOP")
        {
            CRect pcb(w*28/100,h*19/100,w*72/100,h*83/100);
            dc.FillSolidRect(pcb, RGB(62,113,100)); dc.Draw3dRect(pcb, RGB(139,183,169), RGB(139,183,169));
            CRect chip(w*39/100,h*28/100,w*61/100,h*76/100); dc.FillSolidRect(chip, RGB(24,35,46));
            if (camera)
            {
                const int side=(std::min)(chip.Width(),chip.Height()); CRect lens(w/2-side/2,h/2-side/2,w/2+side/2,h/2+side/2);
                CBrush lensBrush(RGB(23,34,48)); CPen lensPen(PS_SOLID,4,RGB(145,170,182));
                auto b=dc.SelectObject(&lensBrush); auto p=dc.SelectObject(&lensPen); dc.Ellipse(lens); lens.DeflateRect(side/4,side/4); dc.Ellipse(lens);
                dc.SelectObject(b); dc.SelectObject(p);
            }
            else
            {
                for (int i=0;i<8;++i) { int y=chip.top+(i+1)*chip.Height()/9; dc.FillSolidRect(chip.left-9,y,9,4,RGB(207,221,225)); dc.FillSolidRect(chip.right,y,9,4,RGB(207,221,225)); }
                Hmi::Label(dc,L"MCP3008",chip,smallFont,RGB(205,219,226),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
            }
        }
        else
        {
            dc.FillSolidRect(w/8,h*54/100,w*3/4,h/5,RGB(105,133,144));
            for(int i=0;i<8;++i) if (!(status==L"DEFECT" && i==3)) dc.FillSolidRect(w/6+i*w/12,h*43/100,(std::max)(4,w/30),h/9,RGB(213,228,230));
            if(status==L"DEFECT") { CRect defect(w*39/100,h*33/100,w*51/100,h*65/100); dc.Draw3dRect(defect,Hmi::Red,Hmi::Red); defect.InflateRect(1,1); dc.Draw3dRect(defect,Hmi::Red,Hmi::Red); }
        }
    }
    CString viewName=view==L"TOP"?L"상부 · YOLO":view==L"LEFT"?L"좌측 · OpenCV":L"우측 · OpenCV";
    Hmi::Label(dc,viewName,CRect(9,4,w*65/100,26),smallFont,RGB(220,233,242));
    CString result=na?L"N/A":error?L"오류":pending?L"대기":status==L"PASS"?L"정상":L"불량";
    Hmi::Label(dc,result,CRect(w*65/100,4,w-8,26),title,status==L"DEFECT"||error?RGB(255,153,160):na||pending?RGB(183,198,214):RGB(112,229,174),DT_RIGHT|DT_VCENTER|DT_SINGLELINE);
    const CString note = !m_image.IsNull() ? L"검사 정지 이미지" : m_demo && !pending && !na && !error ? L"시연 도식 · 실제 촬영 이미지 아님" : L"";
    Hmi::Label(dc,note,CRect(5,h-22,w-5,h-2),smallFont,RGB(158,182,197),DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    target.BitBlt(0,0,w,h,&dc,0,0,SRCCOPY); dc.SelectObject(oldBitmap);
}

BEGIN_MESSAGE_MAP(CHmiApiImage, CStatic)
    ON_WM_PAINT()
    ON_MESSAGE(WM_PRINTCLIENT, &CHmiApiImage::OnPrintClient)
    ON_WM_ERASEBKGND()
END_MESSAGE_MAP()
BOOL CHmiApiImage::OnEraseBkgnd(CDC*) { return TRUE; }
void CHmiApiImage::OnPaint() { CPaintDC dc(this); DrawCanvas(dc); }
LRESULT CHmiApiImage::OnPrintClient(WPARAM w, LPARAM)
{
    CDC dc; dc.Attach(reinterpret_cast<HDC>(w)); DrawCanvas(dc); dc.Detach(); return 0;
}
void CHmiApiImage::SetInspection(const ApiInspectionSnapshot* snapshot, const ApiCameraResult* camera,
    std::uint64_t sequence, bool stale)
{
    const bool valid = snapshot && !snapshot->inspectionId.IsEmpty() && camera && camera->role == channel;
    const CString id = valid ? snapshot->inspectionId : CString();
    const CString status = valid ? camera->status : CString();
    const CString imageState = valid ? camera->imageState : CString();
    const CString url = valid ? camera->imageUrl : CString();
    const bool demo = valid && snapshot->dataSource == L"DEMO";
    const bool local = valid && snapshot->dataSource == L"LOCAL_INSPECTION";
    const bool permitted = valid && !stale && status != L"PENDING" && status != L"NOT_REQUIRED"
        && status != L"ERROR" && (local || !url.IsEmpty()) && imageState == L"READY";
    const auto bytes = permitted ? camera->imageBytes : nullptr;
    CString notice;
    if (!valid) notice = L"검사 결과 수신 대기";
    else if (stale) notice = L"최신 정보 확인 불가 · 이전 이미지 숨김";
    else if (status == L"NOT_REQUIRED") notice = L"해당 없음 (N/A)";
    else if (status == L"PENDING") notice = L"검사 대기";
    else if (status == L"ERROR") notice = L"검사 실행 오류 · 이미지 표시 안 함";
    else if ((!local && url.IsEmpty()) || imageState == L"NONE" || imageState == L"MISSING") notice = L"이미지 없음";
    else if (imageState == L"ERROR") notice = L"이미지 수신 실패";
    else if (!bytes || bytes->empty()) notice = local ? L"검사 이미지 대기" : L"이미지 다운로드 대기";

    const bool changed = m_inspectionId != id || m_requestSequence != sequence || m_bytes != bytes
        || m_status != status || m_imageState != imageState || m_imageUrl != url
        || m_demo != demo || m_stale != stale || m_local != local;
    if (changed)
    {
        // Reset before decoding so another product's photograph cannot survive a
        // missing/invalid/new channel response, even when an URL is reused.
        m_image.Destroy(); m_decodeError.Empty(); m_bytes = bytes;
        m_inspectionId = id; m_requestSequence = sequence; m_status = status;
        m_imageState = imageState; m_imageUrl = url; m_demo = demo; m_stale = stale; m_local = local;
        if (bytes && !bytes->empty())
        {
            const size_t size = bytes->size();
            const BYTE* source = bytes->data();
            const bool bmp = size >= 2 && source[0] == 'B' && source[1] == 'M';
            const BYTE pngSignature[] = {137, 80, 78, 71, 13, 10, 26, 10};
            const bool png = size >= sizeof(pngSignature) && memcmp(source, pngSignature, sizeof(pngSignature)) == 0;
            const bool jpg = size >= 3 && source[0] == 0xff && source[1] == 0xd8 && source[2] == 0xff;
            if (size > 24u * 1024u * 1024u || (!bmp && !png && !jpg))
                m_decodeError = L"지원하지 않거나 크기가 초과된 이미지";
            else
            {
                HGLOBAL memory = GlobalAlloc(GMEM_MOVEABLE, size);
                if (memory)
                {
                    void* target = GlobalLock(memory);
                    if (target)
                    {
                        memcpy(target, source, size); GlobalUnlock(memory);
                        IStream* stream = nullptr;
                        if (SUCCEEDED(CreateStreamOnHGlobal(memory, TRUE, &stream)))
                        {
                            const HRESULT loaded = m_image.Load(stream);
                            stream->Release(); // Releases the owned HGLOBAL too.
                            if (FAILED(loaded) || m_image.IsNull() || m_image.GetWidth() <= 0 || m_image.GetHeight() <= 0
                                || m_image.GetWidth() > 16384 || m_image.GetHeight() > 16384
                                || static_cast<long long>(m_image.GetWidth()) * m_image.GetHeight() > 40000000)
                            {
                                m_image.Destroy(); m_decodeError = L"이미지 디코딩 실패";
                            }
                        }
                        else { GlobalFree(memory); m_decodeError = L"이미지 스트림 생성 실패"; }
                    }
                    else { GlobalFree(memory); m_decodeError = L"이미지 메모리 처리 실패"; }
                }
                else m_decodeError = L"이미지 메모리 부족";
            }
        }
    }
    if (!m_decodeError.IsEmpty()) notice = m_decodeError;
    if (changed || m_notice != notice) { m_notice = notice; Invalidate(FALSE); }
}
void CHmiApiImage::DrawCanvas(CDC& target)
{
    CRect bounds; GetClientRect(bounds); if (bounds.IsRectEmpty()) return;
    CDC dc; dc.CreateCompatibleDC(&target); CBitmap bitmap;
    bitmap.CreateCompatibleBitmap(&target, bounds.Width(), bounds.Height()); auto old = dc.SelectObject(&bitmap);
    dc.FillSolidRect(bounds, Hmi::Video);
    CFont smallFont, normal; Hmi::Font(smallFont, 8); Hmi::Font(normal, 10, true);
    if (!m_image.IsNull())
    {
        const double scale = (std::max)(0.01, (std::min)(bounds.Width() / static_cast<double>(m_image.GetWidth()),
            bounds.Height() / static_cast<double>(m_image.GetHeight())));
        const int width = static_cast<int>(m_image.GetWidth() * scale), height = static_cast<int>(m_image.GetHeight() * scale);
        const int x = (bounds.Width() - width) / 2, y = (bounds.Height() - height) / 2;
        const int mode = dc.SetStretchBltMode(HALFTONE); m_image.Draw(dc, x, y, width, height); dc.SetStretchBltMode(mode);
    }
    if (!m_notice.IsEmpty())
        Hmi::Label(dc, m_notice, CRect(12, bounds.Height() / 3, bounds.right - 12, bounds.Height() * 2 / 3),
            normal, RGB(201, 214, 228), DT_CENTER | DT_VCENTER | DT_WORDBREAK);
    if (m_demo || m_stale)
        Hmi::Label(dc, m_demo ? L"시험" : L"마지막 결과", CRect(8, 7, bounds.right - 8, 29),
            smallFont, RGB(242, 202, 125), DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    target.BitBlt(0, 0, bounds.Width(), bounds.Height(), &dc, 0, 0, SRCCOPY); dc.SelectObject(old);
}

CHmiPage::CHmiPage(UINT id,CDataManager& d,CCommandManager& c,CWnd* p)
    : CDialogEx(id,p),m_data(d),m_commands(c),m_white(Hmi::Panel),m_background(Hmi::Bg) {}
BEGIN_MESSAGE_MAP(CHmiPage,CDialogEx)
    ON_WM_PAINT()
    ON_MESSAGE(WM_PRINTCLIENT, &CHmiPage::OnPrintClient)
    ON_WM_SIZE()
    ON_WM_ERASEBKGND()
    ON_WM_CTLCOLOR()
END_MESSAGE_MAP()
BOOL CHmiPage::OnInitDialog()
{
    CDialogEx::OnInitDialog(); ModifyStyle(0,WS_CLIPCHILDREN|WS_CLIPSIBLINGS);
    Build(); Arrange(); Refresh(); return TRUE;
}
CHmiPage::Widget& CHmiPage::Register(std::unique_ptr<CWnd> w,CRect r,int points,bool bold)
{
    auto meta=std::make_unique<Widget>(); meta->window=std::move(w); meta->rect=r;
    meta->points=points; meta->bold=bold; meta->font=std::make_unique<CFont>();
    Hmi::Font(*meta->font,points,bold); meta->window->SetFont(meta->font.get());
    m_widgets.push_back(std::move(meta)); return *m_widgets.back();
}
CStatic& CHmiPage::Text(UINT id,const CString& s,CRect r,int pt,COLORREF color,bool bold)
{
    auto w=std::make_unique<CStatic>(); w->Create(s,WS_CHILD|WS_VISIBLE|SS_LEFT|SS_NOPREFIX,r,this,id);
    auto& meta=Register(std::move(w),r,pt,bold); meta.color=color; return *static_cast<CStatic*>(meta.window.get());
}
CHmiButton& CHmiPage::Button(UINT id,const CString& s,CRect r,Hmi::Tone tone)
{
    auto w=std::make_unique<CHmiButton>(); w->tone=tone; w->Create(s,WS_CHILD|WS_VISIBLE|WS_TABSTOP|BS_OWNERDRAW,r,this,id);
    auto& meta=Register(std::move(w),r,10,true); return *static_cast<CHmiButton*>(meta.window.get());
}
CListCtrl& CHmiPage::List(UINT id,CRect r,const std::vector<std::pair<CString,int>>& columns)
{
    auto w=std::make_unique<CListCtrl>(); w->Create(WS_CHILD|WS_VISIBLE|WS_TABSTOP|LVS_REPORT|LVS_SINGLESEL|LVS_SHOWSELALWAYS,r,this,id);
    w->SetExtendedStyle(LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER); w->SetBkColor(Hmi::Panel); w->SetTextBkColor(Hmi::Panel); w->SetTextColor(Hmi::Ink);
    for(size_t i=0;i<columns.size();++i) w->InsertColumn(static_cast<int>(i),columns[i].first,LVCFMT_LEFT,columns[i].second);
    auto& meta=Register(std::move(w),r,9); for(const auto& col:columns) meta.columns.push_back(col.second);
    return *static_cast<CListCtrl*>(meta.window.get());
}
CEdit& CHmiPage::Edit(UINT id,CRect r,bool multiline)
{
    auto w=std::make_unique<CEdit>(); DWORD style=WS_CHILD|WS_VISIBLE|WS_TABSTOP|WS_BORDER;
    style|=multiline?ES_MULTILINE|ES_AUTOVSCROLL|ES_WANTRETURN|WS_VSCROLL:ES_AUTOHSCROLL;
    w->Create(style,r,this,id); auto& meta=Register(std::move(w),r); return *static_cast<CEdit*>(meta.window.get());
}
CComboBox& CHmiPage::Combo(UINT id,CRect r)
{
    auto w=std::make_unique<CComboBox>(); w->Create(WS_CHILD|WS_VISIBLE|WS_TABSTOP|CBS_DROPDOWNLIST|WS_VSCROLL,r,this,id);
    auto& meta=Register(std::move(w),r); return *static_cast<CComboBox*>(meta.window.get());
}
CHmiInspectionView& CHmiPage::Image(UINT id,CRect r,const CString& v)
{
    auto w=std::make_unique<CHmiInspectionView>(); w->view=v;
    w->Create(L"",WS_CHILD|WS_VISIBLE|SS_NOTIFY,r,this,id);
    auto& meta=Register(std::move(w),r); return *static_cast<CHmiInspectionView*>(meta.window.get());
}
CHmiLiveView& CHmiPage::LiveImage(UINT id, CRect r, const CString& channel)
{
    auto window = std::make_unique<CHmiLiveView>(); window->channel = channel;
    window->Create(L"", WS_CHILD | WS_VISIBLE | SS_NOTIFY, r, this, id);
    auto& widget = Register(std::move(window), r);
    return *static_cast<CHmiLiveView*>(widget.window.get());
}
CHmiApiImage& CHmiPage::ApiImage(UINT id, CRect r, const CString& channel)
{
    auto window = std::make_unique<CHmiApiImage>(); window->channel = channel;
    window->Create(L"", WS_CHILD | WS_VISIBLE | SS_NOTIFY, r, this, id);
    auto& widget = Register(std::move(window), r);
    return *static_cast<CHmiApiImage*>(widget.window.get());
}
void CHmiPage::Panel(CRect r,const CString& title,const CString& source) { m_decorations.push_back({r,title,source,Hmi::Tone::Neutral,false}); }
void CHmiPage::Note(CRect r,const CString& text,Hmi::Tone t) { m_decorations.push_back({r,text,L"",t,true}); }
CWnd* CHmiPage::Control(UINT id) { return GetDlgItem(id); }
void CHmiPage::SetText(UINT id,const CString& s) { auto w=Control(id); if(w) { CString old; w->GetWindowText(old); if(old!=s) w->SetWindowText(s); } }
void CHmiPage::Enable(UINT id,bool value) { auto w=Control(id); if(w && !!w->IsWindowEnabled()!=value) w->EnableWindow(value); }
void CHmiPage::SetTone(UINT id,Hmi::Tone tone)
{
    for(auto& w:m_widgets) if(w->window->GetDlgCtrlID()==static_cast<int>(id))
    {
        if(auto button=dynamic_cast<CHmiButton*>(w->window.get())) { if(button->tone!=tone){button->tone=tone;button->Invalidate(FALSE);} }
        else if(!w->tinted||w->tone!=tone) { w->tinted=true;w->tone=tone;w->color=Hmi::Foreground(tone);w->brush.DeleteObject();w->brush.CreateSolidBrush(Hmi::Background(tone));w->window->Invalidate(); }
        break;
    }
}
void CHmiPage::Repaint() { Invalidate(FALSE); }
void CHmiPage::Arrange()
{
    CRect r; GetClientRect(r); if(r.Width()<1||r.Height()<1) return;
    const CSize layout = LayoutSize();
    const double sx=r.Width()/static_cast<double>(layout.cx),sy=r.Height()/static_cast<double>(layout.cy);
    const double scale=(std::max)(0.9,(std::min)(1.0,(std::min)(sx,sy)));
    for(auto& w:m_widgets)
    {
        CRect target(static_cast<int>(w->rect.left*sx),static_cast<int>(w->rect.top*sy),static_cast<int>(w->rect.right*sx),static_cast<int>(w->rect.bottom*sy));
        w->window->MoveWindow(target,FALSE); Hmi::Font(*w->font,(std::max)(7.5,w->points*scale),w->bold); w->window->SetFont(w->font.get(),FALSE);
        if(!w->columns.empty()) for(size_t i=0;i<w->columns.size();++i) static_cast<CListCtrl*>(w->window.get())->SetColumnWidth(static_cast<int>(i),static_cast<int>(w->columns[i]*sx));
    }
    RedrawWindow(nullptr,nullptr,RDW_INVALIDATE|RDW_ALLCHILDREN);
}
void CHmiPage::OnSize(UINT t,int x,int y) { CDialogEx::OnSize(t,x,y); if(GetSafeHwnd()) Arrange(); }
BOOL CHmiPage::OnEraseBkgnd(CDC*) { return TRUE; }
HBRUSH CHmiPage::OnCtlColor(CDC* dc,CWnd* wnd,UINT type)
{
    CDialogEx::OnCtlColor(dc,wnd,type); dc->SetTextColor(Hmi::Ink); dc->SetBkColor(Hmi::Panel);
    for(auto& w:m_widgets) if(w->window->GetSafeHwnd()==wnd->GetSafeHwnd())
    {
        if (!w->tinted && type == CTLCOLOR_STATIC)
        {
            bool insidePanel = false;
            for (const auto& decoration : m_decorations)
                if (decoration.rect.PtInRect(w->rect.CenterPoint())) { insidePanel = true; break; }
            if (!insidePanel)
            {
                dc->SetTextColor(w->color); dc->SetBkColor(Hmi::Bg);
                return static_cast<HBRUSH>(m_background.GetSafeHandle());
            }
        }
        dc->SetTextColor(w->color); dc->SetBkColor(w->tinted?Hmi::Background(w->tone):Hmi::Panel);
        return w->tinted?static_cast<HBRUSH>(w->brush.GetSafeHandle()):static_cast<HBRUSH>(m_white.GetSafeHandle());
    }
    return static_cast<HBRUSH>(m_white.GetSafeHandle());
}
void CHmiPage::OnPaint() { CPaintDC dc(this); DrawCanvas(dc); }
LRESULT CHmiPage::OnPrintClient(WPARAM w, LPARAM) { CDC dc; dc.Attach(reinterpret_cast<HDC>(w)); DrawCanvas(dc); dc.Detach(); return 0; }
void CHmiPage::DrawCanvas(CDC& target)
{ CRect rc;GetClientRect(rc);if(rc.IsRectEmpty())return;
    CDC dc;dc.CreateCompatibleDC(&target);CBitmap bitmap;bitmap.CreateCompatibleBitmap(&target,rc.Width(),rc.Height());auto old=dc.SelectObject(&bitmap);
    const CSize layout=LayoutSize();
    dc.FillSolidRect(rc,Hmi::Bg); double sx=rc.Width()/static_cast<double>(layout.cx),sy=rc.Height()/static_cast<double>(layout.cy);
    const double scale=(std::max)(0.9,(std::min)(1.0,(std::min)(sx,sy)));
    CFont title,smallFont;Hmi::Font(title,9.5*scale,true);Hmi::Font(smallFont,8.5*scale);
    for(const auto& panel:m_decorations)
    {
        CRect r(static_cast<int>(panel.rect.left*sx),static_cast<int>(panel.rect.top*sy),static_cast<int>(panel.rect.right*sx),static_cast<int>(panel.rect.bottom*sy));
        dc.FillSolidRect(r,panel.note?Hmi::Background(panel.tone):Hmi::Panel);dc.Draw3dRect(r,Hmi::Line,Hmi::Line);
        if(panel.note) { r.DeflateRect(static_cast<int>(10*sx),static_cast<int>(6*sy));Hmi::Label(dc,panel.title,r,smallFont,Hmi::Foreground(panel.tone),DT_LEFT|DT_TOP|DT_WORDBREAK); }
        else
        {
            CRect header=r;header.bottom=header.top+static_cast<int>(38*sy);dc.FillSolidRect(header,RGB(248,250,252));
            dc.FillSolidRect(header.left,header.bottom-1,header.Width(),1,Hmi::Line);header.DeflateRect(static_cast<int>(12*sx),0);
            CRect left=header;left.right=left.left+static_cast<int>(header.Width()*.65);Hmi::Label(dc,panel.title,left,title,Hmi::Ink);
            CRect right=header;right.left=left.right;Hmi::Label(dc,panel.source,right,smallFont,Hmi::Muted,DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_END_ELLIPSIS);
        }
    }
    target.BitBlt(0,0,rc.Width(),rc.Height(),&dc,0,0,SRCCOPY);dc.SelectObject(old);
}



