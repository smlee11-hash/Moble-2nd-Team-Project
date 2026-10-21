#include "pch.h"
#include "../resource.h"
#include "CManualDlg.h"
#include "../Core/CDataManager.h"
#include "../Core/CCommandManager.h"

namespace
{
CString CommandLabel(const CommandResult& command)
{
    if (command.command == L"SET_MODE")
        return command.argument == L"MANUAL" ? L"MANUAL 전환" : L"AUTO 복귀";
    if (command.command == L"MAIN_RUN") return L"메인 정방향 운전";
    if (command.command == L"MAIN_STOP") return L"메인 정지";
    if (command.command == L"AUX_FORWARD") return L"보조 정회전";
    if (command.command == L"AUX_REVERSE") return L"보조 역회전";
    if (command.command == L"AUX_STOP") return L"보조 정지";
    if (command.command == L"SERVO_TEST")
    {
        if (command.argument == L"1") return L"서보모터1 시험";
        if (command.argument == L"2") return L"서보모터2 시험";
        if (command.argument == L"3") return L"서보모터3 시험";
        return L"서보 시험";
    }
    if (command.command == L"AUTO_START") return L"자동 시작";
    if (command.command == L"AUTO_STOP" || command.command == L"!") return L"운전 정지";
    return command.command;
}

CString PhaseLabel(const CString& phase)
{
    if (phase == L"QUEUED") return L"요청 접수 · 송신 대기";
    if (phase == L"WRITTEN") return L"OS 송신 완료 · 보고 대기";
    if (phase == L"REPORT_RECEIVED") return L"조회 보고 수신";
    if (phase == L"HALT_REPORTED") return L"HALT 보고 수신";
    if (phase == L"SENT") return L"요청 전송";
    if (phase == L"ACK_ACCEPTED") return L"ACK 수락 · 상태 보고 대기";
    if (phase == L"STATUS_RECEIVED") return L"상태 보고 수신";
    if (phase == L"REJECTED") return L"요청 거부";
    if (phase == L"OUTCOME_UNKNOWN") return L"결과 확인 불가";
    return L"대기";
}
}

BEGIN_MESSAGE_MAP(CManualDlg, CHmiPage)
    ON_CONTROL_RANGE(BN_CLICKED, IdRequestManual, IdServo3, &CManualDlg::OnManualAction)
END_MESSAGE_MAP()

CManualDlg::CManualDlg(CDataManager& data, CCommandManager& commands, CWnd* parent)
    : CHmiPage(IDD_MANUAL_DLG, data, commands, parent)
{
}

void CManualDlg::Build()
{
    Panel({0, 0, 398, 348}, L"점검 모드", L"Arduino 최종 허용");
    Text(IdMode, L"모드 확인 불가", {20, 52, 378, 76}, 10, Hmi::Amber, true);
    Button(IdRequestManual, L"점검 모드 진입", {20, 88, 160, 122}, Hmi::Tone::Blue);
    Button(IdRequestAuto, L"AUTO 복귀", {172, 88, 290, 122});
    Text(IdModeHint, L"수동 제어 차단 · 최신 상태 확인 필요", {20, 138, 378, 182}, 9, Hmi::Amber, true);
    Text(IdPhase, L"요청 없음", {20, 198, 378, 238}, 9, Hmi::Ink);
    Text(IdAck, L"ACK: 대기", {20, 248, 378, 272}, 9, Hmi::Muted);
    Text(IdReportedStatus, L"상태 보고: 대기", {20, 280, 378, 304}, 9, Hmi::Muted);
    Text(IdReason, L"", {20, 314, 378, 340}, 9, Hmi::Amber);

    Panel({410, 0, 808, 348}, L"메인 컨베이어", L"단방향");
    Text(IdMainState, L"상태 확인 불가", {430, 52, 788, 76}, 10, Hmi::Amber, true);
    Button(IdMainRun, L"정방향 운전", {430, 88, 560, 122}, Hmi::Tone::Blue);
    Button(IdMainStop, L"정지", {572, 88, 662, 122}, Hmi::Tone::Red);
    Text(0, L"현재 상태는 Arduino의 구동 출력 보고입니다.", {430, 144, 788, 188}, 9, Hmi::Muted);
    Text(IdNotice, L"미연결 상태에서는 장비 시험을 실행할 수 없습니다.",
        {430, 222, 788, 286}, 9, Hmi::Muted);

    Panel({820, 0, 1218, 348}, L"보조 컨베이어", L"양방향");
    Text(IdAuxState, L"상태 확인 불가", {840, 52, 1198, 76}, 10, Hmi::Amber, true);
    Button(IdAuxForward, L"정회전", {840, 88, 944, 122}, Hmi::Tone::Blue);
    Button(IdAuxReverse, L"역회전", {956, 88, 1060, 122}, Hmi::Tone::Blue);
    Button(IdAuxStop, L"정지", {1072, 88, 1162, 122}, Hmi::Tone::Red);
    Text(0, L"방향 변경은 정지 출력 보고를 확인한 뒤 허용합니다.",
        {840, 144, 1198, 188}, 9, Hmi::Muted);
    Text(0, L"AUTO 운전 또는 검사 중에는 점검 출력을 차단합니다.",
        {840, 222, 1198, 266}, 9, Hmi::Muted);

    Panel({1230, 0, 1660, 348}, L"서보모터 3개", L"MCU 장치 대응 확인 필요");
    Text(IdServoState, L"서보 출력 보고: 상태 확인 불가", {1250, 52, 1640, 76}, 9, Hmi::Amber, true);
    Button(IdServo1, L"서보모터1", {1250, 88, 1490, 122});
    Button(IdServo2, L"서보모터2", {1250, 134, 1490, 168});
    Button(IdServo3, L"서보모터3", {1250, 180, 1490, 214});
    Text(0, L"메인·보조 컨베이어가 모두 정지한 뒤 시험합니다.",
        {1250, 222, 1640, 266}, 9, Hmi::Muted);
    Text(0, L"최종 인터록 허용은 Arduino에서 판단합니다.",
        {1250, 290, 1640, 332}, 9, Hmi::Muted);
}
void CManualDlg::Refresh()
{
    const auto& machine = m_data.machine;
    const bool known = machine.connected && machine.fresh;
    const bool noFault = known && machine.faultCode == 0 && machine.state != L"FAULT";
    const bool stopped = known && machine.state == L"STOPPED" && !machine.inspectionBusy;
    const bool beltsStopped = known && machine.mainConveyor == L"STOP" && machine.subConveyor == L"STOP";
    const bool manual = known && machine.mode == L"MANUAL";
    const bool pending = m_commands.IsPending();
    const bool available = m_data.simulation && noFault && stopped && manual && !pending;
    const bool modeChange = m_data.simulation && noFault && stopped && beltsStopped && !pending;

    CString mode = L"모드 확인 불가";
    if (known && (machine.mode == L"AUTO" || machine.mode == L"MANUAL")) mode = machine.mode;
    else if (known && machine.mode == L"BENCH") mode = L"BENCH · MCU 시험 모드";
    else if (known && machine.mode == L"LIVE") mode = L"LIVE · MCU 검사 연동 모드";
    SetText(IdMode, mode);
    SetTone(IdMode, known ? Hmi::Tone::Blue : Hmi::Tone::Amber);

    CString permission;
    if (!known) permission = L"수동 제어 차단 · 최신 상태 확인 필요";
    else if (!m_data.simulation) permission = L"현재 MCU 연결: 수동 구동 명령 미지원";
    else if (!noFault) permission = L"수동 시험 차단 · 설비 FAULT 확인";
    else if (!stopped) permission = L"수동 제어 차단 · 운전 또는 검사 진행 중";
    else if (!manual) permission = L"수동 제어 차단 · MANUAL 전환 필요";
    else if (pending) permission = L"명령 처리 중 · ACK / 상태 보고 대기";
    else permission = L"수동 시험 허용 (시연)";
    SetText(IdModeHint, permission);
    SetTone(IdModeHint, available ? Hmi::Tone::Green : Hmi::Tone::Amber);

    Enable(IdRequestManual, modeChange && machine.mode != L"MANUAL");
    Enable(IdRequestAuto, modeChange && machine.mode != L"AUTO");
    Enable(IdMainRun, available && machine.mainConveyor == L"STOP");
    Enable(IdAuxForward, available && machine.subConveyor == L"STOP");
    Enable(IdAuxReverse, available && machine.subConveyor == L"STOP");
    // Stops remain available under the command manager's demonstration FAULT policy.
    Enable(IdMainStop, m_data.simulation && known && manual && !pending && machine.mainConveyor != L"STOP");
    Enable(IdAuxStop, m_data.simulation && known && manual && !pending && machine.subConveyor != L"STOP");
    for (UINT id = IdServo1; id <= IdServo3; ++id) Enable(id, available && beltsStopped);

    CString mainState = L"상태 확인 불가";
    if (known && machine.mainConveyor == L"STOP") mainState = L"정지 출력";
    else if (known && machine.mainConveyor == L"RUN") mainState = L"정방향 출력";
    else if (known && machine.mainConveyor.Left(4) == L"PWM ") mainState = machine.mainConveyor;
    SetText(IdMainState, mainState);
    CString auxState = L"상태 확인 불가";
    if (known && machine.subConveyor == L"STOP") auxState = L"정지 출력";
    else if (known && machine.subConveyor == L"FORWARD") auxState = L"정회전 출력";
    else if (known && machine.subConveyor == L"REVERSE") auxState = L"역회전 출력";
    SetText(IdAuxState, auxState);
    SetText(IdServoState, !known ? L"서보 출력 보고: 상태 확인 불가" :
        machine.servoState == L"IDLE" ? CString(L"서보 출력 보고: 대기") : L"서보 출력 보고: " + machine.servoState);

    const auto& last = m_commands.Last();
    const bool stopRecord = last.command == L"!" || last.command == L"AUTO_STOP"
        || last.command == L"MAIN_STOP" || last.command == L"AUX_STOP";
    // Stored HALT is an earlier report, never proof that the current mechanism
    // is physically stopped. Reconnect/boot and freshness are checked separately.
    const bool pastHalt = !m_data.simulation && stopRecord && last.phase == L"HALT_REPORTED"
        && (!known || !machine.stopWritten || machine.reportedMcuState != L"STOPPED");
    CString phase = last.id.IsEmpty() ? L"요청 없음" : CommandLabel(last) + L" · " + PhaseLabel(last.phase);
    if (!m_data.simulation && !last.id.IsEmpty())
        phase = (pastHalt ? CString(L"과거 STOP 기록 · ") :
            stopRecord ? CString(L"마지막 STOP 기록 · ") : CString(L"마지막 명령 · ")) + PhaseLabel(last.phase);
    SetText(IdPhase, phase);
    CString ack = L"ACK: 대기";
    if (!last.id.IsEmpty())
    {
        if (last.phase == L"SENT") ack = L"ACK: 수락 응답 대기";
        else if (last.phase == L"ACK_ACCEPTED" || last.phase == L"STATUS_RECEIVED") ack = L"ACK: 수락 (시연)";
        else ack = L"ACK: " + last.ackText;
    }
    if (!m_data.simulation)
    {
        if (last.id.IsEmpty()) ack = L"송신 기록 없음";
        else if (last.phase == L"QUEUED") ack = L"송신 대기 · MCU 접수 미확인";
        else if (last.phase == L"WRITTEN" || last.phase == L"HALT_REPORTED" || last.phase == L"REPORT_RECEIVED")
            ack = L"OS 송신 완료 기록 · 개별 ACK 없음";
        else ack = L"송신/처리 결과 확인 불가";
    }
    SetText(IdAck, ack);
    CString status = L"상태 보고: 대기";
    if (last.phase == L"STATUS_RECEIVED") status = L"상태 보고: 출력 상태 수신 (시연)";
    else if (last.phase == L"SENT" || last.phase == L"ACK_ACCEPTED") status = L"상태 보고: 후속 상태 대기";
    else if (last.phase == L"OUTCOME_UNKNOWN") status = L"상태 보고: 결과 확인 불가";
    else if (last.phase == L"REJECTED") status = L"상태 보고: 새 상태 없음";
    if (!m_data.simulation)
    {
        status = L"현재 MCU 보고: " + (!known || machine.reportedMcuState.IsEmpty() ?
            CString(L"확인 불가") : machine.reportedMcuState);
        if (stopRecord) status += L" · 물리 정지 미확인";
    }
    SetText(IdReportedStatus, status);
    SetText(IdReason, last.reason);
    SetTone(IdPhase, pending || last.phase == L"OUTCOME_UNKNOWN" || last.phase == L"REJECTED" ?
        Hmi::Tone::Amber : Hmi::Tone::Blue);

}

void CManualDlg::OnManualAction(UINT id)
{
    CString command, argument;
    switch (id)
    {
    case IdRequestManual: command = L"SET_MODE"; argument = L"MANUAL"; break;
    case IdRequestAuto: command = L"SET_MODE"; argument = L"AUTO"; break;
    case IdMainRun: command = L"MAIN_RUN"; break;
    case IdMainStop: command = L"MAIN_STOP"; break;
    case IdAuxForward: command = L"AUX_FORWARD"; break;
    case IdAuxReverse: command = L"AUX_REVERSE"; break;
    case IdAuxStop: command = L"AUX_STOP"; break;
    case IdServo1: case IdServo2: case IdServo3:
        command = L"SERVO_TEST";
        // These are local demonstration role slots, not an agreed MCU wire ID.
        argument.Format(L"%u", id - IdServo1 + 1);
        break;
    default: return;
    }

    const bool submitted = m_commands.Submit(command, argument);
    SetText(IdNotice, submitted ? L"시험 요청 등록 (시연) · 출력 보고는 실제 동작 완료와 별개입니다." :
        L"요청 미등록 · 점검 모드의 처리 사유를 확인해 주세요.");
    SetTone(IdNotice, submitted ? Hmi::Tone::Blue : Hmi::Tone::Amber);
    Refresh();
    if (GetParent()) GetParent()->PostMessage(WM_APP + 40);
}

