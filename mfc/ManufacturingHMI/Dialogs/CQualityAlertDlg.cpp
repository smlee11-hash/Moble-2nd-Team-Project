#include "pch.h"
#include "CQualityAlertDlg.h"

namespace {
CString LevelLabel(QualityLevel level)
{
    switch(level) {
    case QualityLevel::Caution:return L"주의";
    case QualityLevel::InspectionRequested:return L"점검 요청";
    case QualityLevel::Normal:return L"정상";
    case QualityLevel::Collecting:return L"수집 중";
    default:return L"수신 대기";
    }
}
}
BEGIN_MESSAGE_MAP(CQualityAlertDlg,CDialogEx)
    ON_WM_CLOSE()
    ON_WM_ERASEBKGND()
    ON_WM_CTLCOLOR()
    ON_MESSAGE(WM_PRINTCLIENT,&CQualityAlertDlg::OnPrintClient)
    ON_BN_CLICKED(IDC_QUALITY_ACK,&CQualityAlertDlg::OnAcknowledge)
    ON_BN_CLICKED(IDC_QUALITY_CLOSE,&CQualityAlertDlg::OnCancel)
    ON_NOTIFY(LVN_ITEMCHANGED,IDC_QUALITY_LIST,&CQualityAlertDlg::OnSelection)
END_MESSAGE_MAP()
CQualityAlertDlg::CQualityAlertDlg(CQualityMonitor& quality,CWnd* owner)
    : CDialogEx(IDD_QUALITY_ALERT_DLG,owner),m_quality(quality),m_owner(owner) {}
BOOL CQualityAlertDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();
    m_list.SubclassDlgItem(IDC_QUALITY_LIST,this);
    m_list.SetExtendedStyle(LVS_EX_FULLROWSELECT|LVS_EX_DOUBLEBUFFER);
    const wchar_t* columns[]={L"불량 유형",L"불량률",L"유효 검사",L"알림",L"확인",L"현재 상태"};
    const int widths[]={138,90,104,114,86,140};
    for(int i=0;i<6;++i)m_list.InsertColumn(i,columns[i],LVCFMT_LEFT,widths[i]);
    Refresh();return TRUE;
}
void CQualityAlertDlg::Open(bool activate)
{
    if(!GetSafeHwnd() && !Create(IDD_QUALITY_ALERT_DLG,m_owner))return;
    Refresh();
    if(activate) {CenterWindow(m_owner);ShowWindow(SW_SHOW);SetForegroundWindow();}
}
void CQualityAlertDlg::ShowNotice(const QualityNotice& notice,bool activate)
{
    m_selected=notice.id;
    Open(activate);
}
void CQualityAlertDlg::Refresh()
{
    if(!GetSafeHwnd() || !m_list.GetSafeHwnd())return;
    const auto& records=m_quality.Records();
    m_rebuilding=true;m_list.SetRedraw(FALSE);m_list.DeleteAllItems();
    int row=0,selection=-1;
    const QualityNotice* chosen=nullptr;
    for(const auto& notice:records) {
        const int item=m_list.InsertItem(row,notice.label);
        CString rate,count;rate.Format(L"%.1f%%",notice.rate);count.Format(L"%llu",notice.validCount);
        m_list.SetItemText(item,1,rate);m_list.SetItemText(item,2,count);
        m_list.SetItemText(item,3,LevelLabel(notice.level));
        m_list.SetItemText(item,4,notice.acknowledged?L"확인":L"미확인");
        CString state=notice.recovered?L"정상 회복":notice.superseded?L"상위 알림 발생":L"점검 필요";
        for(const auto& card:m_quality.Cards())
            if(card.code==notice.code && card.level==QualityLevel::Unavailable)state=L"최신 확인 불가";
        m_list.SetItemText(item,5,state);
        m_list.SetItemData(item,static_cast<DWORD_PTR>(notice.id));
        if(notice.id==m_selected){selection=row;chosen=&notice;}
        ++row;
    }
    if(selection>=0)m_list.SetItemState(selection,LVIS_SELECTED|LVIS_FOCUSED,LVIS_SELECTED|LVIS_FOCUSED);
    m_list.SetRedraw(TRUE);m_list.Invalidate(FALSE);m_rebuilding=false;
    CString title=L"품질 알림 없음",detail;
    if(chosen) {
        title=chosen->label+L" · "+LevelLabel(chosen->level);
        detail.Format(L"최근 60분  |  유효 검사 %llu개 / 불량 %llu개  |  불량률 %.1f%%",
            chosen->validCount,chosen->defectCount,chosen->rate);
        if(chosen->recovered)detail+=L"\r\n최근 집계에서 정상으로 회복되었습니다.";
        else detail+=chosen->level==QualityLevel::InspectionRequested
            ? L"\r\n해당 검사 항목과 제품 상태를 점검해 주세요."
            : L"\r\n해당 검사 항목의 불량 증가 여부를 확인해 주세요.";
    } else if(!m_quality.HasSummary())detail=L"품질 집계 수신 대기";
    else detail=L"최근 60분 집계 · 유형별 유효 검사 100개 이상부터 판정";
    SetDlgItemText(IDC_QUALITY_TITLE,title);SetDlgItemText(IDC_QUALITY_DETAIL,detail);
    GetDlgItem(IDC_QUALITY_ACK)->EnableWindow(chosen && !chosen->acknowledged);
}
void CQualityAlertDlg::OnSelection(NMHDR* header,LRESULT* result)
{
    *result=0;if(m_rebuilding)return;
    const auto* change=reinterpret_cast<NMLISTVIEW*>(header);
    if(!(change->uChanged&LVIF_STATE))return;
    const int row=m_list.GetNextItem(-1,LVNI_SELECTED);
    if(row>=0)m_selected=static_cast<std::uint64_t>(m_list.GetItemData(row));
    Refresh();
}
void CQualityAlertDlg::OnAcknowledge()
{
    if(m_selected)m_quality.Acknowledge(m_selected);
    Refresh();
}
void CQualityAlertDlg::OnCancel(){ShowWindow(SW_HIDE);}
void CQualityAlertDlg::OnClose(){OnCancel();}
BOOL CQualityAlertDlg::OnEraseBkgnd(CDC* dc)
{
    CRect client;GetClientRect(client);dc->FillSolidRect(client,RGB(241,244,248));return TRUE;
}
LRESULT CQualityAlertDlg::OnPrintClient(WPARAM w,LPARAM)
{
    CDC dc;dc.Attach(reinterpret_cast<HDC>(w));OnEraseBkgnd(&dc);dc.Detach();return 0;
}
HBRUSH CQualityAlertDlg::OnCtlColor(CDC* dc,CWnd* control,UINT type)
{
    const auto brush=CDialogEx::OnCtlColor(dc,control,type);
    if(type==CTLCOLOR_STATIC || type==CTLCOLOR_DLG) {
        dc->SetBkColor(RGB(241,244,248));dc->SetTextColor(RGB(36,51,72));
        return static_cast<HBRUSH>(m_background.GetSafeHandle());
    }
    return brush;
}
