#include "pch.h"
#include "CMonitoringDlg.h"
#include "../resource.h"

namespace
{
CString ProcessingLabel(const CameraFrameSnapshot* frame, bool fresh, bool applicable)
{
    if (!applicable) return L"측면 검사 해당 없음 (N/A)";
    if (!frame || !frame->connected) return L"검출 처리 · 연결 대기";
    if (frame->demo) return L"시연 프레임 · 확정 검사 결과와 별도";
    if (!fresh) return L"검출 처리 · 최신 프레임 대기";
    const CString& state = frame->processingState;
    if (state == L"CAPTURING") return L"프레임 수신 중 · 확정 판정과 별도";
    if (state == L"PROCESSING") return L"검출 처리 중 · 확정 판정과 별도";
    if (state == L"PAUSED") return L"검출 처리 일시중지";
    if (state == L"ERROR") return L"검출 처리 오류";
    if (state == L"DISCONNECTED") return L"검출 처리 · 연결 대기";
    return L"검출 처리 대기 · 확정 판정과 별도";
}

CString StorageLabel(const CString& state, const CString& completeLabel)
{
    if (state == L"SAVED" || state == L"COMPLETED" || state == L"SUCCESS") return completeLabel;
    if (state == L"PENDING" || state == L"QUEUED") return L"대기";
    if (state == L"SAVING" || state == L"SENDING" || state == L"IN_PROGRESS") return L"처리 중";
    if (state == L"FAILED" || state == L"ERROR") return L"실패 · 확인 필요";
    if (state == L"NOT_SAVED") return L"저장 안 됨";
    if (state == L"NOT_SENT") return L"미전송";
    return L"확인 불가";
}

CString PinLabel(const InspectionResult& record)
{
    CString result;
    for (int pin : record.missingPins)
    {
        if (pin < 1 || pin > 16) continue;
        CString number;
        number.Format(L"%02d", pin);
        if (!result.IsEmpty()) result += L", ";
        result += number;
    }
    return !result.IsEmpty() ? result : record.missingPinsReceived && record.missingPins.empty()
        ? CString(L"없음") : CString(L"확인 불가 · 번호 미수신");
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
    // Shared capture frames feed preview/overlays only. They never update
    // production totals, stored inspections, or Arduino sorting commands.
    const int left[] = {0, 558, 1116};
    const int right[] = {546, 1104, 1660};
    const UINT images[] = {TopImage, LeftImage, RightImage};
    const wchar_t* channels[] = {L"TOP", L"LEFT", L"RIGHT"};
    const wchar_t* titles[] = {L"TOP · 상부 카메라", L"LEFT · 좌측 카메라", L"RIGHT · 우측 카메라"};
    const wchar_t* purposes[] = {L"YOLO · 상부 검사", L"OpenCV · PIN 01–08", L"OpenCV · PIN 09–16"};
    for (int i = 0; i < 3; ++i)
    {
        Panel({left[i], 0, right[i], 398}, titles[i], purposes[i]);
        LiveImage(images[i], {left[i] + 1, 42, right[i] - 1, 344}, channels[i]);
        Text(CameraStateFirst + i, L"영상 · 미연결", {left[i] + 13, 354, right[i] - 13, 372}, 9, Hmi::Amber, true);
        Text(CameraProcessFirst + i, L"검출 처리 · 연결 대기", {left[i] + 13, 375, right[i] - 13, 393}, 9, Hmi::Muted);
    }

    Panel({0, 410, 1010, 578}, L"최근 확정 검사 결과", L"실시간 검출 표시와 별도");
    Text(FinalResult, L"—", {16, 462, 124, 501}, 15, Hmi::Ink, true);
    Text(InspectionTitle, L"검사 ID    —", {143, 457, 513, 480}, 9, Hmi::Ink, true);
    Text(Product, L"제품    —", {143, 485, 513, 508}, 9, Hmi::Ink);
    Text(Detail, L"불량 유형    —", {530, 457, 994, 480}, 9, Hmi::Ink);
    Text(MissingPins, L"누락 핀    —", {530, 485, 994, 508}, 9, Hmi::Ink);
    Text(RouteStatus, L"분류 목표: 미결정    |    Arduino 수락 경로: 수신 확인 전", {16, 522, 994, 543}, 9, Hmi::Muted);
    Text(Discharge, L"물리 배출: 확인 불가 · 센서 없음", {16, 550, 488, 572}, 9, Hmi::Muted);
    Text(InspectionNote, L"확정 검사 수신 대기", {502, 550, 994, 572}, 9, Hmi::Muted);

    Panel({1022, 410, 1660, 578}, L"현재 운전 수량", L"확정 검사만 집계");
    const wchar_t* names[] = {L"총 검사", L"정상", L"불량", L"보류"};
    const UINT counts[] = {CountTotal, CountPass, CountDefect, CountHold};
    const COLORREF colors[] = {Hmi::Ink, Hmi::Green, Hmi::Red, Hmi::Amber};
    for (int i = 0; i < 4; ++i)
    {
        const int x = 1037 + i * 155;
        Text(2120 + i, names[i], {x, 464, x + 140, 485}, 9, Hmi::Muted);
        Text(counts[i], L"—", {x, 491, x + 140, 530}, 19, colors[i], true);
    }
    Text(CounterSource, L"Flask 집계 수신 대기", {1037, 547, 1643, 570}, 9, Hmi::Muted);

    Panel({0, 590, 840, 734}, L"운전 준비 및 현재 오류", L"최신 설비 보고 기준");
    Text(MachineTitle, L"시작 불가 · 필수 장치 미연결", {16, 639, 824, 661}, 10, Hmi::Amber, true);
    Text(ReadinessReason, L"", {16, 666, 824, 690}, 9, Hmi::Muted);
    Text(OutputStates, L"", {16, 696, 824, 715}, 9, Hmi::Muted);
    Text(SideEstimate, L"측면 위치 · 모터 구동 시간 기반 추정", {16, 716, 824, 734}, 9, Hmi::Muted);

    Panel({852, 590, 1660, 734}, L"확정 결과 저장 · 전송", L"응답으로 확인한 상태");
    const wchar_t* saveLabels[] = {L"PC 이미지 저장", L"서버 전송", L"DB 기록"};
    const UINT saveControls[] = {SaveLocal, SendServer, SaveDatabase};
    for (int i = 0; i < 3; ++i)
    {
        const int x = 868 + i * 263;
        Text(2124 + i, saveLabels[i], {x, 640, x + 246, 662}, 9, Hmi::Muted);
        Text(saveControls[i], L"확인 불가", {x, 670, x + 246, 693}, 10, Hmi::Ink, true);
    }
    Text(StorageReceipt, L"확정 검사 수신 전 · 저장 응답 대기", {868, 707, 1643, 728}, 9, Hmi::Muted);
}

void CMonitoringDlg::Refresh()
{
    if (!Control(TopImage)) return;
    const ULONGLONG now = GetTickCount64();
    const CString currentProduct = m_data.DisplayProductType();
    const bool cameraProduct = currentProduct == L"카메라 모듈" || currentProduct == L"CAMERA_MODULE";
    const wchar_t* channels[] = {L"TOP", L"LEFT", L"RIGHT"};
    const UINT images[] = {TopImage, LeftImage, RightImage};
    for (int i = 0; i < 3; ++i)
    {
        const bool applicable = i == 0 || !cameraProduct;
        const CameraFrameSnapshot* frame = m_data.Camera(channels[i]);
        const bool fresh = m_data.CameraFresh(channels[i], now);
        auto* live = static_cast<CHmiLiveView*>(Control(images[i]));
        live->SetFrame(frame, applicable, now);
        CString state;
        if (!frame || !frame->connected) state = L"영상 · 미연결";
        else if (frame->demo) state = L"영상 · 시연 프레임 (실제 카메라 미연결)";
        else if (!fresh) state = L"영상 · 수신 지연 / 최신 프레임 확인 불가";
        else if (applicable && !live->HasLoadedFrame()) state = L"영상 · 데이터 수신 / 이미지 표시 오류";
        else state = L"영상 · 수신 중";
        if (!applicable) state += L"    검사 N/A";
        SetText(CameraStateFirst + i, state);
        SetTone(CameraStateFirst + i, fresh && (!applicable || live->HasLoadedFrame()) ? Hmi::Tone::Green : Hmi::Tone::Amber);
        SetText(CameraProcessFirst + i, ProcessingLabel(frame, fresh, applicable));
    }

    // Keep the last finalized product independent from both current live
    // overlays and the MCU's currently moving product inspection ID.
    const InspectionResult* record = m_data.LastConfirmedInspection();
    const CString result = record ? InspectionDisplayResult(*record) : CString();
    const CString verdict = result == L"PASS" ? L"정상" : result == L"DEFECT" ? L"불량" :
        result == L"HOLD" ? L"보류" : result == L"ERROR" ? L"검사 오류" : result == L"PENDING" ? L"검사 중" : L"—";
    SetText(FinalResult, verdict);
    SetTone(FinalResult, result == L"PASS" ? Hmi::Tone::Green : result == L"DEFECT" || result == L"ERROR" ?
        Hmi::Tone::Red : record ? Hmi::Tone::Amber : Hmi::Tone::Neutral);
    SetText(InspectionTitle, L"검사 ID    " + (record ? record->id : CString(L"—")));
    SetText(Product, L"제품    " + (record ? record->productType : CString(L"—")));
    SetText(Detail, L"불량 유형    " + (record ? (record->defectText.IsEmpty() ? CString(L"없음") : record->defectText) : CString(L"—")));
    const bool confirmedCamera = record && (record->productType == L"카메라 모듈" || record->productType == L"CAMERA_MODULE");
    SetText(MissingPins, L"누락 핀    " + (record ? confirmedCamera ? CString(L"해당 없음 (N/A)") : PinLabel(*record) : CString(L"—")));

    const auto& machine = m_data.machine;
    const bool known = machine.connected && machine.fresh;
    const CString target = record && !record->routeCode.IsEmpty() ? RouteLabel(record->routeCode) : CString(L"미결정");
    const CString accepted = known && record && machine.routeInspectionId == record->id && !machine.acceptedRouteCode.IsEmpty() ?
        RouteLabel(machine.acceptedRouteCode) : CString(L"수신 확인 전");
    SetText(RouteStatus, L"분류 목표: " + target + L"    |    Arduino 수락 경로: " + accepted);
    SetText(Discharge, L"물리 배출: 확인 불가 · 센서 없음");
    SetText(InspectionNote, !record ? L"확정 검사 수신 대기" : m_data.simulation ? L"시연 확정 결과 · 실제 검사와 별도" :
        m_data.apiConnected ? L"Flask 확정 결과" : L"마지막 확정 결과 · Flask 미연결");

    const int numbers[] = {m_data.production.total, m_data.production.pass, m_data.production.defect, m_data.production.hold};
    const UINT controls[] = {CountTotal, CountPass, CountDefect, CountHold};
    for (int i = 0; i < 4; ++i)
    {
        CString value = L"—";
        if (m_data.productionReceived) value.Format(L"%d", numbers[i]);
        SetText(controls[i], value);
    }
    SetText(CounterSource, !m_data.productionReceived ? L"Flask 집계 수신 대기 · 수량 미확인" : m_data.simulation ?
        L"시연 수량 · 실제 생산 집계와 별도" : m_data.apiConnected ? L"Flask 수신 집계 · 확정 검사 기준" : L"마지막 수신 수량 · Flask 갱신 중단");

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
        L"    상부 IR: " + (!known ? CString(L"확인 불가") : machine.topIr ? CString(L"감지") : CString(L"미감지")));
    CString quality;
    if (!m_data.qualityReceived) quality = L"품질 경고 수신 대기";
    else
    {
        int requested = 0;
        for (const auto& alert : m_data.alerts) if (alert.status == L"REQUESTED") ++requested;
        if (requested) quality.Format(L"품질 경고 확인 필요 %d건", requested);
        else quality = m_data.apiConnected ? L"미확인 품질 경고 없음" : L"품질 경고 갱신 중단";
    }
    SetText(SideEstimate, L"측면 위치: 모터 구동 시간으로 추정    |    " + quality);

    SetText(SaveLocal, record ? StorageLabel(record->localImageSaveState, L"저장 확인") : CString(L"확인 불가"));
    SetText(SendServer, record ? StorageLabel(record->serverTransferState, L"전송 확인") : CString(L"확인 불가"));
    SetText(SaveDatabase, record ? StorageLabel(record->databaseSaveState, L"기록 확인") : CString(L"확인 불가"));
    SetText(StorageReceipt, !record ? L"확정 검사 수신 전 · 저장 응답 대기" :
        record->storageReceiptId.IsEmpty() ? L"저장 응답 ID: 미수신 · 확인된 상태만 표시" : L"저장 응답 ID    " + record->storageReceiptId);
}
