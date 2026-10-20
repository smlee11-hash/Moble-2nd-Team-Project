#include "pch.h"
#include "CAlarmDlg.h"
#include "../resource.h"
#include "../Core/CDataManager.h"
#include "../Core/CCommandManager.h"

namespace
{
CString AlertStatusLabel(const CString& status)
{
    if (status == L"REQUESTED") return L"확인 필요";
    if (status == L"ACKNOWLEDGED") return L"확인됨 · 미해결";
    if (status == L"ACTION_RECORDED") return L"조치 기록 · 미해결";
    return L"상태 확인 필요";
}
}

BEGIN_MESSAGE_MAP(CAlarmDlg, CHmiPage)
    ON_NOTIFY(LVN_ITEMCHANGED, AlertList, &CAlarmDlg::OnAlertSelection)
    ON_BN_CLICKED(Acknowledge, &CAlarmDlg::OnAcknowledge)
END_MESSAGE_MAP()

CAlarmDlg::CAlarmDlg(CDataManager& data, CCommandManager& commands, CWnd* parent)
    : CHmiPage(IDD_ALARM_DLG, data, commands, parent)
{
}

void CAlarmDlg::Build()
{
    Text(0, L"알람 및 품질", {0, 0, 1420, 34}, 18, Hmi::Navy, true);

    Panel({0, 50, 700, 620}, L"설비 FAULT", L"Arduino");
    Text(FaultState, L"설비 상태 확인 중", {20, 111, 680, 158}, 25, Hmi::Green, true);
    Text(FaultDetail, L"오류 코드: 확인 중", {20, 199, 680, 230}, 12, Hmi::Ink, true);
    Text(FaultSource, L"설비 정지 원인: 확인 중", {20, 255, 680, 323}, 11, Hmi::Muted);
    Text(0, L"통신이 끊기면 설비 상태를 ‘확인 불가’로 표시합니다.",
        {20, 367, 680, 403}, 10, Hmi::Muted);
    Text(0, L"품질 경고 증가는 설비 FAULT 및 자동 정지와 구분합니다.",
        {20, 425, 680, 464}, 10, Hmi::Muted);

    Panel({714, 50, 1420, 620}, L"최근 품질 점검 알림", L"Flask");
    Text(AlertSource, L"품질 경고 수신 대기", {734, 108, 1400, 136}, 10, Hmi::Muted);
    List(AlertList, {734, 149, 1400, 383},
        {{L"발생 시각", 185}, {L"제품", 113}, {L"품질 경고", 175}, {L"상태", 165}});
    Text(AlertHeading, L"알림을 선택하세요", {734, 401, 1400, 431}, 11, Hmi::Ink, true);
    Text(AlertCreated, L"", {734, 439, 1400, 466}, 9, Hmi::Muted);
    Text(AlertStatus, L"", {734, 473, 1400, 500}, 10, Hmi::Amber, true);
    Button(Acknowledge, L"선택 경고 확인 (시연)", {734, 512, 1400, 555}, Hmi::Tone::Blue);
    Text(ActionResult, L"경고 확인은 문제 해결 판정과 별개입니다.",
        {734, 574, 1400, 611}, 10, Hmi::Muted);
}

int CAlarmDlg::FindAlert(const CString& id) const
{
    for (size_t index = 0; index < m_data.alerts.size(); ++index)
        if (m_data.alerts[index].id == id) return static_cast<int>(index);
    return -1;
}

void CAlarmDlg::RebuildAlertList()
{
    auto* list = static_cast<CListCtrl*>(Control(AlertList));
    CString signature;
    for (const auto& alert : m_data.alerts)
        signature += L"|" + alert.id + L"|" + alert.createdAt + L"|" + alert.productType +
            L"|" + alert.defectType + L"|" + alert.status;

    m_rebuildingList = true;
    if (signature != m_listSignature)
    {
        list->SetRedraw(FALSE);
        list->DeleteAllItems();
        m_rowAlertIds.clear();
        for (const auto& alert : m_data.alerts)
        {
            const int row = list->InsertItem(list->GetItemCount(), alert.createdAt);
            list->SetItemText(row, 1, alert.productType);
            list->SetItemText(row, 2, alert.defectType + L" 증가");
            list->SetItemText(row, 3, AlertStatusLabel(alert.status));
            // ItemData points into this list snapshot's IDs, rather than a mutable data index.
            list->SetItemData(row, static_cast<DWORD_PTR>(m_rowAlertIds.size()));
            m_rowAlertIds.push_back(alert.id);
        }
        m_listSignature = signature;
        list->SetRedraw(TRUE);
        list->Invalidate(FALSE);
    }

    for (int row = 0; row < list->GetItemCount(); ++row)
    {
        const size_t token = static_cast<size_t>(list->GetItemData(row));
        const bool selected = token < m_rowAlertIds.size() && m_rowAlertIds[token] == m_selectedAlertId;
        const UINT desired = selected ? LVIS_SELECTED | LVIS_FOCUSED : 0;
        if (list->GetItemState(row, LVIS_SELECTED | LVIS_FOCUSED) != desired)
            list->SetItemState(row, desired, LVIS_SELECTED | LVIS_FOCUSED);
    }
    m_rebuildingList = false;
}

void CAlarmDlg::Refresh()
{
    if (!Control(AlertList)) return;
    const auto& machine = m_data.machine;
    const bool known = machine.connected && machine.fresh;
    const bool fault = known && (machine.faultCode != 0 || machine.state == L"FAULT");
    SetText(FaultState, !known ? L"설비 상태 확인 불가" : fault ? L"설비 FAULT 발생" : L"이상 없음");
    SetTone(FaultState, !known ? Hmi::Tone::Amber : fault ? Hmi::Tone::Red : Hmi::Tone::Green);

    CString code = L"오류 코드: 확인 불가";
    if (known)
    {
        if (fault) code.Format(L"오류 코드: %d", machine.faultCode);
        else code = L"오류 코드: 없음";
    }
    SetText(FaultDetail, code);
    SetText(FaultSource, !known ? L"설비 정지 원인: 최신 MCU 상태 수신 필요" :
        fault ? L"설비 정지 원인: " + (machine.faultMessage.IsEmpty() ? CString(L"원인 확인 필요") : machine.faultMessage) :
        CString(L"설비 정지 원인: —"));

    SetText(AlertSource, m_data.apiConnected ? L"최근 품질 알림 · 시연 데이터" :
        L"Flask 미연결 · 마지막 수신값 · 갱신 중단");
    SetTone(AlertSource, m_data.apiConnected ? Hmi::Tone::Neutral : Hmi::Tone::Amber);
    if (m_selectedAlertId.IsEmpty())
    {
        const auto* initial = m_data.SelectedAlert();
        if (initial) m_selectedAlertId = initial->id;
    }
    int selected = FindAlert(m_selectedAlertId);
    if (selected < 0 && !m_data.alerts.empty())
    {
        selected = 0;
        m_selectedAlertId = m_data.alerts.front().id;
    }
    if (selected < 0) m_selectedAlertId.Empty();
    m_data.selectedAlert = selected;
    RebuildAlertList();

    const auto* alert = m_data.SelectedAlert();
    if (!alert)
    {
        SetText(AlertHeading, L"최근 품질 경고 없음");
        SetText(AlertCreated, L"");
        SetText(AlertStatus, L"");
        Enable(Acknowledge, false);
        return;
    }

    SetText(AlertHeading, alert->productType + L" · " + alert->defectType + L" 증가");
    SetText(AlertCreated, L"발생 시각: " + alert->createdAt);
    SetText(AlertStatus, AlertStatusLabel(alert->status));
    SetTone(AlertStatus, alert->status == L"REQUESTED" ? Hmi::Tone::Amber : Hmi::Tone::Blue);
    Enable(Acknowledge, m_data.simulation && m_data.apiConnected && alert->status == L"REQUESTED");
    Repaint();
}

void CAlarmDlg::OnAlertSelection(NMHDR* header, LRESULT* result)
{
    *result = 0;
    const auto* change = reinterpret_cast<NMLISTVIEW*>(header);
    if (m_rebuildingList || change->iItem < 0 || !(change->uChanged & LVIF_STATE) ||
        !(change->uNewState & LVIS_SELECTED)) return;

    auto* list = static_cast<CListCtrl*>(Control(AlertList));
    const size_t token = static_cast<size_t>(list->GetItemData(change->iItem));
    if (token >= m_rowAlertIds.size()) return;
    m_selectedAlertId = m_rowAlertIds[token];
    m_data.selectedAlert = FindAlert(m_selectedAlertId);
    SetText(ActionResult, L"경고 확인은 문제 해결 판정과 별개입니다.");
    Refresh();
}

void CAlarmDlg::OnAcknowledge()
{
    // Resolve the stable warning ID again at click time before mutating a record.
    const int selected = FindAlert(m_selectedAlertId);
    const bool accepted = m_data.AcknowledgeDemoAlert(selected);
    SetText(ActionResult, accepted ? L"선택 경고를 확인했습니다 (시연). 해결 판정은 별도입니다." :
        L"경고 확인을 처리하지 못했습니다. 연결 상태와 선택 항목을 확인하세요.");
    SetTone(ActionResult, accepted ? Hmi::Tone::Blue : Hmi::Tone::Amber);
    Refresh();
    if (GetParent()) GetParent()->PostMessage(WM_APP + 40);
}
