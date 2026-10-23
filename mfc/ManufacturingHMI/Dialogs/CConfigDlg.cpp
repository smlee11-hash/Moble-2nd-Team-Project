#include "pch.h"
#include "CConfigDlg.h"
#include "CManualDlg.h"
#include "CJobRecipeDlg.h"
#include "CAlarmDlg.h"
#include "CAdvancedMcuDlg.h"
#include "../resource.h"
#include "../Core/CDataManager.h"
#include "../Core/CCommandManager.h"
#include "../Communication/CMegaBenchProtocol.h"
#ifdef MOBLE_PC_INTEGRATION
#include "../Core/CVisionIntegration.h"
#endif

BEGIN_MESSAGE_MAP(CConfigDlg, CHmiPage)
    ON_BN_CLICKED(McuConnect, &CConfigDlg::OnMcuConnect)
    ON_BN_CLICKED(McuDisconnect, &CConfigDlg::OnMcuDisconnect)
    ON_BN_CLICKED(ApiTest, &CConfigDlg::OnApiTest)
    ON_BN_CLICKED(2415, &CConfigDlg::OnApiStop)
    ON_CBN_SELENDOK(2412,&CConfigDlg::OnQueryAccepted)
    ON_CBN_SELENDCANCEL(2412,&CConfigDlg::OnQueryCancelled)
    ON_BN_CLICKED(OpenJob, &CConfigDlg::OnOpenJob)
    ON_BN_CLICKED(OpenAlarms, &CConfigDlg::OnOpenAlarms)
    ON_BN_CLICKED(RescanPorts, &CConfigDlg::OnRescanPorts)
    ON_CONTROL_RANGE(BN_CLICKED, SessionRegister, ClearCycle, &CConfigDlg::OnPrepare)
    ON_CONTROL_RANGE(BN_CLICKED, 2491, 2494, &CConfigDlg::OnOperatorAction)
    ON_MESSAGE(WM_APP+47, &CConfigDlg::OnAdvancedCommand)
    ON_WM_SIZE()
    ON_MESSAGE(WM_APP + 40, &CConfigDlg::OnManualChanged)
END_MESSAGE_MAP()

CConfigDlg::CConfigDlg(CDataManager& data, CCommandManager& commands, CWnd* parent)
    : CHmiPage(IDD_CONFIG_DLG, data, commands, parent)
{
    m_commands.SetSerialSender([this](const CString& line) { return m_serial.SendLine(line); });
    m_commands.SetRecoveryHandler([this](std::uint64_t generation){return m_serial.AcknowledgeRecovered(generation);});
    m_data.workRequest=[this](const CString& operation,const CString& name,const CString& recipe,int id){
        auto base=ServerUrl();base.Trim();base.TrimRight(L"/");CString error;
        if(!CApiClient::ValidateBaseUrl(base,error)){m_data.Log(error);return false;}
        if(base!=m_workBase){
            if(!m_workBase.IsEmpty()&&!m_data.WorkMutationBlockedReason().IsEmpty())return false;
            const auto generation=m_workOrders.Connect(base);if(!generation)return false;
            m_workBase=base;m_data.ConnectWorkOrders(base,generation);
        }
        if(operation==L"CURRENT")return true;
        if(!m_data.WorkMutationBlockedReason().IsEmpty())return false;
        if(!m_workOrders.Submit(operation,name,recipe,id))return false;
        m_data.work.pending=true;return true;
    };
#ifdef MOBLE_PC_INTEGRATION
    if(!m_data.simulation)m_vision=std::make_unique<CVisionIntegration>(m_data,m_serial);
#endif
}

CConfigDlg::~CConfigDlg()
{
    // Remove the captured owner before joining the serial worker and destroying controls.
    m_commands.SetSerialSender({});
    m_commands.SetRecoveryHandler({});
    m_data.workRequest={};m_workOrders.Disconnect();
    CloseSerial();
    if(m_advanced && m_advanced->GetSafeHwnd())m_advanced->DestroyWindow();
    if(m_jobDialog && m_jobDialog->GetSafeHwnd()) m_jobDialog->DestroyWindow();
    if(m_alarmDialog && m_alarmDialog->GetSafeHwnd()) m_alarmDialog->DestroyWindow();
    if (m_manual && m_manual->GetSafeHwnd()) m_manual->DestroyWindow();
}

void CConfigDlg::Build()
{
    Panel({0, 0, 824, 206}, L"Arduino USB Serial", L"설비 제어 · MCU 상태 보고");
    Text(2450, L"COM 포트", {20, 58, 88, 82}, 9, Hmi::Muted);
    Combo(ComPort, {94, 52, 228, 230});
    RefreshPorts();
    Button(RescanPorts, L"새로고침", {240, 52, 326, 86});
    Text(2451, L"Baud Rate", {338, 58, 416, 82}, 9, Hmi::Muted);
    auto& rates = Combo(BaudRate, {422, 52, 530, 230});
    rates.AddString(L"115200");
    rates.AddString(L"9600");
    rates.AddString(L"57600");
    rates.SetCurSel(0);
    Button(McuConnect, L"연결", {544, 52, 642, 86}, Hmi::Tone::Blue);
    Button(McuDisconnect, L"연결 해제", {654, 52, 784, 86});
    Text(McuState, L"미연결", {20, 106, 804, 132}, 10, Hmi::Amber, true);
    Text(McuFeedback, L"", {20, 148, 804, 177}, 9, Hmi::Muted);
    Button(2491,L"운전 준비",{20,178,174,204},Hmi::Tone::Blue);
    Button(2492,L"비움 확인·다음 검사 준비",{184,178,462,204});
    Button(2493,L"오류 복구",{472,178,626,204});
    Button(2494,L"상세 MCU 점검",{636,178,804,204});

    Panel({836, 0, 1660, 206}, L"검사 서버 연결", L"최신 결과 자동 수신");
    Text(2452, L"서버 주소", {856, 58, 932, 82}, 9, Hmi::Muted);
    Edit(ApiBase, {940, 52, 1498, 86}).SetWindowText(m_data.serverBaseUrl);
    Button(ApiTest, L"연결 테스트", {1510, 52, 1640, 86}, Hmi::Tone::Blue);
    Text(ApiState, L"미연결", {856, 104, 1640, 130}, 10, Hmi::Amber, true);
    Text(ApiFeedback, L"최근 결과 수신: 대기", {856, 132, 1640, 155}, 9, Hmi::Muted);
    auto& query=Combo(2412,{856,162,1100,260});query.AddString(L"DB · 최근 검사");query.AddString(L"DB · 특정 회차");query.SetCurSel(0);
    Edit(2416,{1112,162,1260,192});Button(2415,L"조회 중지",{1272,162,1430,192});
    Text(QueryNotice, L"", {1440,162,1640,203}, 8, Hmi::Muted);

    Panel({0, 218, 1660, 380}, L"물리 카메라 연결 상태");
    Button(OpenJob, L"작업 · 레시피", {1320, 224, 1480, 258});
    Button(OpenAlarms, L"알람 · 조치", {1492, 224, 1640, 258});
    Text(2454, L"TOP · 상부 YOLO", {20, 274, 532, 298}, 10, Hmi::Ink, true);
    Text(2455, L"LEFT · MCP3008 핀 1~8", {572, 274, 1084, 298}, 10, Hmi::Ink, true);
    Text(2456, L"RIGHT · MCP3008 핀 9~16", {1124, 274, 1640, 298}, 10, Hmi::Ink, true);
    Text(CameraTopState, L"미연결", {20, 306, 532, 330}, 9, Hmi::Amber, true);
    Text(CameraLeftState, L"미연결", {572, 306, 1084, 330}, 9, Hmi::Amber, true);
    Text(CameraRightState, L"미연결", {1124, 306, 1640, 330}, 9, Hmi::Amber, true);
    Text(CameraTopInfo, L"", {20, 342, 532, 365}, 9, Hmi::Muted);
    Text(CameraLeftInfo, L"", {572, 342, 1084, 365}, 9, Hmi::Muted);
    Text(CameraRightInfo, L"", {1124, 342, 1640, 365}, 9, Hmi::Muted);

    Panel({0,392,1660,734},L"운전 준비 · 회차 · 복구",L"MCU 응답 확인 후 다음 명령 · 자동 START 없음");
    Text(2495,L"",{20,444,1640,494},11,Hmi::Blue,true);
    Text(2496,L"운전 준비: SESSION → 필요한 HOME1/2 → LIVE (HOME은 서보 이동).\n비움 확인·다음 검사 준비: 메인 CLEAR / 보조 VERIFYEMPTY → CLEAR.\n오류 복구: 원인 조치·비움 확인 → 필요한 BENCH → VERIFYEMPTY → RESUME → CLEAR.\n상세 MCU 점검에서 8개 개별 명령·출력·센서·거부 사유를 확인합니다.",{20,510,1640,700},11,Hmi::Muted);

}

void CConfigDlg::RefreshCameras()
{
    const wchar_t* channels[] = {L"TOP", L"LEFT", L"RIGHT"};
    const UINT states[] = {CameraTopState, CameraLeftState, CameraRightState};
    const UINT details[] = {CameraTopInfo, CameraLeftInfo, CameraRightInfo};
    const auto shown=m_data.currentInspection.hasContext && m_data.currentInspection.inspection ?
        m_data.currentInspection.inspection : m_data.apiInspection;
    const bool topOnly = shown && shown->componentType == L"CAMERA_MODULE";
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
    CString preparation=m_mcuFeedback;
    if(actualMcu&&machine.fresh)preparation.Format(L"SESSION=%s 확인=%u | HOME1/2=%u/%u | 준비정보=%u · MCU 보고, 물리 미계측",
        machine.mcuSession.GetString(),machine.externalSessionConfirmed,machine.homeReady[0],machine.homeReady[1],machine.preparationComplete);
    SetText(McuFeedback, preparation);
    Enable(McuConnect, m_hasPorts && !m_serial.IsConnected() && !machine.connected);
    Enable(McuDisconnect, m_serial.IsConnected() || machine.connected);
    Enable(ComPort, m_hasPorts && !machine.connected);
    Enable(BaudRate, !machine.connected);
    Enable(RescanPorts, !machine.connected && !m_serial.IsConnected());
    SetText(ApiState, m_data.apiConnected ? L"연결 확인" : m_data.apiPolling ? L"연결 확인 중 / 미연결" : L"미연결");
    Enable(2416,m_querySelection==1);Enable(2415,m_data.apiPolling||m_data.apiRequestBusy);
    SetTone(ApiState, m_data.apiConnected ? Hmi::Tone::Green : Hmi::Tone::Amber);
    CString received = m_data.apiLastResultAt.IsEmpty() ? CString(L"대기") : m_data.apiLastResultAt;
    if (!m_data.apiReadError.IsEmpty()) received += L" · 최신 정보 확인 불가";
    else if (!m_data.apiInspection && !m_data.apiResultText.IsEmpty()) received = m_data.apiResultText;
    SetText(ApiFeedback, L"최근 결과 수신: " + received);
    SetText(QueryNotice, !m_apiFeedback.IsEmpty() ? m_apiFeedback :
        !m_data.apiReadError.IsEmpty() ? m_data.apiReadError :
        m_data.apiPolling ? CString(L"최신 검사 결과 자동 수신 중 · 장비 운전과 별도로 동작합니다.") :
        CString(L"서버 주소를 입력하고 연결 테스트를 눌러 주세요."));
    Enable(2491,m_commands.CanBeginOperatorAction(CCommandManager::OperatorAction::Prepare));
    Enable(2492,m_commands.CanBeginOperatorAction(CCommandManager::OperatorAction::NextInspection));
    Enable(2493,m_commands.CanBeginOperatorAction(CCommandManager::OperatorAction::Recover));
    SetText(2495,m_commands.OperatorNotice());
    if(m_advanced&&m_advanced->GetSafeHwnd())m_advanced->Refresh();
    RefreshCameras();
    if (m_manual && m_manual->GetSafeHwnd()) m_manual->Refresh();
    if (m_jobDialog && m_jobDialog->GetSafeHwnd() && m_jobDialog->IsWindowVisible()) m_jobDialog->Refresh();
    if (m_alarmDialog && m_alarmDialog->GetSafeHwnd() && m_alarmDialog->IsWindowVisible()) m_alarmDialog->Refresh();
    // Periodic refresh never overwrites the operator's server address edits.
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
        m_data.SetSerialLink(true, m_serial.Generation());
        m_lastSerialPoll = 0;
        m_mcuFeedback = L"포트 연결 · 운전 허용은 최신 MCU 상태 보고 후 판단";
    }
    else
    {
        m_data.SetSerialLink(false, m_serial.Generation());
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
    if(RequestedPassage()<0){m_apiFeedback=L"양수 DB 회차 ID를 입력해 주세요.";NotifyParent();return;}
    const CString url = ServerUrl();
    CString error;
    if (!CApiClient::ValidateBaseUrl(url, error))
    {
        m_apiFeedback = error;
        NotifyParent();
        return;
    }
    m_apiFeedback.Empty();
    if(m_data.workRequest)m_data.workRequest(L"CURRENT",L"",L"",0);
    // Main owns the cancellable worker. No HTTP or image IO on the UI thread.
    if (GetParent()) GetParent()->PostMessage(WM_APP + 42);
}

void CConfigDlg::RefreshPorts()
{
    auto* ports=static_cast<CComboBox*>(Control(ComPort));
    if(!ports || m_serial.IsConnected() || m_data.machine.connected) return;
    CString selected;
    if(ports->GetCurSel()!=CB_ERR) ports->GetLBText(ports->GetCurSel(),selected);
    ports->ResetContent();m_hasPorts=false;
    for(unsigned number=1;number<=256;++number) {
        CString port;port.Format(L"COM%u",number);wchar_t target[512]{};
        if(::QueryDosDeviceW(port,target,_countof(target))) {ports->AddString(port);m_hasPorts=true;}
    }
    if(!m_hasPorts) ports->AddString(L"검색된 포트 없음");
    const int previous=ports->FindStringExact(-1,selected);
    ports->SetCurSel(previous==CB_ERR?0:previous);
}
void CConfigDlg::OnRescanPorts() {RefreshPorts();Refresh();}
void CConfigDlg::OnPrepare(UINT id)
{
    if(m_data.simulation)return;
    CString command,argument;
    if(id==SessionRegister){
        GUID guid{};if(FAILED(CoCreateGuid(&guid)))return;
        wchar_t text[40]{};StringFromGUID2(guid,text,40);argument=L"PC";
        for(wchar_t c:text)if((c>=L'0'&&c<=L'9')||(c>=L'A'&&c<=L'F')){argument+=c;if(argument.GetLength()==16)break;}
        command=L"SESSION";
    }else if(id==HomeOne||id==HomeTwo){
        if(AfxMessageBox(L"HOME은 서보를 움직일 수 있습니다. 기구 간섭·전원 차단 수단을 확인했습니까?",MB_YESNO|MB_ICONQUESTION)!=IDYES)return;
        command=id==HomeOne?L"HOME1":L"HOME2";
    }else if(id==BenchMode){command=m_data.machine.reportedMcuState==L"IDLE"?L"SET_MODE":L"BENCH";argument=L"BENCH";}
    else if(id==LiveMode){command=L"SET_MODE";argument=L"LIVE";}
    else {
        if(AfxMessageBox(L"벨트·슈트·분류 장치와 남은 제품을 직접 확인했습니까? 이 확인은 센서 증명이 아닙니다. 자동 재시작하지 않습니다.",MB_YESNO|MB_ICONQUESTION)!=IDYES)return;
        command=id==VerifyEmpty?L"VERIFYEMPTY":id==ResumeRun?L"RESUME":L"CLEAR";
    }
    m_commands.Submit(command,argument);NotifyParent();
}
void CConfigDlg::OnOpenJob()
{
    if(!m_jobDialog) m_jobDialog=std::make_unique<CJobRecipeDlg>(m_data,GetTopLevelParent());
    m_jobDialog->Open();
}
void CConfigDlg::OnOpenAlarms()
{
    if(!m_alarmDialog) m_alarmDialog=std::make_unique<CAlarmDlg>(m_data,GetTopLevelParent());
    m_alarmDialog->Open();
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
#ifdef MOBLE_PC_INTEGRATION
    if(m_vision)m_vision->Cancel();
#endif
    const bool wasConnected=m_data.machine.connected;
    m_serial.Disconnect();
    if (wasConnected) m_data.SetSerialLink(false, m_serial.Generation());
}

void CConfigDlg::PumpSerial()
{
    if (m_data.simulation) return;
    PumpWorkOrders();
    const auto now = ::GetTickCount64();
    for (const auto& event : m_serial.DrainEvents())
    {
        if (event.generation != m_data.machine.serialGeneration) continue;
        if (event.kind == SerialEvent::Kind::Line)
        {
            if(m_data.ApplyEnvironmentLine(event.text,now))continue;
            m_data.ApplyMegaMessage(ParseMegaBenchLine(event.text), event.generation, now);
            const auto& machine = m_data.machine;
            m_mcuFeedback.Format(L"SESSION=%s PASSAGE=%u REQUEST=%u · %s",
                machine.mcuSession.GetString(), machine.mcuPassage, machine.mcuRequest,
                m_data.pcInspectionOwner ? L"PC 검사 연결 · 결과/MCU 접수 별도" : L"수신만 / AI 미실행");
        }
        m_commands.ObserveSerialEvent(event);
        if (event.kind == SerialEvent::Kind::Error)
        {
            m_mcuFeedback = m_serial.LastError();
            m_data.Log(L"[Serial 오류] " + m_mcuFeedback);
        }
    }
    if (m_data.machine.connected && !m_serial.IsConnected())
    {
        m_data.SetSerialLink(false, m_serial.Generation());
        m_mcuFeedback = m_serial.LastError();
    }
    m_data.ExpireSerialStatus(now);
    // A modeless detail window can remain open while another main page is active.
    if(m_advanced&&m_advanced->GetSafeHwnd()&&m_advanced->IsWindowVisible())m_advanced->Refresh();
#ifdef MOBLE_PC_INTEGRATION
    if(m_vision)m_vision->Pump();
#endif
    if (m_serial.IsConnected() &&
        (m_lastSerialPoll == 0 || now - m_lastSerialPoll >= 1000))
    {
        // Background STATUS uses the same bounded writer and never replaces the
        // operator's STOP history. A queued STOP has priority over this query.
        m_lastSerialPoll = now;
        if (!m_serial.SendLine(L"STATUS"))
        {
            m_mcuFeedback = m_serial.LastError();
            m_data.Log(L"[Serial 조회 오류] " + m_mcuFeedback);
        }
    }
}

void CConfigDlg::PumpWorkOrders(){
    const auto revision=m_data.work.revision;
    WorkOrderEvent event;while(m_workOrders.TryPop(event))m_data.ApplyWorkOrderEvent(event,GetTickCount64());
    m_data.ExpireWorkOrder(GetTickCount64());
    const auto state=m_data.machine.reportedMcuState;
    if(revision!=m_data.work.revision&&m_data.machine.connected&&!m_data.machine.stopRequested&&
        !state.IsEmpty()&&state!=L"IDLE"&&state!=L"STOPPED"&&state!=L"FAULT"&&state!=L"WAIT_CLEAR"){
        m_data.Log(L"[작업 변경/실패] 진행 중 회차 취소 및 STOP 요청 · 자동 재출발 없음");
        m_commands.Submit(L"AUTO_STOP");
    }
}

LRESULT CConfigDlg::OnAdvancedCommand(WPARAM id,LPARAM){OnPrepare(static_cast<UINT>(id));return 0;}
void CConfigDlg::OnOperatorAction(UINT id){
    if(id==2494){if(!m_advanced)m_advanced=std::make_unique<CAdvancedMcuDlg>(m_data,m_commands,this);m_advanced->Open();return;}
    const auto action=id==2491?CCommandManager::OperatorAction::Prepare:id==2492?CCommandManager::OperatorAction::NextInspection:CCommandManager::OperatorAction::Recover;
    if(!m_commands.CanBeginOperatorAction(action))return;
    CString prompt=id==2491?L"운전 준비를 요청합니다. 필요한 HOME1/2는 실제 서보를 움직입니다. 기구 간섭과 전원 차단 수단을 확인했습니까? START는 실행하지 않습니다.":
        id==2492?L"제품 수거와 메인·보조 벨트·슈트의 비움을 직접 확인했습니까? 확인 후 현재 회차만 정리합니다. 자동 START하지 않습니다.":
        L"오류 원인을 조치하고 제품·벨트·슈트·분류 장치가 비었으며 실제로 정지했는지 확인했습니까? ESTOP 등 MCU 거부 시 중단합니다. 복구 후 HOME/LIVE/START는 실행하지 않습니다.\nMCU 원인: "+m_data.machine.faultMessage;
    if(AfxMessageBox(prompt,MB_YESNO|MB_ICONQUESTION)!=IDYES)return;
    GUID guid{};CString session=L"PC";if(FAILED(CoCreateGuid(&guid)))return;
    wchar_t text[40]{};StringFromGUID2(guid,text,40);
    for(wchar_t c:text)if((c>=L'0'&&c<=L'9')||(c>=L'A'&&c<=L'F')){session+=c;if(session.GetLength()==16)break;}
    m_commands.BeginOperatorAction(action,true,session);NotifyParent();
}

std::int64_t CConfigDlg::RequestedPassage() const{
    if(m_querySelection==0)return 0;
    CString value;GetDlgItemText(2416,value);value.Trim();if(value.IsEmpty())return -1;
    std::int64_t n=0;for(int index=0;index<value.GetLength();++index){const wchar_t c=value[index];if(c<L'0'||c>L'9'||n>(INT64_MAX-(c-L'0'))/10)return -1;n=n*10+c-L'0';}
    return n>0?n:-1;
}
void CConfigDlg::OnQueryAccepted(){auto* combo=static_cast<CComboBox*>(Control(2412));if(combo->GetCurSel()>=0&&combo->GetCurSel()<=1)m_querySelection=combo->GetCurSel();Refresh();}
void CConfigDlg::OnQueryCancelled(){static_cast<CComboBox*>(Control(2412))->SetCurSel(m_querySelection);}
void CConfigDlg::OnApiStop(){if(GetParent())GetParent()->PostMessage(WM_APP+43);}
