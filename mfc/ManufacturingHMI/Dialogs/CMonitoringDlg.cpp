#include "pch.h"
#include "CMonitoringDlg.h"
#include "../resource.h"
#include "../Communication/CInspectionParser.h"

namespace
{
CString PinNumbers(const std::vector<int>& pins)
{
    CString text;
    for (int pin : pins)
    {
        CString value; value.Format(L"%d", pin);
        if (!text.IsEmpty()) text += L", ";
        text += value;
    }
    return text;
}
CString BundlePins(const ApiInspectionSnapshot& snapshot)
{
    if (snapshot.componentType == L"CAMERA_MODULE") return L"해당 없음 (N/A)";
    CString result;
    for (const auto& camera : snapshot.cameras)
    {
        if (camera.missingPins.empty()) continue;
        if (!result.IsEmpty()) result += L" / ";
        result += camera.role + L" " + PinNumbers(camera.missingPins);
    }
    return result.IsEmpty() ? snapshot.executionStatus == L"COMPLETED" ? CString(L"없음") : CString(L"검사 완료 전") : result;
}
CString BundleDefects(const ApiInspectionSnapshot& snapshot)
{
    CString text;
    std::vector<CString> codes;
    for (const auto& camera : snapshot.cameras)
        for (const auto& code : camera.defectCodes)
        {
            bool seen = false;
            for (const auto& existing : codes) if (existing == code) { seen = true; break; }
            if (!seen) codes.push_back(code);
        }
    for (const auto& code : codes)
    {
        if (!text.IsEmpty()) text += L", ";
        text += ApiDefectLabel(code);
    }
    return !text.IsEmpty() ? text : snapshot.executionStatus == L"COMPLETED" ? CString(L"없음") : CString(L"미확정");
}
CString MainOutput(const MachineStatus& machine, bool known)
{
    if (!known) return L"확인 불가";
    if (machine.mainConveyor == L"RUN") return L"정방향 출력";
    if (machine.mainConveyor == L"STOP") return L"정지 출력";
    return L"확인 불가";
}
CString AuxOutput(const MachineStatus& machine, bool known)
{
    if (!known) return L"확인 불가";
    if (machine.subConveyor == L"FORWARD") return L"정회전 출력";
    if (machine.subConveyor == L"REVERSE") return L"역회전 출력";
    if (machine.subConveyor == L"STOP") return L"정지 출력";
    return L"확인 불가";
}
}

CMonitoringDlg::CMonitoringDlg(CDataManager& data, CCommandManager& commands, CWnd* parent)
    : CHmiPage(IDD_MONITORING_DLG, data, commands, parent)
{
}

void CMonitoringDlg::Build()
{
    const int left[] = {0, 558, 1116};
    const int right[] = {546, 1104, 1660};
    const UINT images[] = {TopImage, LeftImage, RightImage};
    const wchar_t* channels[] = {L"TOP", L"LEFT", L"RIGHT"};
    const wchar_t* titles[] = {L"TOP · 상부 검사 이미지", L"LEFT · 좌측 검사 이미지", L"RIGHT · 우측 검사 이미지"};
    const wchar_t* purposes[] = {L"YOLO · 상부 검사", L"OpenCV · PIN 01–08", L"OpenCV · PIN 09–16"};
    for (int i = 0; i < 3; ++i)
    {
        Panel({left[i], 0, right[i], 398}, titles[i], purposes[i]);
        ApiImage(images[i], {left[i] + 1, 42, right[i] - 1, 344}, channels[i]);
        Text(CameraStateFirst + i, L"검사 결과 수신 대기", {left[i] + 13, 354, right[i] - 13, 372}, 9, Hmi::Amber, true);
        Text(CameraProcessFirst + i, L"이미지 수신 대기", {left[i] + 13, 375, right[i] - 13, 393}, 9, Hmi::Muted);
    }

    Panel({0, 410, 1010, 578}, L"API 검사 결과", L"동일 제품의 검사 묶음 · 실시간 영상 아님");
    Text(FinalResult, L"—", {16, 462, 135, 501}, 13, Hmi::Ink, true);
    Text(InspectionTitle, L"검사 ID    —", {143, 457, 513, 480}, 9, Hmi::Ink, true);
    Text(Product, L"제품    —", {143, 485, 513, 508}, 9, Hmi::Ink);
    Text(Detail, L"불량 유형    —", {530, 457, 994, 480}, 9, Hmi::Ink);
    Text(MissingPins, L"누락 핀    —", {530, 485, 994, 508}, 9, Hmi::Ink);
    Text(RouteStatus, L"분류 목표: 조회 API 미제공 · Arduino 분류 명령을 발생시키지 않습니다.", {16, 522, 994, 543}, 9, Hmi::Muted);
    Text(Discharge, L"물리 배출: 확인 불가 · 센서 없음", {16, 550, 488, 572}, 9, Hmi::Muted);
    Text(InspectionNote, L"API 검사 결과 수신 대기", {502, 550, 994, 572}, 9, Hmi::Muted);

    Panel({1022, 410, 1660, 578}, L"생산 수량", L"집계 데이터 연동 대기");
    const wchar_t* names[] = {L"총 검사", L"정상", L"불량", L"보류"};
    const UINT counts[] = {CountTotal, CountPass, CountDefect, CountHold};
    const COLORREF colors[] = {Hmi::Ink, Hmi::Green, Hmi::Red, Hmi::Amber};
    for (int i = 0; i < 4; ++i)
    {
        const int x = 1037 + i * 155;
        Text(2120 + i, names[i], {x, 464, x + 140, 485}, 9, Hmi::Muted);
        Text(counts[i], L"—", {x, 491, x + 140, 530}, 19, colors[i], true);
    }
    Text(CounterSource, L"현재 조회 API는 집계 수량 미제공 · 조회마다 증가하지 않음", {1037, 547, 1643, 570}, 9, Hmi::Muted);

    Panel({0, 590, 840, 734}, L"운전 준비 및 현재 오류", L"Arduino 설비 상태와 API 실행 상태는 별개");
    Text(MachineTitle, L"시작 불가 · 필수 장치 미연결", {16, 639, 824, 661}, 10, Hmi::Amber, true);
    Text(ReadinessReason, L"", {16, 666, 824, 690}, 9, Hmi::Muted);
    Text(OutputStates, L"", {16, 696, 824, 715}, 9, Hmi::Muted);
    Text(SideEstimate, L"측면 위치 · 모터 구동 시간 기반 추정", {16, 716, 824, 734}, 9, Hmi::Muted);

    Panel({852, 590, 1660, 734}, L"조회 상태 · 저장 및 전송", L"조회 성공은 저장 완료를 뜻하지 않음");
    const wchar_t* saveLabels[] = {L"API 조회", L"PC 이미지 저장 / 업로드", L"DB 저장 응답"};
    const UINT saveControls[] = {SaveLocal, SendServer, SaveDatabase};
    for (int i = 0; i < 3; ++i)
    {
        const int x = 868 + i * 263;
        Text(2124 + i, saveLabels[i], {x, 640, x + 246, 662}, 9, Hmi::Muted);
        Text(saveControls[i], L"확인 불가", {x, 670, x + 246, 693}, 10, Hmi::Ink, true);
    }
    Text(StorageReceipt, L"서버 주소를 입력하고 점검·설정에서 조회를 시작해 주세요.", {868, 707, 1643, 728}, 9, Hmi::Muted);
}

void CMonitoringDlg::Refresh()
{
    if (!Control(TopImage)) return;
    const auto snapshot = m_data.apiInspection;
    const bool stale = m_data.apiInspectionStale;
    const UINT images[] = {TopImage, LeftImage, RightImage};
    for (int i = 0; i < 3; ++i)
    {
        const ApiCameraResult* camera = snapshot ? &snapshot->cameras[static_cast<size_t>(i)] : nullptr;
        auto* image = static_cast<CHmiApiImage*>(Control(images[i]));
        image->SetInspection(snapshot.get(), camera, m_data.apiInspectionSequence, stale);
        CString state = camera ? ApiCameraStatusLabel(camera->status) : CString(L"검사 결과 수신 대기");
        if (camera && !camera->missingPins.empty()) state += L" · 누락 핀 " + PinNumbers(camera->missingPins);
        if (stale && camera) state = L"과거 정보 · " + state;
        SetText(CameraStateFirst + i, state);
        const Hmi::Tone tone = stale || !camera ? Hmi::Tone::Amber : camera->status == L"PASS" ? Hmi::Tone::Green :
            camera->status == L"DEFECT" || camera->status == L"ERROR" ? Hmi::Tone::Red : Hmi::Tone::Amber;
        SetTone(CameraStateFirst + i, tone);
        CString detail;
        if (stale) detail = L"서버 연결 실패 / 최신 정보 확인 불가";
        else if (!camera) detail = L"API 이미지 다운로드 대기";
        else if (!image->DecodeError().IsEmpty()) detail = image->DecodeError();
        else if (camera->status == L"NOT_REQUIRED") detail = L"카메라 모듈 · 측면 검사 해당 없음";
        else if (camera->status == L"PENDING") detail = L"검사 대기 · 이전 제품 이미지 표시 안 함";
        else if (!camera->reason.IsEmpty()) detail = camera->reason;
        else if (camera->status == L"ERROR") detail = L"검사 실행 오류 · 제품 불량 판정과 별개";
        else if (camera->imageUrl.IsEmpty() || camera->imageState == L"NONE" || camera->imageState == L"MISSING") detail = L"이미지 없음";
        else if (camera->imageState == L"ERROR") detail = camera->imageError.IsEmpty() ? CString(L"이미지 수신 실패") : camera->imageError;
        else if (image->HasLoadedImage()) detail = snapshot->dataSource == L"DEMO" ? L"DEMO · 시험 이미지 수신 / 디코딩 완료" : L"검사 정지 이미지 수신 / 디코딩 완료";
        else detail = L"이미지 다운로드 대기";
        SetText(CameraProcessFirst + i, detail);
    }
    CString judgment = snapshot ? ApiJudgmentLabel(*snapshot) : CString(L"—");
    if (stale && snapshot) judgment = L"과거 결과";
    SetText(FinalResult, judgment);
    SetTone(FinalResult, !snapshot || stale ? Hmi::Tone::Amber : snapshot->executionStatus == L"FAULT" ? Hmi::Tone::Red :
        snapshot->finalJudgment == L"PASS" ? Hmi::Tone::Green : snapshot->finalJudgment == L"DEFECT" ? Hmi::Tone::Red : Hmi::Tone::Amber);
    SetText(InspectionTitle, L"검사 ID    " + (snapshot ? snapshot->inspectionId : CString(L"—")));
    SetText(Product, L"제품    " + (snapshot ? snapshot->componentType == L"CAMERA_MODULE" ? CString(L"카메라 모듈") : snapshot->componentType : CString(L"—")));
    SetText(Detail, L"불량 유형    " + (snapshot ? BundleDefects(*snapshot) : CString(L"—")));
    SetText(MissingPins, L"누락 핀    " + (snapshot ? BundlePins(*snapshot) : CString(L"—")));
    CString source = snapshot ? snapshot->dataSource == L"DEMO" ? CString(L"DEMO 시험 · 실제 검사 / 생산 집계 아님") : CString(L"DATABASE · DB 검사 결과 조회") : CString(L"API 검사 결과 수신 대기");
    if (stale && snapshot) source = L"최신 확인 불가 · 마지막 판정: " + ApiJudgmentLabel(*snapshot);
    SetText(InspectionNote, source);
    // This read API has no totals, dispatch route or persistence receipt fields.
    // No polling cycle, demo record or successful image can update those facts.
    SetText(CountTotal, L"—"); SetText(CountPass, L"—"); SetText(CountDefect, L"—"); SetText(CountHold, L"—");
    SetText(SaveLocal, m_data.apiReadError.IsEmpty() ? snapshot ? L"결과 수신" : m_data.apiPolling ? L"조회 중" : L"대기" : L"조회 실패 / 확인 필요");
    SetText(SendServer, L"이번 연결 범위 아님");
    SetText(SaveDatabase, L"조회 API 미제공");
    CString receipt = !m_data.apiReadError.IsEmpty() ? m_data.apiReadError :
        snapshot ? L"저장·PC 이미지 업로드 미구현 · API 응답과 이미지 조회만 수행" : m_data.apiHealthText;
    SetText(StorageReceipt, receipt);

    const auto& machine = m_data.machine;
    const bool known = machine.connected && machine.fresh;
    const CString blocked = m_data.StartBlockedReason(m_commands.IsPending());
    CString title;
    const bool fault = known && (machine.faultCode || machine.state == L"FAULT");
    if (fault) title.Format(L"FAULT · 오류 코드 %d", machine.faultCode);
    else title = blocked.IsEmpty() ? L"운전 시작 조건 확인" : L"시작 불가";
    SetText(MachineTitle, title);
    SetTone(MachineTitle, fault ? Hmi::Tone::Red : blocked.IsEmpty() ? Hmi::Tone::Green : Hmi::Tone::Amber);
    SetText(ReadinessReason, fault && !machine.faultMessage.IsEmpty() ? machine.faultMessage :
        blocked.IsEmpty() ? CString(L"시작 요청 후 ACK와 Arduino 실제 상태 보고를 확인합니다.") : blocked);
    SetText(OutputStates, L"메인: " + MainOutput(machine, known) + L"    보조: " + AuxOutput(machine, known) +
        L"    TOP IR: " + (!known ? CString(L"확인 불가") : machine.topIr ? CString(L"감지") : CString(L"미감지")) +
        L"    SIDE IR: " + (!known ? CString(L"확인 불가") : machine.sideIr ? CString(L"감지") : CString(L"미감지")));
    SetText(SideEstimate, L"측면 위치: 모터 구동 시간으로 추정 · 실제 배출 확인 센서 없음");
}

