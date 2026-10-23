#include "pch.h"
#include "CMonitoringDlg.h"
#include "../resource.h"
#include "../Communication/CInspectionParser.h"

namespace
{
// The panel header is 38 units high; center the 30-unit row in its 42-unit body.
constexpr int ProcessRowTop = 44, ProcessRowBottom = 74;
CString PinNumbers(const std::vector<int>& pins)
{
    CString text;
    for (int pin : pins)
    {
        CString value; value.Format(L"%d", pin);
        if (!text.IsEmpty()) text += L", "; text += value;
    }
    return text;
}
CString BundlePins(const ApiInspectionSnapshot& snapshot)
{
    if (snapshot.componentType == L"CAMERA_MODULE") return L"해당 없음";
    CString result;
    for (const auto& camera : snapshot.cameras)
    {
        if (camera.missingPins.empty()) continue;
        if (!result.IsEmpty()) result += L" / "; result += camera.role + L" " + PinNumbers(camera.missingPins);
    }
    return result.IsEmpty() ? snapshot.executionStatus == L"COMPLETED" ? CString(L"없음") : CString(L"미확정") : result;
}
CString BundleDefects(const ApiInspectionSnapshot& snapshot)
{
    CString text; std::vector<CString> codes;
    for (const auto& camera : snapshot.cameras)
        for (const auto& code : camera.defectCodes)
        {
            bool seen = false; for (const auto& existing : codes) if (existing == code) { seen = true; break; }
            if (!seen) codes.push_back(code);
        }
    for (const auto& code : codes) { if (!text.IsEmpty()) text += L", "; text += ApiDefectLabel(code); }
    return !text.IsEmpty() ? text : snapshot.executionStatus == L"COMPLETED" ? CString(L"없음") : CString(L"미확정");
}
CString Output(const CString& code, bool known, bool auxiliary)
{
    if (!known) return L"확인 불가";
    if (!auxiliary && code.Left(3) == L"PWM")
    {
        CString pwm = code;
        const int suffix = pwm.Find(L" ("); if (suffix >= 0) pwm = pwm.Left(suffix);
        pwm.Replace(L"PWM=", L"PWM "); pwm.Replace(L"PWM:", L"PWM ");
        return pwm;
    }
    if (code == L"STOP") return L"정지";
    if (code == L"RUN" || code == L"FORWARD") return auxiliary ? L"정회전" : L"정방향";
    if (code == L"REVERSE" && auxiliary) return L"역회전";
    return L"확인 불가";
}
CString ShortReadReason(const CDataManager& data)
{
    const CString error = data.apiReadError;
    if (data.apiReadHttpStatus == 503) return L"서버 처리 오류";
    if (data.apiReadHttpStatus == 401 || data.apiReadHttpStatus == 403) return L"접근 권한 확인";
    if (data.apiReadHttpStatus >= 500) return L"서버 오류";
    if (data.apiReadHttpStatus > 0 && data.apiReadHttpStatus != 200)
    {
        CString reason; reason.Format(L"HTTP %d", data.apiReadHttpStatus); return reason;
    }
    if (error.Find(L"시간") >= 0 || error.Find(L"timeout") >= 0) return L"응답 시간 초과";
    if (error.Find(L"JSON") >= 0 || error.Find(L"필드") >= 0 || error.Find(L"형식") >= 0) return L"응답 형식 오류";
    return L"서버 응답 확인";
}
CString ShortBlockedReason(const CDataManager& data, const CString& blocked)
{
    const auto& machine = data.machine;
    if (!machine.connected) return L"Arduino 연결 필요";
    if (!machine.fresh) return L"MCU 상태 수신 필요";
    if (machine.faultCode || machine.state == L"FAULT")
    {
        CString fault = L"설비 오류";
        if (machine.faultCode) fault.Format(L"설비 오류 · 코드 %d", machine.faultCode);
        if (!machine.faultMessage.IsEmpty()) fault += L" · " + machine.faultMessage.Left(70);
        return fault;
    }
    if (blocked.IsEmpty()) return L"시작 가능";
    if (blocked.Find(L"다음 단계") >= 0 || blocked.Find(L"지원") >= 0) return L"자동 운전 연결 필요";
    if (blocked.Find(L"ACK") >= 0 || blocked.Find(L"명령") >= 0) return L"명령 처리 중";
    if (blocked.Find(L"AUTO") >= 0) return L"AUTO 모드 확인 필요";
    if (blocked.Find(L"컨베이어") >= 0) return L"컨베이어 정지 확인 필요";
    if (blocked.Find(L"검사 종료") >= 0) return L"현재 공정 종료 대기";
    if (blocked.Find(L"카메라") >= 0) return L"검사 카메라 확인 필요";
    if (blocked.Find(L"API") >= 0 || (blocked.Find(L"서버") >= 0 && blocked.Find(L"작업") < 0 && blocked.Find(L"레시피") < 0 && blocked.Find(L"제품") < 0)) return L"검사 서버 연결 필요";
    if (blocked.Find(L"레시피") >= 0) return L"적용 레시피 확인 필요";
    if (blocked.Find(L"제품") >= 0) return L"제품 종류 확인 필요";
    if (blocked.Find(L"작업") >= 0) return L"작업 상태 확인 필요";
    return L"운전 조건 확인 필요";
}
CString OperatorAction(const CDataManager& data, const CString& reason)
{
    if (reason == L"시작 가능") return L"자동 시작을 눌러 주세요.";
    if (!data.machine.connected) return L"점검·설정에서 Arduino를 연결해 주세요.";
    if (!data.machine.fresh) return L"점검·설정에서 통신 상태를 확인해 주세요.";
    if (data.machine.faultCode || data.machine.state == L"FAULT") return L"장비 오류를 확인하고 점검해 주세요.";
    if (reason == L"자동 운전 연결 필요") return L"현재는 상태 확인과 운전 정지를 사용할 수 있습니다.";
    if (reason == L"명령 처리 중" || reason == L"현재 공정 종료 대기") return L"처리 완료 후 상태를 확인해 주세요.";
    return L"점검·설정에서 운전 조건을 확인해 주세요.";
}
}

BEGIN_MESSAGE_MAP(CMonitoringDlg, CHmiPage)
    ON_CONTROL_RANGE(BN_CLICKED,2180,2182,&CMonitoringDlg::OnOperatorAction)
    ON_WM_SIZE()
    ON_WM_CTLCOLOR()
    ON_BN_CLICKED(2140, &CMonitoringDlg::OnPreviewCamera)
    ON_BN_CLICKED(2141, &CMonitoringDlg::OnQualityDetails)
END_MESSAGE_MAP()

CMonitoringDlg::CMonitoringDlg(CDataManager& data, CCommandManager& commands, CWnd* parent)
    : CHmiPage(IDD_MONITORING_DLG, data, commands, parent) {}

void CMonitoringDlg::Build()
{
    Panel({0, 0, 1660, 80}, L"공정 진행");
    Text(FlowStatus, L"상태 확인 불가", {111, 8, 680, 30}, 9, Hmi::Ink, true).ModifyStyle(0, SS_CENTERIMAGE);
    m_flow.Create(L"", WS_CHILD | WS_VISIBLE, {14, ProcessRowTop, 1405, ProcessRowBottom}, this, 2150);
    Button(PreviewCamera, L"실시간 카메라 확인", {1430, ProcessRowTop, 1644, ProcessRowBottom}, Hmi::Tone::Blue);
    const int left[] = {0, 558, 1116}, right[] = {546, 1104, 1660};
    const UINT images[] = {TopImage, LeftImage, RightImage};
    const wchar_t* channels[] = {L"TOP", L"LEFT", L"RIGHT"};
    const wchar_t* titles[] = {L"TOP · 상부 검사", L"LEFT · 좌측 검사", L"RIGHT · 우측 검사"};
    for (int i = 0; i < 3; ++i)
    {
        Panel({left[i], 92, right[i], 392}, titles[i]);
        ApiImage(images[i], {left[i] + 1, 130, right[i] - 1, 355}, channels[i]);
        Text(CameraStateFirst + i, L"검사 대기", {left[i] + 14, 361, right[i] - 14, 386}, 10, Hmi::Ink, true);
    }
    Panel({0, 404, 820, 574}, L"최근 검사 결과");
    Text(InspectionNote, L"결과 수신 대기", {185, 412, 802, 437}, 9, Hmi::Ink)
        .ModifyStyle(SS_TYPEMASK, SS_RIGHT | SS_CENTERIMAGE | SS_ENDELLIPSIS);
    const auto center = [](CStatic& text) {
        text.ModifyStyle(SS_TYPEMASK, SS_CENTER | SS_CENTERIMAGE | SS_ENDELLIPSIS);
    };
    center(Text(ResultLabelFirst, L"최종 판정", {16, 452, 204, 474}, 9, Hmi::Ink, true));
    center(Text(FinalResult, L"—", {16, 480, 204, 562}, 20, Hmi::Ink, true));
    const wchar_t* resultLabels[] = {L"검사 ID", L"제품", L"불량 유형", L"누락 핀"};
    const UINT resultValues[] = {InspectionTitle, Product, Detail, MissingPins};
    for (int i = 0; i < 4; ++i)
    {
        const int x = i % 2 == 0 ? 224 : 522;
        const int rightEdge = i % 2 == 0 ? 500 : 802;
        const int y = i < 2 ? 452 : 512;
        center(Text(ResultLabelFirst + 1 + i, resultLabels[i], {x, y, rightEdge, y + 22}, 9, Hmi::Ink));
        auto& value = Text(resultValues[i], L"—", {x, y + 24, rightEdge, y + 50}, 10, Hmi::Ink, true);
        center(value); value.ModifyStyle(0, SS_NOTIFY);
    }
    if (m_resultTips.Create(this, TTS_ALWAYSTIP | TTS_NOPREFIX))
    {
        m_resultTips.SetMaxTipWidth(560);
        m_resultTips.SetDelayTime(TTDT_AUTOPOP, 12000);
        for (const UINT id : resultValues) m_resultTips.AddTool(Control(id), L"—");
    }
    Panel({832, 404, 1660, 574}, L"품질 현황");
    Text(QualityStatus, L"", {942, 412, 1476, 437}, 9, Hmi::Ink);
    Button(QualityDetails, L"품질 알림", {1490, 412, 1644, 441});
    for (int i = 0; i < 3; ++i)
    {
        const int x = 844 + i * 272;
        m_qualityCards[static_cast<size_t>(i)].Create(L"", WS_CHILD | WS_VISIBLE, {x, 446, x + 266, 565}, this, 2151 + i);
    }
    Panel({0, 586, 820, 734}, L"운전 상태");
    Text(MachineTitle, L"운전 시작 불가", {16, 630, 220, 654}, 11, Hmi::Amber, true).ModifyStyle(0, SS_CENTERIMAGE);
    Text(ReadinessReason, L"Arduino 연결 필요", {230, 630, 802, 654}, 10, Hmi::Ink, true).ModifyStyle(0, SS_CENTERIMAGE);
    Text(SideEstimate, L"점검·설정에서 Arduino를 연결해 주세요.", {16, 660, 802, 682}, 10, Hmi::Ink).ModifyStyle(0, SS_CENTERIMAGE);
    Text(OutputStates, L"", {16, 688, 802, 709}, 9, Hmi::Ink).ModifyStyle(0, SS_CENTERIMAGE);
    Text(CountSummary, L"", {720, 8, 1405, 30}, 9, Hmi::Ink, true).ModifyStyle(0, SS_CENTERIMAGE);
    Panel({832, 586, 1660, 734}, L"서버 · 수신 상태");
    const wchar_t* names[] = {L"검사 서버", L"검사 결과", L"검사 이미지"};
    const UINT controls[] = {SaveLocal, SendServer, SaveDatabase};
    for (int i = 0; i < 3; ++i)
    {
        const int x = 848 + i * 268;
        Text(2124 + i, names[i], {x, 630, x + 250, 652}, 10, Hmi::Ink).ModifyStyle(0, SS_CENTERIMAGE);
        Text(controls[i], L"대기", {x, 660, x + 250, 684}, 11, Hmi::Ink, true).ModifyStyle(0, SS_CENTERIMAGE);
    }
    Text(StorageReceipt, L"", {848, 704, 1644, 726}, 9, Hmi::Ink).ModifyStyle(0, SS_CENTERIMAGE);
    Button(2180,L"운전 준비",{16,704,222,733},Hmi::Tone::Blue);
    Button(2181,L"비움 확인·다음 검사 준비",{230,704,570,733});
    Button(2182,L"오류 복구",{578,704,802,733});
    ArrangeWidgets();
}

void CMonitoringDlg::ArrangeWidgets()
{
    CRect client; GetClientRect(client); if (client.IsRectEmpty()) return;
    const double sx = client.Width() / 1660.0, sy = client.Height() / 740.0;
    const auto scaled = [sx, sy](CRect rect) { return CRect(static_cast<int>(rect.left * sx), static_cast<int>(rect.top * sy), static_cast<int>(rect.right * sx), static_cast<int>(rect.bottom * sy)); };
    if (m_flow.GetSafeHwnd()) m_flow.MoveWindow(scaled({14, ProcessRowTop, 1405, ProcessRowBottom}), FALSE);
    for (size_t i = 0; i < m_qualityCards.size(); ++i)
    {
        const int x = 844 + static_cast<int>(i) * 272;
        if (m_qualityCards[i].GetSafeHwnd()) m_qualityCards[i].MoveWindow(scaled({x, 446, x + 266, 565}), FALSE);
    }
}
void CMonitoringDlg::OnSize(UINT type, int cx, int cy) { CHmiPage::OnSize(type, cx, cy); ArrangeWidgets(); }
HBRUSH CMonitoringDlg::OnCtlColor(CDC* dc, CWnd* control, UINT type)
{
    const auto brush = CHmiPage::OnCtlColor(dc, control, type);
    if (type == CTLCOLOR_STATIC && (control->GetDlgCtrlID() == FlowStatus || control->GetDlgCtrlID() == InspectionNote))
    {
        dc->SetBkColor(RGB(248, 250, 252));
        return static_cast<HBRUSH>(m_flowHeaderBackground.GetSafeHandle());
    }
    return brush;
}
void CMonitoringDlg::OnPreviewCamera() { if (GetParent()) GetParent()->PostMessage(WM_APP + 44); }
void CMonitoringDlg::OnQualityDetails() { if (GetParent()) GetParent()->PostMessage(WM_APP + 45); }

BOOL CMonitoringDlg::PreTranslateMessage(MSG* message)
{
    if (m_resultTips.GetSafeHwnd()) m_resultTips.RelayEvent(message);
    return CHmiPage::PreTranslateMessage(message);
}

void CMonitoringDlg::SetResultValue(UINT id, const CString& value)
{
    CString previous; Control(id)->GetWindowText(previous);
    if (previous == value) return;
    SetText(id, value);
    if (m_resultTips.GetSafeHwnd()) m_resultTips.UpdateTipText(value, Control(id));
}

void CMonitoringDlg::Refresh()
{
    if (!Control(TopImage)) return;
    SetText(2124,L"검사 서버");SetText(2125,L"검사 결과");SetText(2126,L"검사 이미지");
    const auto& current=m_data.currentInspection;
    const bool local=current.hasContext && current.inspection!=nullptr;
    const auto snapshot=local?current.inspection:m_data.apiInspection;
    const bool stale=local?current.stale:m_data.apiInspectionStale;
    const auto sequence=local?static_cast<std::uint64_t>(current.context.request):m_data.apiInspectionSequence;
    m_flow.SetState(m_data.machine); SetText(FlowStatus, m_flow.StateText());
    const UINT images[] = {TopImage, LeftImage, RightImage};
    bool waiting = !snapshot, failedImage = false, anyImage = false, applicable = false;
    CString failedChannel;
    for (size_t i = 0; i < 3; ++i)
    {
        const ApiCameraResult* camera = snapshot ? &snapshot->cameras[i] : nullptr;
        auto* image = static_cast<CHmiApiImage*>(Control(images[i]));
        image->SetInspection(snapshot.get(), camera, sequence, stale);
        CString state = camera ? ApiCameraStatusLabel(camera->status) : CString(L"검사 대기");
        if (camera && !camera->missingPins.empty()) state += L" · 누락 핀 " + PinNumbers(camera->missingPins);
        if (stale && camera) state = L"마지막 결과 · " + state;
        if (snapshot && snapshot->dataSource == L"DEMO") state = L"시험 · " + state;
        SetText(CameraStateFirst + static_cast<UINT>(i), state);
        SetTone(CameraStateFirst + static_cast<UINT>(i), stale || !camera ? Hmi::Tone::Amber : camera->status == L"PASS" ? Hmi::Tone::Green : camera->status == L"DEFECT" || camera->status == L"ERROR" ? Hmi::Tone::Red : Hmi::Tone::Neutral);
        if (!camera || camera->status == L"NOT_REQUIRED") continue;
        applicable = true;
        if (camera->status == L"PENDING" || camera->imageState == L"WAITING") waiting = true;
        if (image->HasLoadedImage()) anyImage = true;
        if (!image->DecodeError().IsEmpty() || camera->imageState == L"ERROR" || camera->imageState == L"MISSING")
        {
            failedImage = true; if (!failedChannel.IsEmpty()) failedChannel += L"/"; failedChannel += camera->role;
        }
    }
    SetText(FinalResult, snapshot ? ApiJudgmentLabel(*snapshot) : CString(L"—"));
    SetTone(FinalResult, !snapshot || stale ? Hmi::Tone::Amber : snapshot->executionStatus == L"FAULT" || snapshot->finalJudgment == L"DEFECT" ? Hmi::Tone::Red : snapshot->finalJudgment == L"PASS" ? Hmi::Tone::Green : Hmi::Tone::Amber);
    SetResultValue(InspectionTitle, snapshot ? snapshot->inspectionId : CString(L"—"));
    SetResultValue(Product, snapshot ? snapshot->componentType == L"CAMERA_MODULE" ? CString(L"카메라 모듈") : snapshot->componentType : CString(L"—"));
    SetResultValue(Detail, snapshot ? BundleDefects(*snapshot) : CString(L"—"));
    SetResultValue(MissingPins, snapshot ? BundlePins(*snapshot) : CString(L"—"));
    CString source = !snapshot ? CString(L"결과 수신 대기") : snapshot->dataSource == L"DEMO" ? CString(L"시험 결과") : CString(L"최근 검사 기록");
    if (snapshot && snapshot->dataSource == L"DATABASE" && m_data.apiResultPath != L"/api/v1/mfc/inspections/latest") source = L"조회한 검사 기록";
    if (snapshot && stale) source = m_data.apiConnected ? L"최신 확인 불가 · 마지막 결과" : L"연결 끊김 · 마지막 결과";
    if (m_data.apiResultState == L"EMPTY") source = snapshot ? L"검사 기록 없음 · 마지막 결과" : L"검사 기록 없음";
    if (m_data.apiResultState == L"STOPPED") source = snapshot ? L"조회 중지 · 마지막 결과" : L"조회 중지";
    if(local)source=L"현재 회차 · "+current.stateText;
    SetText(InspectionNote, source);
    const auto& cards = m_data.quality.Cards();
    bool qualityAvailable = false, qualityCollecting = false;
    for (size_t i = 0; i < cards.size(); ++i)
    {
        m_qualityCards[i].SetCard(cards[i]);
        if (cards[i].level != QualityLevel::Unavailable) qualityAvailable = true;
        if (cards[i].level == QualityLevel::Collecting) qualityCollecting = true;
    }
    SetText(QualityStatus, !qualityAvailable ? L"집계 수신 대기" : qualityCollecting ? L"최근 60분 · 수집 중" : L"최근 60분");
    static_cast<CHmiButton*>(Control(QualityDetails))->SetNotificationCount(m_data.quality.UnreadCount());
    const auto& machine = m_data.machine;
    const bool known = machine.connected && machine.fresh;
    const CString blocked = m_data.StartBlockedReason(m_commands.IsPending());
    const CString reason = ShortBlockedReason(m_data, blocked);
    const bool fault = known && (machine.faultCode || machine.state == L"FAULT");
    const bool running = known && !machine.stopRequested && (machine.state == L"RUNNING" || m_flow.ActiveStep() > 0);
    SetText(MachineTitle, fault ? L"설비 오류" : running ? L"공정 진행 중" : m_flow.ActiveStep() == 0 ? L"투입 대기" : blocked.IsEmpty() ? L"운전 준비 완료" : L"운전 시작 불가");
    SetTone(MachineTitle, fault ? Hmi::Tone::Red : running || blocked.IsEmpty() ? Hmi::Tone::Green : Hmi::Tone::Amber);
    SetText(ReadinessReason, running && !fault ? m_flow.StateText() : reason);
    SetText(SideEstimate, !m_commands.OperatorNotice().IsEmpty()?m_commands.OperatorNotice():blocked);
    SetText(OutputStates, L"메인 출력 " + Output(machine.mainConveyor, known, false) + L"    보조 출력 " + Output(machine.subConveyor, known, true) +
        L"    TOP " + (!known || !machine.topIrKnown ? CString(L"확인 불가") : machine.topIr ? CString(L"감지") : CString(L"미감지")) +
        L"    SIDE " + (!known || !machine.sideIrKnown ? CString(L"확인 불가") : machine.sideIr ? CString(L"감지") : CString(L"미감지")));
    const bool showProduction = m_data.productionReceived && !m_data.productionScope.IsEmpty();
    Control(CountSummary)->ShowWindow(showProduction?SW_SHOW:SW_HIDE);
    Enable(2180,m_commands.CanBeginOperatorAction(CCommandManager::OperatorAction::Prepare));
    Enable(2181,m_commands.CanBeginOperatorAction(CCommandManager::OperatorAction::NextInspection));
    Enable(2182,m_commands.CanBeginOperatorAction(CCommandManager::OperatorAction::Recover));
    if (showProduction)
    {
        CString counts; counts.Format(L"%s    검사 %d   정상 %d   불량 %d   보류 %d", m_data.productionScope.GetString(), m_data.production.total, m_data.production.pass, m_data.production.defect, m_data.production.hold);
        SetText(CountSummary, counts);
    }
    const CString server = m_data.apiResultState == L"STOPPED" ? L"조회 중지" : m_data.apiConnected ? L"서버 연결됨" :
        m_data.apiResultState == L"ERROR" ? m_data.apiEverConnected ? L"연결 끊김" : L"연결 실패" :
        m_data.apiEverConnected ? L"연결 끊김" : m_data.apiPolling ? L"연결 확인 중" : L"미연결";
    CString result = L"수신 대기";
    if (m_data.apiResultState == L"RECEIVED") result = stale ? L"마지막 결과" : L"결과 수신";
    else if (m_data.apiResultState == L"EMPTY") result = L"검사 기록 없음";
    else if (m_data.apiResultState == L"ERROR") result = m_data.apiConnected ? L"조회 실패" : m_data.apiEverConnected ? L"연결 끊김" : L"연결 실패";
    else if (m_data.apiResultState == L"STOPPED") result = L"조회 중지";
    const CString imageState = failedImage ? L"수신 실패 · " + failedChannel : stale && anyImage ? CString(L"마지막 이미지") : waiting ? CString(L"수신 대기") : anyImage ? CString(L"수신 완료") : !applicable ? CString(L"해당 없음") : CString(L"이미지 없음");
    SetText(SaveLocal, server); SetText(SendServer, result); SetText(SaveDatabase, imageState);
    SetTone(SaveLocal, m_data.apiConnected ? Hmi::Tone::Green : Hmi::Tone::Amber);
    SetTone(SendServer, m_data.apiResultState == L"ERROR" ? Hmi::Tone::Red : m_data.apiResultState == L"RECEIVED" && !stale ? Hmi::Tone::Green : Hmi::Tone::Neutral);
    SetTone(SaveDatabase, failedImage ? Hmi::Tone::Red : anyImage && !stale && !waiting ? Hmi::Tone::Green : Hmi::Tone::Neutral);
    CString detail;
    if (m_data.apiResultState == L"ERROR") detail = L"검사 결과 조회 실패 · " + ShortReadReason(m_data);
    else if (!m_data.apiLastResultAt.IsEmpty()) detail = L"최근 수신  " + m_data.apiLastResultAt;
    SetText(StorageReceipt, detail);
    if(local && m_data.pcInspectionOwner){
        SetText(2124,L"PC 검사 이미지");SetText(2125,L"검사 업로드");SetText(2126,L"DB 저장 응답");
        SetText(SaveLocal,L"메모리 검사 이미지");SetText(SendServer,L"별도 전송 작업");
        SetText(SaveDatabase,m_data.liveStorageText);
        CString trace;trace.Format(L"회차에 고정된 서버 작업 %d · 저장 응답 대기 / 물리 배출과 별도",current.serverWorkOrderId);
        for(const auto& saved:m_data.workStorage)if(saved.inspectionId==current.inspection->inspectionId)
            trace.Format(L"서버 작업 %d → DB 회차 %s · 물리 배출 확인과 별도",saved.workId,saved.dbPassageId.IsEmpty()?L"미저장":saved.dbPassageId.GetString());
        SetText(StorageReceipt,trace);
    }
}

void CMonitoringDlg::OnOperatorAction(UINT id){if(GetParent())GetParent()->SendMessage(WM_APP+46,id-2180+2491);}
