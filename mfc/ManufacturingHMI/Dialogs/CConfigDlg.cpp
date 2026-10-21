#include "pch.h"
#include "CConfigDlg.h"
#include "CManualDlg.h"
#include "../resource.h"
#include "../Core/CDataManager.h"
#include "../Core/CCommandManager.h"
#include <limits>

namespace
{
const wchar_t* QueryPaths[] = {
    L"/api/v1/mfc/demo/inspections/defect", L"/api/v1/mfc/demo/inspections/pass",
    L"/api/v1/mfc/demo/inspections/hold", L"/api/v1/mfc/demo/inspections/pending",
    L"/api/v1/mfc/demo/inspections/error", L"/api/v1/mfc/demo/inspections/module",
    L"/api/v1/mfc/inspections/latest"
};
}

BEGIN_MESSAGE_MAP(CConfigDlg, CHmiPage)
    ON_BN_CLICKED(McuConnect, &CConfigDlg::OnMcuConnect)
    ON_BN_CLICKED(McuDisconnect, &CConfigDlg::OnMcuDisconnect)
    ON_BN_CLICKED(ApiTest, &CConfigDlg::OnApiTest)
    ON_BN_CLICKED(ApiStop, &CConfigDlg::OnApiStop)
    ON_CBN_SELENDOK(QueryTarget, &CConfigDlg::OnQueryAccepted)
    ON_CBN_SELENDCANCEL(QueryTarget, &CConfigDlg::OnQueryCancelled)
    ON_CBN_SELCHANGE(QueryTarget, &CConfigDlg::OnQueryChanged)
    ON_WM_SIZE()
    ON_MESSAGE(WM_APP + 40, &CConfigDlg::OnManualChanged)
END_MESSAGE_MAP()

CConfigDlg::CConfigDlg(CDataManager& data, CCommandManager& commands, CWnd* parent)
    : CHmiPage(IDD_CONFIG_DLG, data, commands, parent)
{
    m_commands.SetSerialSender([this](const CString& line){return m_serial.SendLine(line);});
}

CConfigDlg::~CConfigDlg()
{
    m_commands.SetSerialSender({});
    CloseSerial();
    if (m_manual && m_manual->GetSafeHwnd()) m_manual->DestroyWindow();
}

void CConfigDlg::Build()
{
    Panel({0, 0, 824, 206}, L"Arduino USB Serial", L"설비 제어 · MCU 상태 보고");
    Text(2450, L"COM 포트", {20, 58, 110, 82}, 9, Hmi::Muted);
    auto& ports = Combo(ComPort, {116, 52, 300, 230});
    // These are actual DOS device names. No example port is represented as an
    // available device; the unavailable adapter still reports connection failure.
    for (unsigned number = 1; number <= 256; ++number)
    {
        CString port;
        port.Format(L"COM%u", number);
        wchar_t target[512]{};
        if (::QueryDosDeviceW(port, target, _countof(target)))
        {
            ports.AddString(port);
            m_hasPorts = true;
        }
    }
    if (!m_hasPorts) ports.AddString(L"검색된 포트 없음");
    ports.SetCurSel(0);
    Text(2451, L"Baud Rate", {314, 58, 396, 82}, 9, Hmi::Muted);
    auto& rates = Combo(BaudRate, {402, 52, 530, 230});
    rates.AddString(L"115200");
    rates.AddString(L"9600");
    rates.AddString(L"57600");
    rates.SetCurSel(0);
    Button(McuConnect, L"연결", {544, 52, 642, 86}, Hmi::Tone::Blue);
    Button(McuDisconnect, L"연결 해제", {654, 52, 784, 86});
    Text(McuState, L"미연결", {20, 106, 804, 132}, 10, Hmi::Amber, true);
    Text(McuFeedback, L"", {20, 148, 804, 177}, 9, Hmi::Muted);

    Panel({836, 0, 1660, 206}, L"ASP.NET Core API 서버", L"HTTP GET · 검사 결과 / 정지 이미지 조회");
    Text(2452, L"서버 URL", {856, 58, 932, 82}, 9, Hmi::Muted);
    Edit(ApiBase, {940, 52, 1498, 86}).SetWindowText(m_data.serverBaseUrl);
    Button(ApiTest, L"연결 / 조회", {1510, 52, 1640, 86}, Hmi::Tone::Blue);
    Text(ApiState, L"미연결", {856, 100, 1080, 126}, 10, Hmi::Amber, true);
    Text(ApiFeedback, L"", {1092, 100, 1640, 127}, 9, Hmi::Muted);
    Text(2453, L"조회 대상", {856, 145, 940, 169}, 9, Hmi::Muted);
    auto& target = Combo(QueryTarget, {948, 138, 1248, 438});
    const wchar_t* labels[] = {L"시험 · 불량 (LEFT 3, 6)", L"시험 · 정상", L"시험 · 품질 보류", L"시험 · 측면 검사 대기",
        L"시험 · 검사 실행 오류", L"시험 · 카메라 모듈", L"DB · 최근 검사", L"DB · 특정 회차"};
    for (const auto* label : labels) target.AddString(label);
    for (int i = 0; i < static_cast<int>(_countof(QueryPaths)); ++i)
        if (m_data.apiResultPath == QueryPaths[i]) m_querySelection = i;
    const CString prefix = L"/api/v1/mfc/inspections/";
    if (m_data.apiResultPath.Left(prefix.GetLength()) == prefix && m_data.apiResultPath != QueryPaths[6]) m_querySelection = 7;
    target.SetCurSel(m_querySelection);
    Text(2457, L"회차 ID", {1260, 145, 1322, 169}, 9, Hmi::Muted);
    Edit(PassageId, {1330, 138, 1440, 172}).SetWindowText(m_querySelection == 7 ? m_data.apiResultPath.Mid(prefix.GetLength()) : L"");
    Button(ApiStop, L"조회 중지", {1452, 138, 1572, 172});
    Text(QueryNotice, L"약 1초 간격 조회 · health 성공은 DB / 카메라 연결과 별개", {856, 180, 1640, 201}, 9, Hmi::Muted);

    Panel({0, 218, 1660, 380}, L"물리 카메라 연결 상태", L"API 검사 이미지 수신만으로 연결 표시하지 않음");
    Text(2454, L"TOP · 상부 YOLO", {20, 274, 532, 298}, 10, Hmi::Ink, true);
    Text(2455, L"LEFT · MCP3008 핀 1~8", {572, 274, 1084, 298}, 10, Hmi::Ink, true);
    Text(2456, L"RIGHT · MCP3008 핀 9~16", {1124, 274, 1640, 298}, 10, Hmi::Ink, true);
    Text(CameraTopState, L"미연결", {20, 306, 532, 330}, 9, Hmi::Amber, true);
    Text(CameraLeftState, L"미연결", {572, 306, 1084, 330}, 9, Hmi::Amber, true);
    Text(CameraRightState, L"미연결", {1124, 306, 1640, 330}, 9, Hmi::Amber, true);
    Text(CameraTopInfo, L"", {20, 342, 532, 365}, 9, Hmi::Muted);
    Text(CameraLeftInfo, L"", {572, 342, 1084, 365}, 9, Hmi::Muted);
    Text(CameraRightInfo, L"", {1124, 342, 1640, 365}, 9, Hmi::Muted);

    // Keep the existing manual class and all command handlers in one persistent
    // child window. Switching the two main pages never recreates device controls.
    m_manual = std::make_unique<CManualDlg>(m_data, m_commands, this);
    if (m_manual->Create(IDD_MANUAL_DLG, this))
    {
        ArrangeManual();
        m_manual->ShowWindow(SW_SHOW);
    }
    else
    {
        m_manual.reset();
        Text(ManualHostNotice, L"점검 화면을 생성하지 못했습니다. Dialog 리소스를 확인해 주세요.",
            {20, 414, 1640, 450}, 10, Hmi::Red, true);
    }
}

void CConfigDlg::RefreshCameras()
{
    const wchar_t* channels[] = {L"TOP", L"LEFT", L"RIGHT"};
    const UINT states[] = {CameraTopState, CameraLeftState, CameraRightState};
    const UINT details[] = {CameraTopInfo, CameraLeftInfo, CameraRightInfo};
    const bool topOnly = m_data.apiInspection && m_data.apiInspection->componentType == L"CAMERA_MODULE";
    for (int i = 0; i < 3; ++i)
    {
        const auto* camera = m_data.Camera(channels[i]);
        const bool connected = camera && camera->connected && !camera->demo;
        const bool receiving = connected && m_data.CameraFresh(channels[i], ::GetTickCount64());
        CString connection = !camera || !camera->connected ? L"미연결 · 영상 연결 대기" :
            camera->demo ? L"시연 프레임 · 실제 연결 미확인" :
            receiving ? L"연결 · 영상 수신 중" : L"연결 · 새 영상 수신 대기";
        SetText(states[i], connection);
        SetTone(states[i], receiving ? Hmi::Tone::Green : Hmi::Tone::Amber);
        SetText(details[i], topOnly && i > 0 ? L"현재 표시 구성: 측면 검사 해당 없음 (N/A)" :
            i == 0 ? L"검사 구성: TOP YOLO" : L"검사 구성: 측면 OpenCV");
    }
}

void CConfigDlg::Refresh()
{
    if (!Control(McuState)) return;
    const auto& machine = m_data.machine;
    const bool actualMcu = machine.connected && !m_data.simulation;
    SetText(McuState, !actualMcu ? L"미연결 · 설비 상태 확인 불가" :
        machine.fresh ? L"연결 · 최신 Arduino 상태 수신" : L"연결 · 최신 설비 상태 확인 불가");
    SetTone(McuState, actualMcu && machine.fresh ? Hmi::Tone::Green : Hmi::Tone::Amber);
    SetText(McuFeedback, m_mcuFeedback);
    Enable(McuConnect, m_hasPorts && !m_serial.IsConnected() && !machine.connected);
    Enable(McuDisconnect, m_serial.IsConnected() || machine.connected);
    Enable(ComPort, m_hasPorts && !machine.connected);
    Enable(BaudRate, !machine.connected);
    SetText(ApiState, m_data.apiConnected ? L"health 응답 확인" : m_data.apiPolling ? L"서버 확인 중 / 실패" : L"미연결 / 조회 중지");
    SetTone(ApiState, m_data.apiConnected ? Hmi::Tone::Green : Hmi::Tone::Amber);
    SetText(ApiFeedback, !m_apiFeedback.IsEmpty() ? m_apiFeedback :
        !m_data.apiReadError.IsEmpty() ? m_data.apiReadError : m_data.apiHealthText);
    Enable(ApiStop, m_data.apiPolling || m_data.apiRequestBusy);
    Enable(PassageId, m_querySelection == 7);
    RefreshCameras();
    if (m_manual && m_manual->GetSafeHwnd()) m_manual->Refresh();
    // User edits and a native dropdown's temporary hover selection belong to
    // the operator. The 100-ms refresh never writes either control's value.
}

void CConfigDlg::NotifyParent()
{
    Refresh();
    if (GetParent()) GetParent()->PostMessage(WM_APP + 40);
}

CString CConfigDlg::ServerUrl() const
{
    CString url = m_data.serverBaseUrl;
    if (const CWnd* edit = GetDlgItem(ApiBase)) edit->GetWindowText(url);
    url.Trim();
    return url;
}

CString CConfigDlg::InspectionPath() const
{
    // Only accepted choices affect requests. Native hover is provisional.
    if (m_querySelection >= 0 && m_querySelection < static_cast<int>(_countof(QueryPaths)))
        return QueryPaths[m_querySelection];
    if (m_querySelection != 7) return {};
    CString value;
    if (const CWnd* edit = GetDlgItem(PassageId)) edit->GetWindowText(value);
    value.Trim();
    if (value.IsEmpty()) return {};
    std::int64_t passage = 0;
    for (int i = 0; i < value.GetLength(); ++i)
    {
        const wchar_t digit = value[i];
        if (digit < L'0' || digit > L'9' || passage > ((std::numeric_limits<std::int64_t>::max)() - (digit - L'0')) / 10) return {};
        passage = passage * 10 + (digit - L'0');
    }
    if (passage <= 0) return {};
    CString path; path.Format(L"/api/v1/mfc/inspections/%lld", static_cast<long long>(passage));
    return path;
}

void CConfigDlg::OnMcuConnect()
{
    if (m_data.simulation || m_serial.IsConnected() || m_data.machine.connected || !m_hasPorts) return;
    auto* ports = static_cast<CComboBox*>(Control(ComPort));
    auto* rates = static_cast<CComboBox*>(Control(BaudRate));
    if (ports->GetCurSel() == CB_ERR || rates->GetCurSel() == CB_ERR)
    {
        m_mcuFeedback = L"COM 포트와 Baud Rate를 선택해 주세요.";
        NotifyParent();
        return;
    }
    CString port, rate;
    ports->GetLBText(ports->GetCurSel(), port);
    rates->GetLBText(rates->GetCurSel(), rate);
    if (m_serial.Connect(port, static_cast<unsigned>(_wtoi(rate))) && m_serial.IsConnected())
    {
        m_data.SetSerialLink(true,m_serial.Generation());
        m_lastSerialPoll=0;
        m_mcuFeedback = L"포트 연결 · 운전 허용은 최신 MCU 상태 보고 후 판단";
    }
    else
    {
        m_data.SetSerialLink(false,m_serial.Generation());
        m_mcuFeedback = m_serial.LastError();
        m_data.Log(m_serial.LastError());
    }
    NotifyParent();
}

void CConfigDlg::OnMcuDisconnect()
{
    CloseSerial();
    m_mcuFeedback = L"연결 해제 · 설비 정지 여부는 확인 불가";
    NotifyParent();
}

void CConfigDlg::OnApiTest()
{
    const CString url = ServerUrl();
    CString error;
    if (!CApiClient::ValidateBaseUrl(url, error))
    {
        m_apiFeedback = error;
        NotifyParent();
        return;
    }
    if (InspectionPath().IsEmpty())
    {
        m_apiFeedback = L"특정 회차는 양수인 회차 ID를 입력해 주세요.";
        NotifyParent();
        return;
    }
    m_apiFeedback.Empty();
    // Main owns the cancellable worker. No HTTP or image IO on the UI thread.
    if (GetParent()) GetParent()->PostMessage(WM_APP + 42);
}

void CConfigDlg::OnApiStop()
{
    m_apiFeedback.Empty();
    if (GetParent()) GetParent()->PostMessage(WM_APP + 43);
}

void CConfigDlg::OnQueryAccepted()
{
    const int selection = static_cast<CComboBox*>(Control(QueryTarget))->GetCurSel();
    if (selection < 0 || selection > 7) return;
    m_querySelection = selection;
    m_apiFeedback.Empty();
    Refresh();
}

void CConfigDlg::OnQueryCancelled()
{
    static_cast<CComboBox*>(Control(QueryTarget))->SetCurSel(m_querySelection);
}

void CConfigDlg::OnQueryChanged()
{
    // Closed-list arrow keys are committed directly; browsing an open list is
    // committed only by SELENDOK, so timer refresh never fights the highlight.
    if (!static_cast<CComboBox*>(Control(QueryTarget))->GetDroppedState()) OnQueryAccepted();
}

void CConfigDlg::ArrangeManual()
{
    if (!m_manual || !m_manual->GetSafeHwnd()) return;
    CRect client;
    GetClientRect(client);
    const int top = MulDiv(392, client.Height(), 740);
    m_manual->MoveWindow(0, top, client.Width(), client.Height() - top, TRUE);
}

void CConfigDlg::OnSize(UINT type, int cx, int cy)
{
    CHmiPage::OnSize(type, cx, cy);
    ArrangeManual();
}

LRESULT CConfigDlg::OnManualChanged(WPARAM, LPARAM)
{
    NotifyParent();
    return 0;
}

void CConfigDlg::CloseSerial()
{
    const bool wasConnected=m_data.machine.connected;
    m_serial.Disconnect();
    if(wasConnected)m_data.SetSerialLink(false,m_serial.Generation());
}
void CConfigDlg::PumpSerial()
{
    if(m_data.simulation)return;
    const auto now=GetTickCount64();
    for(const auto& event:m_serial.DrainEvents()) {
        if(event.generation!=m_data.machine.serialGeneration)continue;
        if(event.kind==SerialEvent::Kind::Line) {
            m_data.ApplyMegaMessage(ParseMegaBenchLine(event.text),event.generation,now);
            const auto& m=m_data.machine;
            m_mcuFeedback.Format(L"SESSION=%s PASSAGE=%u REQUEST=%u · 수신만 / AI 미실행",
                m.mcuSession.GetString(),m.mcuPassage,m.mcuRequest);
        }
        m_commands.ObserveSerialEvent(event);
        if(event.kind==SerialEvent::Kind::Error) {
            m_mcuFeedback=m_serial.LastError();m_data.Log(L"[Serial 오류] "+m_mcuFeedback);
        }
    }
    if(m_data.machine.connected && !m_serial.IsConnected()) {
        m_data.SetSerialLink(false,m_serial.Generation());m_mcuFeedback=m_serial.LastError();
    }
    m_data.ExpireSerialStatus(now);
    if(m_serial.IsConnected() && !m_commands.IsPending() && (m_lastSerialPoll==0 || now-m_lastSerialPoll>=1000)) {
        // Background observation must not replace the last operator STOP record.
        // Use the same single writer/whitelist; pending STOP still has priority.
        m_lastSerialPoll=now;
        if (!m_serial.SendLine(L"STATUS")) {
            m_mcuFeedback=m_serial.LastError();
            m_data.Log(L"[Serial 조회 오류] "+m_mcuFeedback);
        }
    }
}
