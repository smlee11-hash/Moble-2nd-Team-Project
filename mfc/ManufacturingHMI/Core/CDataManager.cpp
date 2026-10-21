#include "pch.h"
#include "CDataManager.h"
#include <utility>

namespace
{
    enum class InspectionReadiness { Waiting, Complete, CaptureError, Invalid };

    bool IsCameraProduct(const CString& product)
    {
        return product == L"카메라 모듈" || product == L"CAMERA_MODULE";
    }

    // Do not infer a final judgement from a subset of one product's views.
    // Camera side views must explicitly be N/A; PASS is never a substitute.
    InspectionReadiness Readiness(const InspectionResult& result)
    {
        if (result.id.IsEmpty() || result.productType.IsEmpty()) return InspectionReadiness::Waiting;
        const bool camera = IsCameraProduct(result.productType);
        if (!camera && result.productType != L"MCP3008") return InspectionReadiness::Invalid;
        bool waiting = false;
        bool error = false;
        const CString* views[] = { &result.topStatus, &result.leftStatus, &result.rightStatus };
        for (int view = 0; view < 3; ++view)
        {
            const auto& status = *views[view];
            if (status.IsEmpty() || status == L"PENDING") { waiting = true; continue; }
            if (camera && view != 0)
            {
                if (status != L"NOT_APPLICABLE") return InspectionReadiness::Invalid;
            }
            else if (status == L"ERROR") error = true;
            else if (status != L"PASS" && status != L"DEFECT") return InspectionReadiness::Invalid;
        }
        if (error) return InspectionReadiness::CaptureError;
        return waiting ? InspectionReadiness::Waiting : InspectionReadiness::Complete;
    }
}

bool InspectionComplete(const InspectionResult& result)
{
    return Readiness(result) == InspectionReadiness::Complete;
}

CString InspectionDisplayResult(const InspectionResult& result)
{
    const auto readiness = Readiness(result);
    if (readiness == InspectionReadiness::Invalid) return L"ERROR";
    // Explicit server HOLD is a safe disposition for a failed required view;
    // it is not a completed inspection or evidence of successful discharge.
    if (readiness == InspectionReadiness::CaptureError)
        return result.finalResult == L"HOLD" ? CString(L"HOLD") : CString(L"ERROR");
    if (readiness == InspectionReadiness::Waiting) return L"PENDING";
    if (result.finalResult == L"PASS")
    {
        if (result.topStatus == L"DEFECT" || result.leftStatus == L"DEFECT"
            || result.rightStatus == L"DEFECT") return L"ERROR";
        return L"PASS";
    }
    if (result.finalResult == L"DEFECT" || result.finalResult == L"HOLD"
        || result.finalResult == L"ERROR") return result.finalResult;
    if (result.finalResult.IsEmpty() || result.finalResult == L"PENDING") return L"PENDING";
    return L"ERROR";
}

CString NowText()
{
    SYSTEMTIME now{};
    GetLocalTime(&now);
    CString text;
    text.Format(L"%04u-%02u-%02u %02u:%02u:%02u", now.wYear, now.wMonth,
        now.wDay, now.wHour, now.wMinute, now.wSecond);
    return text;
}

CString RouteLabel(const CString& code)
{
    if (code == L"MCP_OK") return L"MCP3008 정상";
    if (code == L"MCP_LABEL_MISSING") return L"MCP3008 라벨 누락";
    if (code == L"MCP_PIN_MISSING") return L"MCP3008 핀 누락";
    if (code == L"CAMERA_OK") return L"카메라 모듈 정상";
    if (code == L"CAMERA_LENS_MISSING") return L"카메라 모듈 렌즈 누락";
    if (code == L"HOLD") return L"보류";
    if (code.IsEmpty()) return L"미정";
    return code;
}

CString ResultLabel(const CString& code)
{
    if (code == L"PASS") return L"정상 (PASS)";
    if (code == L"DEFECT") return L"불량 (DEFECT)";
    if (code == L"HOLD") return L"보류 (HOLD)";
    if (code == L"PENDING") return L"검사 대기";
    if (code == L"ERROR") return L"검사 오류";
    if (code == L"NOT_APPLICABLE") return L"검사 대상 아님";
    if (code == L"UNCONFIRMED") return L"미확인";
    if (code.IsEmpty()) return L"정보 없음";
    return code;
}

CString ProcessLabel(const CString& code)
{
    if (code == L"WAIT_PRODUCT") return L"TOP 센서 제품 감지 대기";
    if (code == L"RESTART_WAIT") return L"재출력 대기";
    if (code == L"TOP_DELAY") return L"TOP 감지 후 보정 이송";
    if (code == L"TOP_SETTLE") return L"TOP 촬영 전 안정화";
    if (code == L"WAIT_TOP_RESULT") return L"TOP 검사 결과 대기";
    if (code == L"SEEK_SIDE") return L"SIDE 센서 위치로 이송";
    if (code == L"SIDE_DELAY") return L"SIDE 감지 후 보정 이송";
    if (code == L"SIDE_SETTLE") return L"SIDE 촬영 전 안정화";
    if (code == L"WAIT_SIDE_RESULT") return L"좌·우 검사 결과 대기";
    if (code == L"MOVE_SERVO2") return L"서보모터2 위치로 추가 이송";
    if (code == L"SERVO2_SETTLE") return L"서보모터2 앞 안정화";
    if (code == L"EJECT_OUT") return L"배출 출력 진행";
    if (code == L"EJECT_HOLD") return L"배출 출력 유지";
    if (code == L"EJECT_HOME") return L"배출 서보 복귀 출력";
    if (code == L"EJECT_SETTLE") return L"배출 후 안정화 대기";
    if (code == L"WAIT_LABEL_POLICY") return L"라벨 불량 처리 정책 대기";
    if (code == L"WAIT_ROUTE_CHOICE") return L"분류 목표 선택 대기";
    if (code == L"WAIT_AUX_READY") return L"보조 장치 준비 보고 대기";
    if (code == L"TRANSFER_AUX") return L"보조 컨베이어로 전달 출력";
    if (code == L"WAIT_CLEAR") return L"제품 비움 확인 대기";
    if (code == L"STOP_PENDING") return L"정지 요청 · 보고 대기";
    if (code == L"FAULT") return L"설비 FAULT";
    if (code == L"IDLE") return L"대기";
    if (code == L"WAIT_TOP_IR") return L"상부 위치 IR 대기";
    if (code == L"TOP_INSPECTION") return L"상부 YOLO 검사";
    if (code == L"MOVE_SIDE" || code == L"SEEK_SIDE") return L"SIDE 센서 위치로 이송";
    if (code == L"WAIT_PRODUCT") return L"TOP 센서 제품 감지 대기";
    if (code == L"TOP_STOP_DELAY" || code == L"TOP_DELAY") return L"TOP 센서 감지 후 보정 이송";
    if (code == L"SIDE_STOP_DELAY" || code == L"SIDE_DELAY") return L"SIDE 센서 감지 후 보정 이송";
    if (code == L"TOP_SETTLE") return L"TOP 검사 전 안정화";
    if (code == L"SIDE_SETTLE") return L"측면 검사 전 안정화";
    if (code == L"WAIT_TOP_RESULT") return L"상부 검사 결과 대기";
    if (code == L"WAIT_SIDE_RESULT") return L"좌·우 검사 결과 대기";
    if (code == L"SIDE_INSPECTION") return L"좌·우 OpenCV 검사";
    if (code == L"CLASSIFICATION") return L"최종 판정 · 분류";
    if (code == L"DISCHARGE") return L"배출 요청";
    if (code == L"STOPPED") return L"공정 정지";
    if (code == L"UNKNOWN") return L"상태 확인 불가";
    return code;
}

CDataManager::CDataManager(bool demoFixture)
{
    const wchar_t* channels[] = { L"TOP", L"LEFT", L"RIGHT" };
    for (size_t index = 0; index < m_cameras.size(); ++index)
        m_cameras[index].channel = channels[index];
    if (!demoFixture)
    {
        Log(L"장비 미연결 · Serial / HTTP / 카메라 수신 어댑터 연결 대기");
        return;
    }
    // Explicit fixture for regression tests only; normal application startup
    // never presents a simulated connection or historic count as live data.
    simulation = true;
    apiConnected = true;
    productionReceived = true;
    qualityReceived = true;
    machine.connected = true;
    machine.fresh = true;
    machine.mode = L"AUTO";
    machine.state = L"STOPPED";
    machine.processStep = L"IDLE";
    machine.mainConveyor = L"STOP";
    machine.subConveyor = L"STOP";
    machine.servoState = L"IDLE";
    machine.lastReceived = NowText();
    job.jobId = L"JOB-DEMO-001";
    job.productType = L"MCP3008";
    job.recipeId = L"MCP3008-V1";
    job.recipeVersion = L"1.0";
    job.startedAt = NowText();
    job.active = true;
    draftRecipeId = job.recipeId;
    production = { 128, 109, 16, 3 }; // Simulated Flask snapshot, never locally incremented.

    auto add = [this](const wchar_t* id, const wchar_t* product, const wchar_t* top,
        const wchar_t* left, const wchar_t* right, const wchar_t* result,
        const wchar_t* route, const wchar_t* text, std::vector<CString> types)
    {
        InspectionResult value;
        value.id = id;
        value.jobId = CString(product) == L"MCP3008" ? job.jobId : CString(L"JOB-DEMO-PREV-CAM");
        value.productType = product;
        value.recipeId = value.productType == L"MCP3008" ? L"MCP3008-V1" : L"CAMERA-V1";
        value.recipeVersion = L"1.0";
        value.topStatus = top; value.leftStatus = left; value.rightStatus = right;
        value.finalResult = result; value.routeCode = route; value.defectText = text;
        value.defectTypes = std::move(types);
        inspections.push_back(std::move(value));
    };
    add(L"INSP-DEMO-0128", L"MCP3008", L"PASS", L"DEFECT", L"PASS",
        L"DEFECT", L"MCP_PIN_MISSING", L"좌측 핀 누락", { L"PIN_MISSING" });
    add(L"INSP-DEMO-0127", L"MCP3008", L"PASS", L"PASS", L"PASS",
        L"PASS", L"MCP_OK", L"검출 결함 없음", {});
    add(L"INSP-DEMO-0126", L"MCP3008", L"DEFECT", L"PASS", L"PASS",
        L"DEFECT", L"MCP_LABEL_MISSING", L"라벨 누락", { L"LABEL_MISSING" });
    add(L"INSP-DEMO-0125", L"카메라 모듈", L"PASS", L"NOT_APPLICABLE", L"NOT_APPLICABLE",
        L"PASS", L"CAMERA_OK", L"검출 결함 없음", {});
    add(L"INSP-DEMO-0124", L"카메라 모듈", L"DEFECT", L"NOT_APPLICABLE", L"NOT_APPLICABLE",
        L"DEFECT", L"CAMERA_LENS_MISSING", L"렌즈 누락", { L"LENS_MISSING" });
    add(L"INSP-DEMO-0123", L"MCP3008", L"PASS", L"ERROR", L"PENDING",
        L"HOLD", L"HOLD", L"측면 검사 오류 · 판정 미완료", { L"INSPECTION_ERROR" });
    // These are historical samples. No record is silently promoted to current MCU inspection.
    QualityAlert alert;
    alert.id = L"QA-DEMO-007"; alert.productType = L"MCP3008";
    alert.defectType = L"핀 누락"; alert.relatedProcess = L"측면 핀 검사 · 점검 대상 추정";
    alert.createdAt = NowText(); alert.inspectionId = L"INSP-DEMO-0128";
    alert.validCount = 20; alert.defectCount = 6; alert.excludedCount = 2;
    alert.rate = 30.0; alert.threshold = 25.0;
    alert.timeline.push_back(alert.createdAt + L"  [가상] 기준 초과 · 점검 요청");
    alerts.push_back(alert);
    alert.id = L"QA-DEMO-006"; alert.productType = L"카메라 모듈";
    alert.defectType = L"렌즈 누락"; alert.relatedProcess = L"상부 외관 검사 · 점검 대상 추정";
    alert.inspectionId = L"INSP-DEMO-0124"; alert.status = L"ACKNOWLEDGED";
    alert.validCount = 20; alert.defectCount = 5; alert.excludedCount = 1;
    alert.rate = 25.0; alert.threshold = 20.0;
    alert.timeline.clear();
    alert.timeline.push_back(alert.createdAt + L"  [가상] 점검 요청");
    alert.timeline.push_back(alert.createdAt + L"  [가상] 관리자 확인 · 품질 회복 아님");
    alerts.push_back(alert);
    Log(L"[가상 시연] MCU/Flask 스냅샷 로드 · 실제 장비 통신 없음");
    Log(L"물리 서보 매핑·검사 결과 MCU 전달 경로·배출 센서 구성 미확정");
}

void CDataManager::Log(const CString& message)
{
    events.push_front(NowText() + L"  " + message);
    while (events.size() > 200) events.pop_back();
}

const InspectionResult* CDataManager::SelectedInspection() const
{
    return selectedInspection >= 0 && selectedInspection < static_cast<int>(inspections.size())
        ? &inspections[static_cast<size_t>(selectedInspection)] : nullptr;
}

const InspectionResult* CDataManager::LastConfirmedInspection() const
{
    for (const auto& inspection : inspections)
    {
        const auto readiness = Readiness(inspection);
        const CString result = InspectionDisplayResult(inspection);
        if (readiness == InspectionReadiness::Invalid
            || readiness == InspectionReadiness::Waiting) continue;
        if (inspection.finalResult == result
            && (result == L"PASS" || result == L"DEFECT" || result == L"HOLD"))
            return &inspection;
    }
    return nullptr;
}

CString CDataManager::DisplayProductType() const
{
    if (apiInspection)
        return apiInspection->componentType == L"CAMERA_MODULE" ? CString(L"카메라 모듈") : apiInspection->componentType;
    return job.active && !job.productType.IsEmpty() ? job.productType : previewProductType;
}

CString CDataManager::StartBlockedReason(bool commandPending) const
{
    if (!machine.connected || !machine.fresh) return L"Arduino 미연결 · 최신 상태 확인 필요";
    if (commandPending || m_commandPending) return simulation ?
        CString(L"이전 명령의 ACK / 상태 보고 대기 중") : CString(L"이전 요청의 송신 / MCU 보고 대기 중");
    if (machine.state == L"FAULT" || machine.faultCode != 0) return L"설비 FAULT 확인 필요";
    if (!simulation) return L"자동 운전 명령 미연동 · 현재는 상태 조회·운전 정지만 지원";
    if (machine.mode != L"AUTO") return L"AUTO 모드 상태 보고 필요";
    if (machine.state != L"STOPPED" || machine.inspectionBusy)
        return L"운전 정지 및 검사 종료 상태 보고 필요";
    if (machine.mainConveyor != L"STOP" || machine.subConveyor != L"STOP")
        return L"두 컨베이어 정지 상태 보고 필요";
    if (!apiConnected) return L"API 서버 미연결 · 작업 상태 확인 필요";
    if (!job.active) return L"서버의 활성 작업 확인 필요";
    if (job.productType != L"MCP3008" && !IsCameraProduct(job.productType))
        return L"서버의 제품 종류 확인 필요";
    if (job.recipeId.IsEmpty()) return L"서버의 적용 레시피 확인 필요";
    const ULONGLONG now = GetTickCount64();
    if (!CameraFresh(L"TOP", now)) return L"TOP 카메라 미연결 또는 영상 수신 지연";
    if (!IsCameraProduct(job.productType)
        && (!CameraFresh(L"LEFT", now) || !CameraFresh(L"RIGHT", now)))
        return L"측면 카메라 미연결 또는 영상 수신 지연";
    if (!simulation) return L"현재 통합은 상태 조회·정지만 지원 · AUTO/검사 결과 송신은 다음 단계";
    return CString();
}

const CameraFrameSnapshot* CDataManager::Camera(const CString& channel) const
{
    for (const auto& frame : m_cameras)
        if (frame.channel == channel) return &frame;
    return nullptr;
}

bool CDataManager::PublishCameraFrame(const CameraFrameSnapshot& frame)
{
    // Reject malformed, stale/reordered, or fake live frames at the seam.
    // This method intentionally does not touch inspections, production,
    // storage receipts, events or any command queue.
    if (!frame.connected || frame.sequence == 0 || frame.receivedTick == 0
        || !frame.encodedImage || frame.encodedImage->empty()
        || (frame.demo && !simulation)) return false;
    for (auto& current : m_cameras)
    {
        if (current.channel != frame.channel) continue;
        if (frame.sequence <= current.sequence
            || (current.receivedTick != 0 && frame.receivedTick < current.receivedTick)) return false;
        current = frame;
        return true;
    }
    return false;
}

bool CDataManager::CameraFresh(const CString& channel, ULONGLONG nowTick, ULONGLONG maxAgeMs) const
{
    const auto* frame = Camera(channel);
    return frame && frame->connected && !frame->demo && frame->receivedTick != 0
        && frame->encodedImage && !frame->encodedImage->empty()
        && nowTick >= frame->receivedTick && nowTick - frame->receivedTick <= maxAgeMs;
}

void CDataManager::DisconnectCamera(const CString& channel)
{
    for (auto& frame : m_cameras)
    {
        if (frame.channel != channel) continue;
        // Keep the sequence watermark so queued older frames cannot restore
        // the old view after disconnect. The capture module owns a per-channel
        // monotonic sequence for the entire application session.
        frame.connected = false;
        frame.demo = false;
        frame.processingState = L"DISCONNECTED";
        frame.encodedImage.reset();
        frame.overlays.clear();
        return;
    }
}

const QualityAlert* CDataManager::SelectedAlert() const
{
    return selectedAlert >= 0 && selectedAlert < static_cast<int>(alerts.size())
        ? &alerts[static_cast<size_t>(selectedAlert)] : nullptr;
}

bool CDataManager::CanChangeJob() const
{
    return simulation && apiConnected && machine.connected && machine.fresh && !m_commandPending
        && !machine.inspectionBusy && machine.state == L"STOPPED"
        && machine.mainConveyor == L"STOP" && machine.subConveyor == L"STOP";
}

bool CDataManager::CheckDemoApi(const CString& operation)
{
    if (simulation && apiConnected) return true;
    Log(operation + L" 거부: 가상 Flask 연결 상태 확인 필요");
    return false;
}

bool CDataManager::StartDemoJob()
{
    if (!CheckDemoApi(L"작업 시작")) return false;
    if (!CanChangeJob() || job.active)
    {
        Log(L"작업 시작 거부: 작업 종료·최신 정지 상태·명령 완료 확인 필요");
        return false;
    }
    job.jobId.Format(L"JOB-DEMO-%03u", ++m_jobSequence);
    job.active = true;
    job.startedAt = NowText();
    production = {};
    Log(L"[가상 Flask 응답] 작업 시작: " + job.jobId + L" · AUTO 시작과 별개");
    return true;
}

bool CDataManager::FinishDemoJob()
{
    if (!CheckDemoApi(L"작업 종료")) return false;
    if (!CanChangeJob() || !job.active)
    {
        Log(L"작업 종료 거부: 진행 중 검사·출력·상태 유효성·명령 대기 확인 필요");
        return false;
    }
    job.active = false;
    Log(L"[가상 Flask 응답] 작업 종료: " + job.jobId);
    return true;
}

bool CDataManager::ApplyDemoRecipe(const CString& id)
{
    if (!CheckDemoApi(L"레시피 선택")) return false;
    if (!CanChangeJob() || job.active)
    {
        Log(L"레시피 변경 거부: 작업 종료와 최신 정지 상태 확인 필요");
        return false;
    }
    if (id != L"MCP3008-V1" && id != L"CAMERA-V1")
    {
        Log(L"레시피 선택 거부: 가상 시연에 등록되지 않은 ID");
        return false;
    }
    draftRecipeId = id;
    job.recipeId = id;
    job.recipeVersion = L"1.0";
    job.productType = id == L"MCP3008-V1" ? L"MCP3008" : L"카메라 모듈";
    Log(L"[가상 시연 전용] 레시피 스냅샷 적용: " + id
        + L" · 실제 MCU/AI 적용 절차는 팀 협의 필요");
    return true;
}

bool CDataManager::AcknowledgeDemoAlert(int index)
{
    if (!CheckDemoApi(L"품질 알림 확인")) return false;
    if (index < 0 || index >= static_cast<int>(alerts.size())) return false;
    auto& alert = alerts[static_cast<size_t>(index)];
    if (alert.status != L"REQUESTED")
    {
        Log(L"품질 알림 확인 생략: 이미 확인 또는 조치 기록된 알림");
        return false;
    }
    alert.status = L"ACKNOWLEDGED";
    alert.timeline.push_back(NowText() + L"  [가상] 관리자 확인 · 품질 회복 아님");
    Log(L"[가상 Flask 응답] " + alert.id + L" 알림 확인 · 설비 운전 상태 유지");
    return true;
}

bool CDataManager::SaveDemoAction(int index, const CString& note)
{
    if (!CheckDemoApi(L"조치 기록 저장")) return false;
    if (index < 0 || index >= static_cast<int>(alerts.size())) return false;
    CString trimmed(note);
    trimmed.Trim();
    if (trimmed.IsEmpty() || trimmed.GetLength() > 2000)
    {
        Log(L"조치 기록 거부: 메모를 1~2000자로 입력 필요");
        return false;
    }
    auto& alert = alerts[static_cast<size_t>(index)];
    alert.note = trimmed;
    alert.status = L"ACTION_RECORDED";
    alert.timeline.push_back(NowText() + L"  [가상] 조치 기록 저장 · 해결 판정 아님");
    Log(L"[가상 Flask 응답] " + alert.id + L" 조치 기록 저장 · 불량률 자동 초기화 없음");
    return true;
}

void CDataManager::SetMcuConnected(bool connected)
{
    if (!simulation)
    {
        Log(L"실제 MCU 연결 구현 전에는 가상 연결 조작 불가");
        return;
    }
    if (machine.connected == connected) return;
    ++m_connectionEpoch;
    ++m_connectivityGeneration;
    machine.connected = connected;
    machine.fresh = connected;
    machine.topIrKnown = machine.sideIrKnown = false;
    machine.lastTopSensorTick = machine.lastSideSensorTick = 0;
    // Last reported outputs/state remain unchanged on disconnect. UI must gate
    // them with connected/fresh and show unknown, never infer a stopped machine.
    if (connected)
    {
        machine.lastReceived = NowText();
        Log(L"[가상 MCU] 재연결 및 시연 상태 수신 · 실제 연결 아님");
    }
    else
        Log(L"[가상 MCU] 연결 해제 · 실제 설비 상태/미완료 명령 결과 확인 불가");
}

void CDataManager::SetApiConnected(bool connected)
{
    if (!simulation) return;
    if (apiConnected == connected) return;
    ++m_connectivityGeneration;
    apiConnected = connected;
    Log(connected ? L"[가상 Flask] 연결 복구 · 표시 데이터는 시연 스냅샷"
        : L"[가상 Flask] 연결 해제 · 마지막 이력 보존 / 변경 요청 제한");
}



// All methods below are UI-thread-only. Serial worker never mutates this store.
void CDataManager::SetSerialLink(bool connected, std::uint64_t generation)
{
    if (simulation) return;
    ++m_connectionEpoch; ++m_connectivityGeneration;
    machine.connected=connected; machine.fresh=false;
    machine.topIrKnown=machine.sideIrKnown=false;
    machine.lastTopSensorTick=machine.lastSideSensorTick=0;
    machine.serialGeneration=generation; machine.lastSerialTick=0;
    machine.requestContext={};machine.mcuSession.Empty();machine.mcuView.Empty();
    machine.mcuPassage=machine.mcuRequest=machine.lastInspectionRequest=0;
    machine.reportedMcuState.Empty();machine.stopWritten=false;
    machine.state=machine.stopRequested?L"STOP_PENDING":L"UNKNOWN";
    machine.processStep=machine.state;machine.inspectionBusy=false;
    machine.mainConveyor=machine.subConveyor=machine.servoState=L"UNKNOWN";
    Log(connected?L"[Serial] 포트 연결 · MCU 상태 수신 전 · 운전 미지원":
        L"[Serial] 연결 해제 · 물리 정지 미확인 · 자동 재개 없음");
}
void CDataManager::MarkSerialStopRequested()
{
    machine.stopRequested=true;machine.stopWritten=false;machine.requestContext={};
    machine.inspectionBusy=false;
    if(machine.state!=L"FAULT" && machine.faultCode==0)machine.state=L"STOP_PENDING";
    machine.processStep=machine.state;
    Log(L"[Serial] 정지 요청 잠금 · 이전 검사 요청 무효 · 물리 정지 미확인");
}
void CDataManager::MarkSerialStopWritten(){machine.stopWritten=true;}
void CDataManager::ExpireSerialStatus(ULONGLONG now)
{
    if (simulation) return;
    // STATUS freshness cannot make an old edge report current again. Each
    // sensor needs its own explicit value within the same bounded lifetime.
    if (machine.topIrKnown && now>=machine.lastTopSensorTick &&
        now-machine.lastTopSensorTick>3000) machine.topIrKnown=false;
    if (machine.sideIrKnown && now>=machine.lastSideSensorTick &&
        now-machine.lastSideSensorTick>3000) machine.sideIrKnown=false;
    if (!simulation && machine.connected && machine.fresh &&
        now>=machine.lastSerialTick && now-machine.lastSerialTick>3000)
    {
        machine.fresh=false;machine.requestContext={};
        machine.topIrKnown=machine.sideIrKnown=false;
        Log(L"[Serial] MCU 상태 3초 만료 · 출력/위치 확인 불가");
    }
}
void CDataManager::ApplyMegaMessage(const MegaMessage& message,std::uint64_t generation,ULONGLONG now)
{
    if (simulation || !machine.connected || generation!=machine.serialGeneration) return;
    const auto wide=[](const std::string& text){return CString(CStringA(text.c_str()));};
    Log(L"[Mega RX] "+wide(message.raw));
    if (!message.valid) {Log(L"[Mega 해석 오류] "+wide(message.error));return;}
    const auto sensorValue=[&](const char* field,bool& value,bool& known,ULONGLONG& tick) {
        if (!message.fields.count(field)) return;
        std::uint32_t low=0;
        if (!message.UInt(field,low) || low>1) {known=false;return;}
        value=low!=0;known=true;tick=now;
    };
    if (message.kind==MegaMessageKind::Boot)
    {
        machine.requestContext={};machine.mcuSession.Empty();
        machine.mcuPassage=machine.mcuRequest=machine.lastInspectionRequest=0;
        machine.fresh=false;machine.inspectionBusy=false;machine.stopWritten=false;
        machine.topIrKnown=machine.sideIrKnown=false;
        machine.lastTopSensorTick=machine.lastSideSensorTick=0;
        machine.state=machine.stopRequested?L"STOP_PENDING":L"UNKNOWN";
        Log(L"[Mega 재부팅 안내] 회차 무효 · 자동 세션/재개 없음");return;
    }
    if (message.kind==MegaMessageKind::Status || message.kind==MegaMessageKind::State)
    {
        const CString session=wide(message.Get("SESSION"));
        if (machine.mcuSession!=session) {
            machine.requestContext={};machine.lastInspectionRequest=0;
            machine.topIrKnown=machine.sideIrKnown=false;
            machine.lastTopSensorTick=machine.lastSideSensorTick=0;
        }
        machine.mcuSession=session;message.UInt("PASSAGE",machine.mcuPassage);
        machine.reportedMcuState=wide(message.Get("STATE"));
        machine.lastSerialTick=now;machine.fresh=true;machine.lastReceived=NowText();
        if (message.kind==MegaMessageKind::Status) {
            machine.mode=wide(message.Get("MODE"));message.UInt("REQUEST",machine.mcuRequest);
        }
        if (!machine.stopRequested) {
            machine.state=machine.reportedMcuState;machine.processStep=machine.state;
            machine.inspectionBusy=machine.state==L"WAIT_TOP_RESULT" || machine.state==L"WAIT_SIDE_RESULT";
        }
        if (machine.reportedMcuState==L"FAULT") {machine.state=L"FAULT";machine.processStep=L"FAULT";}
        if (machine.requestContext.valid && (machine.requestContext.session!=message.Get("SESSION") ||
            machine.requestContext.passage!=machine.mcuPassage || !machine.inspectionBusy ||
            (message.kind==MegaMessageKind::Status && machine.requestContext.request!=machine.mcuRequest)))
            machine.requestContext={};
        std::uint32_t pwm;
        if (message.UInt("MOTOR_PWM",pwm) && (!machine.stopRequested || pwm==0)) {
            CString value;value.Format(L"PWM %u (MCU 출력)",pwm);machine.mainConveyor=pwm?value:CString(L"STOP");
        }
        sensorValue("TOP_LOW",machine.topIr,machine.topIrKnown,machine.lastTopSensorTick);
        sensorValue("SIDE_LOW",machine.sideIr,machine.sideIrKnown,machine.lastSideSensorTick);
    }
    else if (message.kind==MegaMessageKind::Sensor) {
        if(message.Get("SENSOR")=="TOP")
            sensorValue("LOW",machine.topIr,machine.topIrKnown,machine.lastTopSensorTick);
        else sensorValue("LOW",machine.sideIr,machine.sideIrKnown,machine.lastSideSensorTick);
    }
    else if (message.kind==MegaMessageKind::Other &&
        (message.fields.count("TOP_LOW") || message.fields.count("SIDE_LOW"))) {
        sensorValue("TOP_LOW",machine.topIr,machine.topIrKnown,machine.lastTopSensorTick);
        sensorValue("SIDE_LOW",machine.sideIr,machine.sideIrKnown,machine.lastSideSensorTick);
    }
    else if (message.kind==MegaMessageKind::Output) {
        std::uint32_t pwm=0;message.UInt("MAIN_PWM",pwm);
        if(!machine.stopRequested || pwm==0) {
            CString value;value.Format(L"PWM %u (MCU 출력)",pwm);machine.mainConveyor=pwm?value:CString(L"STOP");
        }
    }
    else if (message.kind==MegaMessageKind::Inspect) {
        std::uint32_t passage=0,request=0;message.UInt("PASSAGE",passage);message.UInt("REQUEST",request);
        const auto expected=message.Get("VIEW")=="TOP"?L"WAIT_TOP_RESULT":L"WAIT_SIDE_RESULT";
        if(machine.stopRequested || !machine.fresh || machine.mcuSession!=wide(message.Get("SESSION")) ||
            machine.mcuPassage!=passage || machine.reportedMcuState!=expected ||
            request<=machine.lastInspectionRequest)
        {Log(L"[INSPECT 기록만] 정지/중복/회차·상태 불일치 · 검사 실행 없음");return;}
        machine.lastInspectionRequest=request;machine.mcuRequest=request;machine.mcuView=wide(message.Get("VIEW"));
        machine.requestContext={generation,message.Get("SESSION"),message.Get("VIEW"),passage,request,true};
        Log(L"[INSPECT 수신] 요청 문맥 보존 · 실행/송신은 검사 연결부에서 확인");
    }
    else if (message.kind==MegaMessageKind::Halt) {
        machine.requestContext={};machine.inspectionBusy=false;
        machine.faultMessage=wide(message.Get("REASON"));
        if(machine.stopRequested && machine.stopWritten &&
            (message.Get("REASON")=="USER_BANG" || message.Get("REASON")=="USER_STOP")) {
            if(machine.state!=L"FAULT")machine.state=L"STOPPED";
            machine.processStep=machine.state;
        }
        Log(L"[HALT 보고] 물리 정지/배출 확인과 별개 · 정지 잠금 유지");
    }
}
