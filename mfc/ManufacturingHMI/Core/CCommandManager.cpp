#include "pch.h"
#include "CCommandManager.h"

namespace
{
    bool IsStop(const CString& command)
    {
        return command == L"AUTO_STOP" || command == L"MAIN_STOP" || command == L"AUX_STOP";
    }
    bool IsServo(const CString& command)
    {
        return command == L"SERVO_DEFECT" || command == L"SERVO_HOLD"
            || command == L"SERVO_B" || command == L"SERVO_C" || command == L"SERVO_TEST";
    }
}

CCommandManager::CCommandManager(CDataManager& data) : m_data(data) {}
bool CCommandManager::IsPending() const { return m_pending; }
const CommandResult& CCommandManager::Last() const { return m_last; }

bool CCommandManager::CheckRequest(const CString& command, const CString& argument, CString& reason) const
{
    const auto& machine = m_data.machine;
    auto deny = [&reason](const wchar_t* text) { reason = text; return false; };
    if (!m_data.simulation) return deny(L"실제 전송 어댑터 미구현 · 시연 모드만 지원");
    if (!machine.connected || (!machine.fresh && !IsStop(command))) return deny(L"MCU 최신 상태 확인 불가");

    const bool known = command == L"AUTO_START" || command == L"SET_MODE"
        || command == L"MAIN_RUN" || command == L"AUX_FORWARD" || command == L"AUX_REVERSE"
        || IsStop(command) || IsServo(command);
    if (!known) return deny(L"지원하지 않는 명령 · 검사 결과 전달 규격은 미확정");
    if (command == L"SERVO_TEST" && argument != L"1" && argument != L"2"
        && argument != L"3" && argument != L"4")
        return deny(L"물리 서보 시험 번호는 1~4만 허용");

    // Demonstration policy: stop requests remain possible while FAULT is reported.
    // Sending/receiving a stop never clears that FAULT. Actual MCU policy is unconfirmed.
    if (IsStop(command))
    {
        if (command != L"AUTO_STOP" && machine.mode != L"MANUAL")
            return deny(L"개별 출력 정지는 MANUAL에서 요청 · 공통 운전 정지 사용 가능");
        return true;
    }
    if (machine.state == L"FAULT" || machine.faultCode != 0)
        return deny(L"설비 FAULT · 복구 절차와 인터록 확인 필요");
    if (command == L"AUTO_START")
    {
        if (machine.mode != L"AUTO") return deny(L"AUTO 모드 상태 보고 필요");
        if (machine.state != L"STOPPED" || machine.inspectionBusy)
            return deny(L"정지 상태와 검사 종료 확인 필요");
        if (machine.mainConveyor != L"STOP" || machine.subConveyor != L"STOP")
            return deny(L"두 컨베이어 정지 상태 확인 필요");
        if (!m_data.apiConnected || !m_data.job.active)
            return deny(L"가상 Flask 연결과 활성 작업 확인 필요");
        return true;
    }
    if (command == L"SET_MODE")
    {
        if (argument != L"AUTO" && argument != L"MANUAL") return deny(L"유효 모드는 AUTO / MANUAL");
        if (machine.state != L"STOPPED" || machine.inspectionBusy
            || machine.mainConveyor != L"STOP" || machine.subConveyor != L"STOP")
            return deny(L"모드 전환 전 운전 정지와 두 컨베이어 정지 보고 필요");
        return true;
    }
    if (machine.mode != L"MANUAL") return deny(L"개별 시험은 MANUAL 모드에서만 허용");
    if (machine.state != L"STOPPED" || machine.inspectionBusy)
        return deny(L"자동 공정 또는 검사 진행 중 · 수동 시험 제한");
    if (IsServo(command)
        && (machine.mainConveyor != L"STOP" || machine.subConveyor != L"STOP"))
        return deny(L"서보 시험 전 두 컨베이어 정지 보고 필요");
    if (command == L"AUX_FORWARD" && machine.subConveyor == L"REVERSE")
        return deny(L"역회전 → 정회전 전 보조 컨베이어 정지 확인 필요");
    if (command == L"AUX_REVERSE" && machine.subConveyor == L"FORWARD")
        return deny(L"정회전 → 역회전 전 보조 컨베이어 정지 확인 필요");
    return true;
}

bool CCommandManager::Submit(const CString& command, const CString& argument)
{
    if (!m_data.simulation)
    {
        const bool stop=IsStop(command);
        if (m_pending && !stop) {m_data.Log(L"Serial 조회 대기 중 · STOP은 우선 허용");return false;}
        if (!stop && command!=L"STATUS" && command!=L"HELP") {
            m_data.Log(L"실제 1단계 미지원: 구동/모드/검사 결과 명령");return false;
        }
        if (!m_sender || !m_data.machine.connected) {m_data.Log(L"Serial 미연결 · 명령 송신 불가");return false;}
        if (stop) {
            if(m_pending)m_data.Log(L"STOP 우선 접수 · 이전 명령 대기 무효화");
            m_pending=false;m_data.m_commandPending=false;
            m_data.MarkSerialStopRequested();
        }
        m_last={};m_last.id.Format(L"LOCAL-SERIAL-%05u",++m_sequence);
        m_last.command=stop?L"!":command;m_realStop=stop;m_written=false;m_acked=false;
        if(!m_sender(m_last.command)) {Unknown(L"송신 대기열 등록 실패 · 물리 정지 미확인");return false;}
        m_connectionEpoch=m_data.m_connectionEpoch;m_submittedAt=GetTickCount64();
        m_pending=true;m_data.m_commandPending=true;m_last.phase=L"QUEUED";
        m_last.ackText=L"송신 대기 · MCU 개별 명령 ACK 규약 없음";
        m_last.statusText=L"MCU 보고 대기 · 물리 완료 미확인";
        m_data.Log(L"[Serial 요청] "+m_last.id+L" "+m_last.command);
        return true;
    }
    if(m_pending && IsStop(command)) {
        m_data.Log(L"[시연] STOP 우선 접수 · 이전 명령 무효화");
        m_pending=false;m_data.m_commandPending=false;
    }
    if (m_pending)
    {
        m_data.Log(L"명령 요청 거부: 이전 명령의 ACK/후속 상태 대기 중");
        return false;
    }
    m_last = CommandResult{};
    m_last.id.Format(L"CMD-DEMO-%05u", ++m_sequence);
    m_last.command = command;
    m_last.argument = argument;
    m_acked = false;
    CString reason;
    if (!CheckRequest(command, argument, reason))
    {
        Reject(reason);
        return false;
    }
    m_submittedAt = GetTickCount64();
    m_connectionEpoch = m_data.m_connectionEpoch;
    m_pending = true;
    m_acked = false;
    m_data.m_commandPending = true;
    m_last.phase = L"SENT";
    m_last.ackText = L"가상 전송 · ACK 대기";
    m_last.statusText = L"후속 상태 미수신 · 출력 상태 변경 없음";
    m_data.Log(L"[가상 명령 요청] " + m_last.id + L" " + command
        + (argument.IsEmpty() ? L"" : L" " + argument));
    if (IsStop(command) && (m_data.machine.state == L"FAULT" || m_data.machine.faultCode != 0))
        m_data.Log(L"[시연 정책] FAULT 중 정지 요청 허용 · 실제 MCU 허용 규칙은 협의 필요");
    return true;
}

void CCommandManager::Reject(const CString& reason)
{
    m_pending = false;
    m_data.m_commandPending = false;
    m_last.phase = L"REJECTED";
    m_last.reason = reason;
    m_last.ackText = m_acked ? L"가상 ACK 수락 후 상태 적용 제한" : L"요청 거부 / 전송 전 또는 가상 MCU 거부";
    m_last.statusText = L"새 상태 수신 없음";
    m_data.Log(L"[명령 거부] " + m_last.id + L" " + reason);
}

void CCommandManager::Unknown(const CString& reason)
{
    m_pending = false;
    m_data.m_commandPending = false;
    m_last.phase = L"OUTCOME_UNKNOWN";
    m_last.reason = reason;
    if (!m_acked) m_last.ackText = L"ACK 미확인";
    m_last.statusText = L"명령 결과 확인 불가 · 마지막 보고값 보존";
    m_data.Log(L"[명령 결과 미확인] " + m_last.id + L" " + reason);
}

void CCommandManager::Tick(ULONGLONG now)
{
    if (!m_data.simulation) {
        if(m_pending && (!m_data.machine.connected || m_connectionEpoch!=m_data.m_connectionEpoch))
            Unknown(L"Serial 연결 세대 변경 · 자동 재전송 없음");
        if(m_pending && now>=m_submittedAt && now-m_submittedAt>=3000)
            Unknown(L"Serial 송신/MCU 보고 기한 초과 · 물리 결과 미확인");
        return; // Never generate demo ACK/outputs on the real path.
    }
    if (m_data.simulation && m_data.machine.connected && m_data.machine.fresh
        && now >= m_lastHeartbeat && now - m_lastHeartbeat >= 1000)
    {
        m_data.machine.lastReceived = NowText();
        m_lastHeartbeat = now;
    }
    if (!m_pending) return;
    if (!m_data.machine.connected || !m_data.machine.fresh
        || m_connectionEpoch != m_data.m_connectionEpoch)
    {
        Unknown(L"MCU 연결 또는 상태 유효성 소실 · 재연결만으로 완료 판정하지 않음");
        return;
    }
    if (now < m_submittedAt) return;
    const ULONGLONG elapsed = now - m_submittedAt;
    if (!m_acked && elapsed >= 400)
    {
        CString reason;
        if (!CheckRequest(m_last.command, m_last.argument, reason))
        {
            Reject(reason);
            return;
        }
        m_acked = true;
        m_last.phase = L"ACK_ACCEPTED";
        m_last.ackText = L"가상 MCU ACK: 수락 (ACCEPTED)";
        m_last.statusText = L"후속 상태 보고 대기 · ACK만으로 출력 표시 변경 안 함";
        m_data.Log(L"[가상 ACK 수락] " + m_last.id + L" · 실제 상태 보고와 별개");
        // Return even when timer delivery is late, so ACK and STATUS remain
        // observable in distinct UI message-loop iterations.
        return;
    }
    if (m_acked && elapsed >= 900)
    {
        CString reason;
        if (!CheckRequest(m_last.command, m_last.argument, reason))
        {
            Unknown(L"ACK 이후 상태 적용 전 조건 변경: " + reason);
            return;
        }
        ApplySimulatedStatus();
        m_pending = false;
        m_data.m_commandPending = false;
        m_last.phase = L"STATUS_RECEIVED";
        m_last.statusText = L"가상 MCU 후속 상태 수신 · 물리 동작 완료의 증거 아님";
        m_data.Log(L"[가상 STATUS 수신] " + m_last.id + L" · 출력 보고값 갱신");
    }
}

void CCommandManager::ApplySimulatedStatus()
{
    auto& machine = m_data.machine;
    const auto& command = m_last.command;
    if (command == L"AUTO_START")
    {
        machine.state = L"RUNNING";
        machine.mainConveyor = L"RUN";
        machine.processStep = L"WAIT_TOP_IR";
        // No automatic synthetic sensor event or AI classification is invented.
    }
    else if (command == L"AUTO_STOP")
    {
        if (machine.state != L"FAULT" && machine.faultCode == 0) machine.state = L"STOPPED";
        machine.mainConveyor = L"STOP";
        machine.subConveyor = L"STOP";
        machine.processStep = L"STOPPED";
        machine.inspectionBusy = false;
    }
    else if (command == L"SET_MODE") machine.mode = m_last.argument;
    else if (command == L"MAIN_RUN") machine.mainConveyor = L"RUN";
    else if (command == L"MAIN_STOP") machine.mainConveyor = L"STOP";
    else if (command == L"AUX_FORWARD") machine.subConveyor = L"FORWARD";
    else if (command == L"AUX_REVERSE") machine.subConveyor = L"REVERSE";
    else if (command == L"AUX_STOP") machine.subConveyor = L"STOP";
    else if (IsServo(command))
    {
        // Numbered physical tests do not infer a six-route-to-servo mapping.
        if (command == L"SERVO_TEST")
            machine.servoState = L"서보 " + m_last.argument + L" · 가상 출력 시험 보고";
        else // Retained only for compatibility with the earlier demonstration.
            machine.servoState = command.Mid(6) + L" · 가상 출력 시험 보고";
    }
    machine.lastReceived = NowText();
}

void CCommandManager::ObserveSerialEvent(const SerialEvent& event)
{
    if(m_data.simulation || event.generation!=m_data.machine.serialGeneration) return;
    if(event.kind==SerialEvent::Kind::Error) {
        if(m_pending)Unknown(L"Serial I/O 오류 · 정지/출력 미확인");
        return;
    }
    if(!m_pending)return;
    const auto text=CString(CStringA(event.text.c_str()));
    if(event.kind==SerialEvent::Kind::Written && text==m_last.command) {
        m_written=true;m_last.phase=L"WRITTEN";
        m_last.ackText=L"OS 송신 완료 · MCU 접수 ACK 아님";
        if(m_realStop)m_data.MarkSerialStopWritten();
    }
    if(event.kind!=SerialEvent::Kind::Line || !m_written)return;
    const auto message=ParseMegaBenchLine(event.text);
    if(!message.valid)return;
    const bool halted=m_realStop && message.kind==MegaMessageKind::Halt &&
        (message.Get("REASON")=="USER_BANG" || message.Get("REASON")=="USER_STOP") &&
        m_data.machine.stopWritten;
    const bool status=!m_realStop && m_last.command==L"STATUS" && message.kind==MegaMessageKind::Status;
    const bool help=!m_realStop && m_last.command==L"HELP" && message.kind==MegaMessageKind::Boot;
    if(halted || status || help) {
        m_pending=false;m_data.m_commandPending=false;m_last.phase=halted?L"HALT_REPORTED":L"REPORT_RECEIVED";
        m_last.statusText=halted?L"송신 후 MCU HALT 보고 관측 · 물리 정지 미확인":
            L"MCU 보고 수신 · 개별 명령 ID 상관관계/물리 완료 보증 아님";
        m_data.Log(L"[Serial 보고] "+m_last.statusText);
    }
}
