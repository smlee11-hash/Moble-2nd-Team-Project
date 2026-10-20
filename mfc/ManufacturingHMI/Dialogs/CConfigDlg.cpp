#include "pch.h"
#include "CConfigDlg.h"
#include "CManualDlg.h"
#include "../resource.h"
#include "../Core/CDataManager.h"
#include "../Core/CCommandManager.h"

namespace
{
// Validate an HTTP base address without making a network request. An accepted
// address is configuration only; it never constitutes evidence of connectivity.
bool ValidServerUrl(const CString& url)
{
    const int scheme = url.Left(7).CompareNoCase(L"http://") == 0 ? 7 :
        url.Left(8).CompareNoCase(L"https://") == 0 ? 8 : 0;
    if (!scheme || url.FindOneOf(L" \t\r\n\\") >= 0) return false;
    CString authority = url.Mid(scheme);
    const int end = authority.FindOneOf(L"/?#");
    if (end >= 0) authority = authority.Left(end);
    return !authority.IsEmpty() && authority != L":" && authority.Find(L'@') < 0;
}
}

BEGIN_MESSAGE_MAP(CConfigDlg, CHmiPage)
    ON_BN_CLICKED(McuConnect, &CConfigDlg::OnMcuConnect)
    ON_BN_CLICKED(McuDisconnect, &CConfigDlg::OnMcuDisconnect)
    ON_BN_CLICKED(ApiTest, &CConfigDlg::OnApiTest)
    ON_CBN_SELENDOK(ProductPreview, &CConfigDlg::OnProductAccepted)
    ON_CBN_SELENDCANCEL(ProductPreview, &CConfigDlg::OnProductCancelled)
    ON_WM_SIZE()
    ON_MESSAGE(WM_APP + 40, &CConfigDlg::OnManualChanged)
END_MESSAGE_MAP()

CConfigDlg::CConfigDlg(CDataManager& data, CCommandManager& commands, CWnd* parent)
    : CHmiPage(IDD_CONFIG_DLG, data, commands, parent)
{
}

CConfigDlg::~CConfigDlg()
{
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

    Panel({836, 0, 1660, 206}, L"Flask 서버", L"검사 결과 · 저장 및 전송");
    Text(2452, L"서버 URL", {856, 58, 932, 82}, 9, Hmi::Muted);
    Edit(ApiBase, {940, 52, 1498, 86}).SetWindowText(m_data.serverBaseUrl);
    Button(ApiTest, L"연결 테스트", {1510, 52, 1640, 86}, Hmi::Tone::Blue);
    Text(ApiState, L"미연결", {856, 106, 1026, 132}, 10, Hmi::Amber, true);
    Text(ApiFeedback, L"", {1038, 106, 1640, 135}, 9, Hmi::Muted);
    Text(2453, L"검사 구성 보기", {856, 150, 974, 174}, 9, Hmi::Muted);
    auto& product = Combo(ProductPreview, {982, 144, 1242, 284});
    product.AddString(L"MCP3008");
    product.AddString(L"카메라 모듈");
    product.SetCurSel(m_data.previewProductType == L"카메라 모듈" ? 1 : 0);
    Text(ProductNotice, L"화면 표시용 · 레시피 적용과 별개", {1254, 150, 1640, 174}, 9, Hmi::Muted);

    Panel({0, 218, 1660, 380}, L"카메라 연결 상태", L"촬영 담당 모듈 공유 프레임 · 미연결 시 영상 없음");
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
    const bool topOnly = m_data.DisplayProductType() == L"카메라 모듈";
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
    const bool actualApi = m_data.apiConnected && !m_data.simulation;
    SetText(ApiState, actualApi ? L"연결 · 서버 응답 확인" : L"미연결");
    SetTone(ApiState, actualApi ? Hmi::Tone::Green : Hmi::Tone::Amber);
    SetText(ApiFeedback, m_apiFeedback);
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

void CConfigDlg::OnMcuConnect()
{
    if (m_serial.IsConnected() || m_data.machine.connected || !m_hasPorts) return;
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
        m_data.SetMcuConnected(true);
        m_mcuFeedback = L"포트 연결 · 운전 허용은 최신 MCU 상태 보고 후 판단";
    }
    else
    {
        m_data.SetMcuConnected(false);
        m_mcuFeedback = L"Serial 통신 미연동 · 실제 포트 연결 확인 불가";
        m_data.Log(m_serial.LastError());
    }
    NotifyParent();
}

void CConfigDlg::OnMcuDisconnect()
{
    m_serial.Disconnect();
    m_data.SetMcuConnected(false);
    m_mcuFeedback = L"연결 해제 · 설비 정지 여부는 확인 불가";
    NotifyParent();
}

void CConfigDlg::OnApiTest()
{
    CString url;
    Control(ApiBase)->GetWindowText(url);
    url.Trim();
    if (!ValidServerUrl(url))
    {
        m_apiFeedback = L"올바른 http:// 또는 https:// 서버 주소를 입력해 주세요.";
        NotifyParent();
        return;
    }
    m_data.serverBaseUrl = url;
    m_api.SetBaseUrl(url);
    const ApiResponse response = m_api.CheckHealth();
    m_data.SetApiConnected(response.success && response.statusCode >= 200 && response.statusCode < 300);
    if (m_data.apiConnected) m_apiFeedback = L"서버 응답 확인";
    else
    {
        m_apiFeedback = L"주소 저장 · HTTP 통신 미연동, 연결 확인 불가";
        m_data.Log(response.error);
    }
    NotifyParent();
}

void CConfigDlg::OnProductAccepted()
{
    auto* combo = static_cast<CComboBox*>(Control(ProductPreview));
    const int selection = combo->GetCurSel();
    if (selection != 0 && selection != 1) return;
    m_data.previewProductType = selection == 0 ? L"MCP3008" : L"카메라 모듈";
    NotifyParent();
}

void CConfigDlg::OnProductCancelled()
{
    auto* combo = static_cast<CComboBox*>(Control(ProductPreview));
    // A dismissed browse is never a confirmed product choice. Restore the last
    // accepted display configuration, including Escape and focus cancellation.
    combo->SetCurSel(m_data.previewProductType == L"카메라 모듈" ? 1 : 0);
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
