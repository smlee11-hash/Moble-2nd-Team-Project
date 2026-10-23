#include "pch.h"
#include "ManufacturingHMIDlg.h"
#include "Dialogs/CMonitoringDlg.h"
#include "Dialogs/CConfigDlg.h"
#include "EnvironmentMonitoring/CEnvironmentDlg.h"
#include <algorithm>
#include <string>

namespace
{
void UpdateText(CWnd& control, const CString& value)
{
    CString previous; control.GetWindowText(previous);
    if (previous != value) control.SetWindowText(value);
}
CString MachineLabel(const MachineStatus& machine)
{
    if (!machine.connected || !machine.fresh) return L"상태 확인 불가";
    if (machine.faultCode || machine.state == L"FAULT") return L"FAULT";
    if (machine.state == L"RUNNING") return L"운전 중";
    if (machine.state == L"STOPPED") return L"정지";
    if (machine.state == L"IDLE" || machine.state == L"READY") return L"대기";
    if(machine.state==L"STOP_PENDING")return L"정지 요청 중";
    const CString phase=ProcessLabel(machine.state);
    return phase==machine.state ? CString(L"상태 확인 필요") : phase;
}
CString CameraLabel(const CDataManager& data, const CString& channel)
{
    const auto* camera = data.Camera(channel);
    if (camera && camera->demo) return L"시연 (미연결)";
    if (!camera || !camera->connected) return L"미연결";
    return data.CameraFresh(channel, GetTickCount64()) ? L"수신 중" : L"수신 대기";
}
int SidebarWidth(int width) { return width >= 1500 ? 204 : 178; }
int ContentPadding(int width) { return width >= 1500 ? 27 : 19; }
}

BEGIN_MESSAGE_MAP(CManufacturingHMIDlg, CDialogEx)
    ON_MESSAGE(WM_APP+46,&CManufacturingHMIDlg::OnOperatorAction)
    ON_WM_PAINT()
    ON_MESSAGE(WM_PRINTCLIENT, &CManufacturingHMIDlg::OnPrintClient)
    ON_WM_ERASEBKGND()
    ON_WM_CTLCOLOR()
    ON_WM_SIZE()
    ON_WM_GETMINMAXINFO()
    ON_WM_TIMER()
    ON_WM_DESTROY()
    ON_CONTROL_RANGE(BN_CLICKED, IDC_NAV_OPERATION, IDC_NAV_ENVIRONMENT, &CManufacturingHMIDlg::OnNavigate)
    ON_BN_CLICKED(IDC_HMI_START, &CManufacturingHMIDlg::OnStart)
    ON_BN_CLICKED(IDC_HMI_STOP, &CManufacturingHMIDlg::OnStop)
    ON_MESSAGE(WM_APP + 40, &CManufacturingHMIDlg::OnDataChanged)
    ON_MESSAGE(WM_APP + 42, &CManufacturingHMIDlg::OnApiReadRequested)
    ON_MESSAGE(WM_APP + 43, &CManufacturingHMIDlg::OnApiReadStopped)
    ON_MESSAGE(WM_APP + 44, &CManufacturingHMIDlg::OnCameraPreviewRequested)
    ON_MESSAGE(WM_APP + 45, &CManufacturingHMIDlg::OnQualityDetailsRequested)
END_MESSAGE_MAP()

CManufacturingHMIDlg::CManufacturingHMIDlg(CWnd* parent, bool preview)
    : CDialogEx(IDD, parent), m_preview(preview), m_commands(m_data),
      m_navyBrush(Hmi::Navy), m_headerBrush(Hmi::Header), m_whiteBrush(Hmi::Panel),
      m_toolbarBrush(Hmi::Toolbar), m_backgroundBrush(Hmi::Bg)
{
}

BOOL CManufacturingHMIDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog(); ModifyStyle(0, WS_CLIPCHILDREN);
    m_apiReader = std::make_unique<CInspectionReader>();
    m_inspectionWorker = std::make_unique<CInspectionWorker>();
    if(m_inspectionHandler) m_inspectionWorker->SetHandler(m_inspectionHandler,m_inspectionTimeoutMs);
    m_cameraPreview = std::make_unique<CCameraPreviewDlg>(m_data, this);
    m_cameraPreview->SetFrameInbox(m_liveFrames);
    m_qualityDialog = std::make_unique<CQualityAlertDlg>(m_data.quality, this);
    if(!m_preview){const CString saved=AfxGetApp()->GetProfileString(L"InspectionServer",L"Url",L"");CString error;
        if(CApiClient::ValidateBaseUrl(saved,error))m_data.serverBaseUrl=saved;}
    m_icon = AfxGetApp()->LoadIcon(IDR_MAINFRAME); SetIcon(m_icon, TRUE); SetIcon(m_icon, FALSE);
    // Subclass the real resource controls; do not create duplicates over them.
    m_navigation[0].SubclassDlgItem(IDC_NAV_OPERATION, this);
    m_navigation[1].SubclassDlgItem(IDC_NAV_SETTINGS, this);
    m_navigation[2].SubclassDlgItem(IDC_NAV_ENVIRONMENT, this);
    for (auto& button : m_navigation) button.navigation = true;
    m_start.SubclassDlgItem(IDC_HMI_START, this); m_start.tone = Hmi::Tone::Green;
    m_stop.SubclassDlgItem(IDC_HMI_STOP, this); m_stop.tone = Hmi::Tone::Red; m_stop.outlined = true;
    const std::pair<CStatic*, UINT> labels[] = {
        {&m_mark, IDC_HMI_BRAND}, {&m_title, IDC_HMI_TITLE}, {&m_subtitle, IDC_HMI_SUBTITLE},
        {&m_jobLabel, IDC_HMI_JOB_LABEL}, {&m_jobValue, IDC_HMI_JOB_VALUE},
        {&m_recipeLabel, IDC_HMI_PRODUCT_LABEL}, {&m_recipeValue, IDC_HMI_PRODUCT_VALUE},
        {&m_demo, IDC_HMI_CONNECTION_NOTICE}, {&m_pageTitle, IDC_HMI_PAGE_TITLE},
        {&m_pageDescription, IDC_HMI_PAGE_DESCRIPTION}, {&m_sideState, IDC_HMI_SIDE_STATE},
        {&m_sideNotice, IDC_HMI_SIDE_NOTICE}, {&m_footer, IDC_HMI_FOOTER},
        {&m_clock, IDC_HMI_CLOCK}, {&m_clockLabel, IDC_HMI_CLOCK_LABEL}
    };
    for (const auto& label : labels) label.first->SubclassDlgItem(label.second, this);
    for (auto* hidden : { &m_jobLabel, &m_jobValue, &m_recipeLabel, &m_recipeValue,
        &m_demo, &m_pageDescription, &m_sideState, &m_sideNotice, &m_footer })
        hidden->ShowWindow(SW_HIDE);
    for (int i = 0; i < 6; ++i)
    {
        m_statusLabels[i].SubclassDlgItem(IDC_HMI_STATUS_LABEL_FIRST + i, this);
        m_statusValues[i].SubclassDlgItem(IDC_HMI_STATUS_VALUE_FIRST + i, this);
    }
    m_pages[0] = std::make_unique<CMonitoringDlg>(m_data, m_commands, this);
    m_pages[1] = std::make_unique<CConfigDlg>(m_data, m_commands, this);
    m_pages[2] = std::make_unique<CEnvironmentDlg>(m_data, m_commands, this);
    const UINT templates[] = { IDD_MONITORING_DLG, IDD_CONFIG_DLG, IDD_ENVIRONMENT_DLG };
    for (int i = 0; i < 3; ++i)
        if (!m_pages[i]->Create(templates[i], this))
        {
            AfxMessageBox(L"화면 리소스를 생성하지 못했습니다."); EndDialog(IDCANCEL); return FALSE;
        }
    m_ready = true;
    SetWindowPos(nullptr, 0, 0, 1600, 900, SWP_NOMOVE | SWP_NOZORDER);
    CenterWindow(); Arrange(); SwitchPage(0);
    if (!m_preview) { SetTimer(1, 100, nullptr); PostMessage(WM_SYSCOMMAND, SC_MAXIMIZE); }
    return TRUE;
}

void CManufacturingHMIDlg::Arrange()
{
    if (!m_ready) return;
    CRect client; GetClientRect(client);
    const int width = client.Width(), height = client.Height();
    if (width <= 0 || height <= 0) return;
    const int side = SidebarWidth(width), padding = ContentPadding(width);
    const int left = side + padding, right = width - padding;
    Hmi::Font(m_titleFont, 12.5, true); Hmi::Font(m_font, 9);
    Hmi::Font(m_boldFont, 9, true); Hmi::Font(m_captionFont, 8);
    auto place = [](CWnd& window, int l, int t, int r, int b, CFont& font)
    { window.MoveWindow(l, t, (std::max)(1, r-l), (std::max)(1, b-t), FALSE); window.SetFont(&font, FALSE); };
    place(m_mark, 18, 20, side-12, 43, m_boldFont);
    place(m_subtitle, 18, 47, side-12, 65, m_captionFont);
    place(m_title, left, 19, left + (std::min)(430, (right-left)/3), 50, m_titleFont);
    const int badgeLeft = right + 146, clockLeft = right - 112, productLeft = clockLeft - 182, jobLeft = productLeft - 205;
    place(m_jobLabel, jobLeft, 10, productLeft-12, 28, m_captionFont);
    place(m_jobValue, jobLeft, 31, productLeft-12, 55, m_boldFont);
    place(m_recipeLabel, productLeft, 10, clockLeft-12, 28, m_captionFont);
    place(m_recipeValue, productLeft, 31, clockLeft-12, 55, m_boldFont);
    place(m_clockLabel, clockLeft, 10, right, 28, m_captionFont);
    place(m_clock, clockLeft, 31, right, 55, m_boldFont);
    place(m_demo, badgeLeft, 24, right, 47, m_captionFont);
    for (int i = 0; i < 3; ++i) place(m_navigation[i], 12, 104+i*47, side-12, 144+i*47, m_boldFont);
    place(m_sideState, 18, height-153, side-14, height-128, m_boldFont);
    place(m_sideNotice, 18, height-118, side-14, height-52, m_captionFont);
    place(m_pageTitle, left, 77, left+112, 111, m_boldFont);
    place(m_pageDescription, left+125, 77, right-250, 111, m_captionFont);
    place(m_start, right-230, 77, right-120, 111, m_boldFont);
    place(m_stop, right-110, 77, right, 111, m_boldFont);
    const int cardWidth = (right-left-5*9)/6;
    for (int i = 0; i < 6; ++i)
    {
        const int x=left+i*(cardWidth+9), r=i==5?right:x+cardWidth;
        place(m_statusLabels[i], x+12, 138, r-10, 154, m_captionFont);
        place(m_statusValues[i], x+12, 156, r-10, 178, m_boldFont);
    }
    for(int i=0;i<6;++i) {
        m_statusLabels[i].ShowWindow(m_page==1 ? SW_SHOW : SW_HIDE);
        m_statusValues[i].ShowWindow(m_page==1 ? SW_SHOW : SW_HIDE);
    }
    const int pageTop = m_page==1 ? 198 : 134;
    CRect page(left, pageTop, right, (std::max)(pageTop+1, height-14));
    GetDlgItem(IDC_HMI_PAGE_HOST)->MoveWindow(page);
    for (auto& child : m_pages) child->MoveWindow(page);
    place(m_footer, left, height-30, right, height-8, m_captionFont);
    RedrawWindow(nullptr, nullptr, RDW_INVALIDATE | RDW_ALLCHILDREN);
}

void CManufacturingHMIDlg::Refresh()
{
    if (!m_ready) return;
    const auto& machine=m_data.machine;
    const bool valid=machine.connected && machine.fresh, pending=m_commands.IsPending();
    const bool start=m_data.StartBlockedReason(pending).IsEmpty();
    const bool stop=m_data.CanRequestStop(); // STOP is not gated by pending/fresh/state.
    if (!!m_start.IsWindowEnabled()!=start) m_start.EnableWindow(start);
    if (!!m_stop.IsWindowEnabled()!=stop) m_stop.EnableWindow(stop);
    UpdateText(m_jobLabel, L"조회 검사 ID");
    UpdateText(m_jobValue, m_data.apiInspection ? m_data.apiInspection->inspectionId : CString(L"— (미수신)"));
    UpdateText(m_recipeLabel, m_data.apiInspection ? (m_data.apiInspection->dataSource == L"DEMO" ? L"시험 조회 제품" : L"DB 조회 제품") : L"조회 제품");
    UpdateText(m_recipeValue, m_data.apiInspection ? m_data.DisplayProductType() : CString(L"—"));
    UpdateText(m_demo, L"");
    UpdateText(m_pageTitle, m_page==0 ? L"운전 화면" : m_page==1 ? L"점검 · 설정" : L"환경 모니터링");
    UpdateText(m_pageDescription, L"");
    UpdateText(m_sideState, valid && !m_data.simulation ? L"장비 상태 수신" : L"실제 장비 연결 대기");
    UpdateText(m_sideNotice, L"");
    UpdateText(m_footer, L"");
    SYSTEMTIME time{}; GetLocalTime(&time); CString clock; clock.Format(L"%02u:%02u:%02u",time.wHour,time.wMinute,time.wSecond); UpdateText(m_clock,clock);
    const bool envFresh=m_data.environmentLastReceivedTick!=0 &&
        GetTickCount64()-m_data.environmentLastReceivedTick<=6500;
    CString values[]={MachineLabel(machine),valid?ProcessLabel(machine.processStep):CString(L"확인 불가"),
        valid?(m_data.simulation?CString(L"시연 · 실제 미연결"):CString(L"설비 MCU 수신 중")):(envFresh?CString(L"환경 MCU 수신 중"):CString(L"미연결 / 수신 만료")),
        CameraLabel(m_data,L"TOP"),CameraLabel(m_data,L"LEFT")+L" / "+CameraLabel(m_data,L"RIGHT"),
        m_data.apiResultState==L"STOPPED" ? CString(L"조회 중지") : m_data.apiConnected ? CString(L"서버 연결됨") :
        m_data.apiResultState==L"ERROR" ? (m_data.apiEverConnected ? CString(L"연결 끊김") : CString(L"연결 실패")) :
        m_data.apiPolling ? CString(L"연결 확인 중") : CString(L"미연결")};
    const bool top=m_data.CameraFresh(L"TOP",GetTickCount64()), sides=m_data.CameraFresh(L"LEFT",GetTickCount64())&&m_data.CameraFresh(L"RIGHT",GetTickCount64());
    const Hmi::Tone tones[]={!valid?Hmi::Tone::Amber:machine.faultCode||machine.state==L"FAULT"?Hmi::Tone::Red:Hmi::Tone::Neutral,
        valid?Hmi::Tone::Blue:Hmi::Tone::Amber,(valid&&!m_data.simulation)||envFresh?Hmi::Tone::Green:Hmi::Tone::Amber,
        top?Hmi::Tone::Green:Hmi::Tone::Amber,sides?Hmi::Tone::Green:Hmi::Tone::Amber,m_data.apiConnected&&m_data.apiReadError.IsEmpty()?Hmi::Tone::Green:Hmi::Tone::Amber};
    for(int i=0;i<6;++i)
    {
        UpdateText(m_statusValues[i],values[i]);
        if(m_statusTones[i]!=tones[i]) {m_statusTones[i]=tones[i];m_statusValues[i].Invalidate(FALSE);}
    }
    m_pages[m_page]->Refresh();
}
void CManufacturingHMIDlg::SwitchPage(int page)
{
    if(page<0||page>=3||!m_ready) return;
    m_page=page;
    for(int i=0;i<3;++i) {m_pages[i]->ShowWindow(i==page?SW_SHOW:SW_HIDE);m_navigation[i].selected=i==page;m_navigation[i].Invalidate(FALSE);}
    Arrange();
    Refresh();
}
void CManufacturingHMIDlg::OnNavigate(UINT id) {SwitchPage(static_cast<int>(id-IDC_NAV_OPERATION));}
void CManufacturingHMIDlg::OnStart() {if(m_data.StartBlockedReason(m_commands.IsPending()).IsEmpty())m_commands.Submit(L"AUTO_START");Refresh();}
void CManufacturingHMIDlg::OnStop()
{
    if(m_inspectionWorker) {
        m_inspectionWorker->Cancel(L"운전 정지 요청 · 검사 취소");
        m_data.currentInspection=m_inspectionWorker->State();
    }
    m_commands.Submit(L"AUTO_STOP");Refresh();
}
LRESULT CManufacturingHMIDlg::OnDataChanged(WPARAM,LPARAM) {Refresh();return 0;}
LRESULT CManufacturingHMIDlg::OnCameraPreviewRequested(WPARAM,LPARAM)
{
    if(m_cameraPreview) m_cameraPreview->Open(!m_preview);
    return 0;
}
LRESULT CManufacturingHMIDlg::OnQualityDetailsRequested(WPARAM,LPARAM)
{
    if(m_qualityDialog) m_qualityDialog->Open(!m_preview);
    return 0;
}
void CManufacturingHMIDlg::SetQualitySourceConnection(bool connected,std::uint64_t generation)
{
    m_data.quality.SetSourceConnection(connected,generation);
}
bool CManufacturingHMIDlg::PublishQualitySummary(const QualitySummary& summary,CString& error)
{
    const bool accepted=m_data.quality.Publish(summary,GetTickCount64(),error);
    if(accepted) { PumpQualityNotifications(); Refresh(); }
    return accepted;
}
void CManufacturingHMIDlg::PumpQualityNotifications()
{
    m_data.quality.Expire(GetTickCount64());
    QualityNotice notice;
    while(m_data.quality.TryPop(notice))
        if(m_qualityDialog) m_qualityDialog->ShowNotice(notice,!m_preview);
    if(m_qualityDialog && m_qualityDialog->GetSafeHwnd()) m_qualityDialog->Refresh();
}
LRESULT CManufacturingHMIDlg::OnApiReadRequested(WPARAM, LPARAM)
{
    auto* settings = static_cast<CConfigDlg*>(m_pages[1].get());
    const CString url = settings->ServerUrl();
    CString error;
    if (!CApiClient::ValidateBaseUrl(url, error))
    {
        m_data.apiReadError = error;
        Refresh(); return 0;
    }
    m_data.serverBaseUrl = url;
    // Test windows never read/write the operator's persistent settings.
    if (!m_preview && !AfxGetApp()->WriteProfileString(L"InspectionServer", L"Url", url))
        m_data.Log(L"서버 주소 저장 실패 · 현재 실행에서는 입력 주소로 연결합니다.");
    const auto passage=settings->RequestedPassage();
    if(passage<0){m_data.apiReadError=L"양수 DB 회차 ID 필요";Refresh();return 0;}
    m_data.apiResultPath=passage?CString(L"/api/v1/mfc/inspections/")+std::to_wstring(passage).c_str():CString(CInspectionReader::LatestPath);
    m_data.apiGeneration=passage?m_apiReader->Start(url,passage):m_apiReader->Start(url);
    m_data.apiInspectionSequence = 0;
    m_data.apiRequestSequence = 0; m_data.apiPolling = true;
    m_data.apiConnected = false; m_data.apiInspection.reset(); m_data.apiInspectionStale = false;
    m_data.apiReadError.Empty(); m_data.apiLastResultAt.Empty(); m_data.apiHealthText = L"실제 health 응답 대기";
    m_data.apiResultText = L"최신 검사 결과 수신 대기"; m_data.apiResultState=L"WAITING";
    Refresh(); return 0;
}
LRESULT CManufacturingHMIDlg::OnApiReadStopped(WPARAM, LPARAM)
{
    if (m_apiReader) m_data.apiGeneration = m_apiReader->Stop();
    m_data.apiInspectionSequence = 0;
    m_data.apiPolling = false; m_data.apiConnected = false; m_data.apiRequestBusy = false;
    m_data.apiInspectionStale = m_data.apiInspection != nullptr;
    m_data.apiHealthText = L"조회 중지 · 연결 상태 갱신 안 함";
    m_data.apiResultState=L"STOPPED";
    m_data.apiReadError.Empty(); Refresh(); return 0;
}
void CManufacturingHMIDlg::DrainApiEvents()
{
    if (!m_apiReader) return;
    ApiReadEvent event;
    while (m_apiReader->TryPop(event))
    {
        if (event.generation != m_data.apiGeneration || event.requestSequence < m_data.apiRequestSequence) continue;
        m_data.apiRequestSequence = event.requestSequence;
        if (event.kind == ApiReadEvent::Kind::Health)
        {
            m_data.apiConnected = event.success;
            if(event.success) m_data.apiEverConnected=true;
            m_data.apiHealthText = event.success ? L"health HTTP 200 · API 실행 확인 (DB 준비와 별개)" : event.error;
            if (!event.success) {
                m_data.apiReadError=event.error; m_data.apiInspectionStale=m_data.apiInspection!=nullptr;
                m_data.apiResultState=L"ERROR"; m_data.apiReadHttpStatus=event.httpStatus;
            }
        }
        else if(event.kind==ApiReadEvent::Kind::NoInspection)
        {
            m_data.apiInspection.reset(); m_data.apiInspectionSequence=0;
            m_data.apiInspectionStale=false; m_data.apiReadError.Empty();
            m_data.apiResultState=L"EMPTY"; m_data.apiReadHttpStatus=404; m_data.apiLastResultAt.Empty();
        }
        else if (event.kind == ApiReadEvent::Kind::Failure)
        {
            m_data.apiReadError = event.error;
            m_data.apiInspectionStale = m_data.apiInspection != nullptr;
            m_data.apiResultState=L"ERROR"; m_data.apiReadHttpStatus=event.httpStatus;
        }
        else if (event.inspection && event.success)
        {
            // JSON phase is published before image downloads, clearing all old
            // product images. The Images phase must belong to that same request.
            if (event.kind == ApiReadEvent::Kind::Images &&
                (!m_data.apiInspection || event.requestSequence != m_data.apiInspectionSequence ||
                 m_data.apiInspection->inspectionId != event.inspection->inspectionId)) continue;
            if (event.kind == ApiReadEvent::Kind::Inspection) m_data.apiInspectionSequence = event.requestSequence;
            m_data.apiInspection = event.inspection; m_data.apiInspectionStale = false;
            m_data.apiReadError.Empty(); m_data.apiResultText=L"최신 검사 결과 수신";
            m_data.apiResultState=L"RECEIVED"; m_data.apiReadHttpStatus=200; m_data.apiLastResultAt=NowText();
        }
    }
    m_data.apiRequestBusy = m_apiReader->IsBusy();
}
void CManufacturingHMIDlg::OnTimer(UINT_PTR id) {if(id==1){static_cast<CConfigDlg*>(m_pages[1].get())->PumpSerial();m_liveFrames->DrainTo(m_data);m_commands.Tick(GetTickCount64());PumpInspection();DrainApiEvents();PumpQualityNotifications();Refresh();}CDialogEx::OnTimer(id);}
void CManufacturingHMIDlg::OnSize(UINT type,int x,int y) {CDialogEx::OnSize(type,x,y);Arrange();}
void CManufacturingHMIDlg::OnGetMinMaxInfo(MINMAXINFO* info) {CDialogEx::OnGetMinMaxInfo(info);info->ptMinTrackSize=CPoint(1280,800);}
void CManufacturingHMIDlg::OnCancel() {EndDialog(IDCANCEL);}
void CManufacturingHMIDlg::OnDestroy() {
    KillTimer(1);
    if(m_inspectionWorker)m_inspectionWorker->Cancel(L"프로그램 종료");
    m_inspectionWorker.reset();
    if(m_pages[1])static_cast<CConfigDlg*>(m_pages[1].get())->CloseSerial();
    m_liveFrames->Close();
    if(m_cameraPreview && m_cameraPreview->GetSafeHwnd())m_cameraPreview->DestroyWindow();
    if(m_qualityDialog && m_qualityDialog->GetSafeHwnd())m_qualityDialog->DestroyWindow();
    m_cameraPreview.reset();m_qualityDialog.reset();m_apiReader.reset();CDialogEx::OnDestroy();
}
BOOL CManufacturingHMIDlg::OnEraseBkgnd(CDC*) {return TRUE;}
HBRUSH CManufacturingHMIDlg::OnCtlColor(CDC* dc,CWnd* control,UINT type)
{
    CDialogEx::OnCtlColor(dc,control,type);const UINT id=control->GetDlgCtrlID();
    COLORREF background=Hmi::Panel,text=Hmi::Ink;HBRUSH brush=static_cast<HBRUSH>(m_whiteBrush.GetSafeHandle());
    if(id==IDC_HMI_BRAND||id==IDC_HMI_SUBTITLE||id==IDC_HMI_SIDE_STATE||id==IDC_HMI_SIDE_NOTICE)
    {background=Hmi::Navy;text=id==IDC_HMI_BRAND||id==IDC_HMI_SIDE_STATE?RGB(241,246,252):RGB(168,191,214);brush=static_cast<HBRUSH>(m_navyBrush.GetSafeHandle());}
    else if((id>=IDC_HMI_TITLE&&id<=IDC_HMI_CONNECTION_NOTICE)||id==IDC_HMI_CLOCK||id==IDC_HMI_CLOCK_LABEL)
    {background=Hmi::Header;text=id==IDC_HMI_JOB_LABEL||id==IDC_HMI_PRODUCT_LABEL||id==IDC_HMI_CLOCK_LABEL?RGB(171,191,218):RGB(245,249,255);brush=static_cast<HBRUSH>(m_headerBrush.GetSafeHandle());}
    else if(id==IDC_HMI_PAGE_TITLE||id==IDC_HMI_PAGE_DESCRIPTION)
    {background=Hmi::Toolbar;text=id==IDC_HMI_PAGE_TITLE?Hmi::Navy:Hmi::Muted;brush=static_cast<HBRUSH>(m_toolbarBrush.GetSafeHandle());}
    else if(id==IDC_HMI_FOOTER) {background=Hmi::Bg;text=Hmi::Muted;brush=static_cast<HBRUSH>(m_backgroundBrush.GetSafeHandle());}
    else if(id>=IDC_HMI_STATUS_LABEL_FIRST&&id<IDC_HMI_STATUS_LABEL_FIRST+6)text=Hmi::Muted;
    else if(id>=IDC_HMI_STATUS_VALUE_FIRST&&id<IDC_HMI_STATUS_VALUE_FIRST+6)text=Hmi::Foreground(m_statusTones[id-IDC_HMI_STATUS_VALUE_FIRST]);
    dc->SetBkColor(background);dc->SetTextColor(text);return brush;
}
void CManufacturingHMIDlg::OnPaint() {CPaintDC dc(this);DrawCanvas(dc);}
LRESULT CManufacturingHMIDlg::OnPrintClient(WPARAM w,LPARAM) {CDC dc;dc.Attach(reinterpret_cast<HDC>(w));DrawCanvas(dc);dc.Detach();return 0;}
void CManufacturingHMIDlg::DrawCanvas(CDC& target)
{
    CRect client;GetClientRect(client);if(client.IsRectEmpty())return;
    CDC dc;dc.CreateCompatibleDC(&target);CBitmap bitmap;bitmap.CreateCompatibleBitmap(&target,client.Width(),client.Height());auto previous=dc.SelectObject(&bitmap);
    const int side=SidebarWidth(client.Width()),padding=ContentPadding(client.Width()),left=side+padding,right=client.right-padding;
    dc.FillSolidRect(client,Hmi::Bg);dc.FillSolidRect(0,0,side,client.Height(),Hmi::Navy);
    dc.FillSolidRect(side,0,client.right-side,67,Hmi::Header);
    dc.FillSolidRect(side,67,client.right-side,54,Hmi::Toolbar);dc.FillSolidRect(side,67,client.right-side,2,RGB(59,119,180));
    const int cardWidth=(right-left-5*9)/6;
    if(m_page==1)for(int i=0;i<6;++i) {CRect card(left+i*(cardWidth+9),132,i==5?right:left+i*(cardWidth+9)+cardWidth,184);dc.FillSolidRect(card,Hmi::Panel);dc.Draw3dRect(card,Hmi::Line,Hmi::Line);}
    dc.FillSolidRect(side,client.bottom-36,client.right-side,1,Hmi::Line);
    target.BitBlt(0,0,client.Width(),client.Height(),&dc,0,0,SRCCOPY);dc.SelectObject(previous);
}

void CManufacturingHMIDlg::SetInspectionHandler(CInspectionWorker::Handler handler, unsigned timeoutMs)
{
    if(m_data.pcInspectionOwner) {
        m_data.Log(L"[검사 연결] PC 통합 검사 사용 중 · 중복 콜백 등록 거부");
        return;
    }
    m_inspectionHandler=std::move(handler);m_inspectionTimeoutMs=timeoutMs;
    if(m_inspectionWorker) m_inspectionWorker->SetHandler(m_inspectionHandler,timeoutMs);
}
void CManufacturingHMIDlg::PumpInspection()
{
    // The adapter already pumps in PumpSerial. Never run a second inspection
    // or overwrite its current-passage snapshot with WAITING_PROVIDER.
    if(m_inspectionWorker && !m_data.pcInspectionOwner) {
        m_inspectionWorker->Pump(m_data.machine);
        m_data.currentInspection=m_inspectionWorker->State();
    }
}

LRESULT CManufacturingHMIDlg::OnOperatorAction(WPARAM id,LPARAM){if(m_pages[1])m_pages[1]->SendMessage(WM_COMMAND,MAKEWPARAM(id,BN_CLICKED));return 0;}
