#include "pch.h"
#include "CJobRecipeDlg.h"
#include "../resource.h"
#include "../Core/CDataManager.h"
#include "../Core/CCommandManager.h"

BEGIN_MESSAGE_MAP(CJobRecipeDlg, CHmiPage)
    ON_BN_CLICKED(StartJob, &CJobRecipeDlg::OnStartJob)
    ON_BN_CLICKED(FinishJob, &CJobRecipeDlg::OnFinishJob)
    ON_CBN_SELENDOK(RecipeCombo, &CJobRecipeDlg::OnRecipeAccepted)
    ON_CBN_SELENDCANCEL(RecipeCombo, &CJobRecipeDlg::OnRecipeCancelled)
    ON_BN_CLICKED(ApplyRecipe, &CJobRecipeDlg::OnApplyRecipe)
    ON_WM_TIMER()
END_MESSAGE_MAP()

CJobRecipeDlg::CJobRecipeDlg(CDataManager& data, CCommandManager& commands, CWnd* parent)
    : CHmiPage(IDD_JOB_RECIPE_DLG, data, commands, parent)
{
}

void CJobRecipeDlg::Build()
{
    Text(2350, L"작업 및 레시피", {0, 0, 700, 34}, 16, Hmi::Navy, true);
    Panel({0, 50, 700, 620}, L"현재 작업", L"Flask");
    Text(2351, L"작업 상태", {24, 116, 160, 148}, 10, Hmi::Muted);
    Text(JobState, L"", {192, 110, 676, 151}, 17, Hmi::Navy, true);
    Text(JobSource, L"", {192, 154, 676, 181}, 9, Hmi::Muted);
    Text(2352, L"작업 ID", {24, 203, 160, 235}, 10, Hmi::Muted);
    Text(JobId, L"", {192, 203, 676, 235}, 11, Hmi::Navy, true);
    Text(2353, L"제품 종류", {24, 257, 160, 289}, 10, Hmi::Muted);
    Text(JobProduct, L"", {192, 257, 676, 289}, 11, Hmi::Ink, true);
    Text(2354, L"적용 레시피", {24, 311, 160, 343}, 10, Hmi::Muted);
    Text(JobRecipe, L"", {192, 311, 676, 343}, 11, Hmi::Blue, true);
    Button(StartJob, L"작업 시작 (시연)", {24, 384, 344, 429}, Hmi::Tone::Blue);
    Button(FinishJob, L"작업 종료 (시연)", {356, 384, 676, 429});
    Text(GateReason, L"", {24, 450, 676, 510}, 10, Hmi::Amber);
    Text(2355, L"작업 시작과 설비 자동 시작은 별도입니다.", {24, 552, 676, 582}, 10, Hmi::Muted);

    Panel({714, 50, 1420, 620}, L"레시피 선택", L"검사 구성");
    Text(2356, L"선택 레시피", {738, 116, 890, 148}, 10, Hmi::Muted);
    auto& combo = Combo(RecipeCombo, {906, 112, 1396, 242});
    combo.AddString(L"MCP3008-V1");
    combo.AddString(L"CAMERA-V1");
    Text(RecipeProduct, L"", {738, 180, 1396, 212}, 11, Hmi::Ink, true);
    Text(RecipeTop, L"TOP       YOLO", {738, 228, 1396, 260});
    Text(RecipeSide, L"", {738, 272, 1396, 316});
    Text(AppliedRecipe, L"", {738, 340, 1396, 372}, 10, Hmi::Blue, true);
    Button(ApplyRecipe, L"선택 레시피 적용 요청 (시연)", {738, 394, 1396, 439}, Hmi::Tone::Blue);
    Text(RequestState, L"", {738, 458, 1396, 514}, 10, Hmi::Muted);
    Text(2358, L"작업 종료와 설비 정지 확인 후 변경할 수 있습니다.", {738, 552, 1396, 582}, 10, Hmi::Muted);
}

void CJobRecipeDlg::Refresh()
{
    if (!Control(RecipeCombo)) return;
    const auto& job = m_data.job;
    SetText(JobState, job.active ? L"진행 중" : L"진행 작업 없음");
    SetTone(JobState, !m_data.apiConnected ? Hmi::Tone::Amber : job.active ? Hmi::Tone::Green : Hmi::Tone::Neutral);
    SetText(JobSource, m_data.apiConnected ? L"작업 상태 · 시연" : L"Flask 미연결 · 마지막 수신값");
    SetText(JobId, job.active ? job.jobId : CString(L"—"));
    SetText(JobProduct, job.productType);
    SetText(JobRecipe, job.recipeId);

    const bool idle = m_data.CanChangeJob() && !m_commands.IsPending();
    const bool safe = idle && m_pendingRecipe.IsEmpty();
    Enable(StartJob, safe && !job.active);
    Enable(FinishJob, safe && job.active);
    Enable(ApplyRecipe, safe && !job.active);
    if (!m_pendingRecipe.IsEmpty()) SetText(GateReason, L"레시피 적용 응답 대기 중");
    else if (!m_data.apiConnected) SetText(GateReason, L"Flask 미연결 · 작업 / 레시피 변경 불가");
    else if (!m_data.machine.connected || !m_data.machine.fresh) SetText(GateReason, L"설비 상태 확인 불가 · 변경 불가");
    else if (!idle) SetText(GateReason, L"운전·검사·명령 대기 중에는 변경할 수 없습니다.");
    else if (job.active) SetText(GateReason, L"작업 종료 가능 · 레시피 변경은 작업 종료 후");
    else SetText(GateReason, L"설비 정지 확인 · 작업 / 레시피 변경 가능");

    auto* combo = static_cast<CComboBox*>(Control(RecipeCombo));
    const CString draft = m_data.draftRecipeId.IsEmpty() ? job.recipeId : m_data.draftRecipeId;
    int index = combo->FindStringExact(-1, draft);
    if (index == CB_ERR) index = 0;
    // An open native list exposes its temporary hover/keyboard highlight as
    // GetCurSel(). Periodic status refresh must not move that highlight.
    if (!combo->GetDroppedState() && combo->GetCurSel() != index)
        combo->SetCurSel(index);
    const bool mcp = index == 0;
    SetText(RecipeProduct, mcp ? L"MCP3008 검사 구성" : L"카메라 모듈 검사 구성");
    SetText(RecipeSide, mcp ? L"LEFT     OpenCV          RIGHT     OpenCV" : L"LEFT     해당 없음       RIGHT     해당 없음");
    SetText(AppliedRecipe, L"현재 적용값 (시연)    " + job.recipeId);
    SetText(RequestState, m_requestFeedback);
    Enable(RecipeCombo, m_pendingRecipe.IsEmpty());
}

void CJobRecipeDlg::NotifyParent()
{
    Refresh();
    if (GetParent()) GetParent()->PostMessage(WM_APP + 40);
}

void CJobRecipeDlg::OnStartJob()
{
    if (!m_pendingRecipe.IsEmpty() || m_commands.IsPending()) return;
    m_requestFeedback = m_data.StartDemoJob() ?
        L"작업 시작 완료 (시연) · 자동 시작은 별도 요청" : L"작업 시작 조건을 확인해 주세요.";
    NotifyParent();
}

void CJobRecipeDlg::OnFinishJob()
{
    if (!m_pendingRecipe.IsEmpty() || m_commands.IsPending()) return;
    m_requestFeedback = m_data.FinishDemoJob() ?
        L"작업 종료 완료 (시연)" : L"작업 종료 조건을 확인해 주세요.";
    NotifyParent();
}

void CJobRecipeDlg::OnRecipeAccepted()
{
    if (!m_pendingRecipe.IsEmpty()) return;
    auto* combo = static_cast<CComboBox*>(Control(RecipeCombo));
    if (combo->GetCurSel() == CB_ERR) return;
    // SELENDOK covers an accepted click/Enter and closed-list arrow keys.
    // SELCHANGE also fires during browsing, so it must not commit the draft.
    combo->GetLBText(combo->GetCurSel(), m_data.draftRecipeId);
    m_requestFeedback = L"선택값 변경 · 적용 요청 전까지 현재 적용값 유지";
    Refresh();
}

void CJobRecipeDlg::OnRecipeCancelled()
{
    auto* combo = static_cast<CComboBox*>(Control(RecipeCombo));
    const CString draft = m_data.draftRecipeId.IsEmpty() ? m_data.job.recipeId : m_data.draftRecipeId;
    const int index = combo->FindStringExact(-1, draft);
    // Escape/focus loss can leave the native highlight on the browsed row.
    // Restore only the committed draft; cancellation never applies a recipe.
    combo->SetCurSel(index == CB_ERR ? 0 : index);
}

void CJobRecipeDlg::OnApplyRecipe()
{
    if (!m_data.CanChangeJob() || m_data.job.active || m_commands.IsPending() || !m_pendingRecipe.IsEmpty()) return;
    auto* combo = static_cast<CComboBox*>(Control(RecipeCombo));
    // Use the accepted candidate, never an open-list temporary highlight.
    const CString draft = m_data.draftRecipeId.IsEmpty() ? m_data.job.recipeId : m_data.draftRecipeId;
    if (combo->FindStringExact(-1, draft) == CB_ERR) return;
    m_pendingRecipe = draft;
    m_pendingConnectivity = m_data.ConnectivityGeneration();
    m_requestFeedback = L"적용 요청 중 (시연) · 현재 적용값 유지";
    m_data.Log(L"[시연] 레시피 적용 요청: " + m_pendingRecipe);
    if (!SetTimer(RecipeTimer, 650, nullptr))
    {
        m_pendingRecipe.Empty();
        m_requestFeedback = L"적용 요청 실패 · 기존 적용값 유지";
    }
    NotifyParent();
}

void CJobRecipeDlg::OnTimer(UINT_PTR timerId)
{
    if (timerId != RecipeTimer) { CHmiPage::OnTimer(timerId); return; }
    KillTimer(RecipeTimer);
    const CString requested = m_pendingRecipe;
    m_pendingRecipe.Empty();
    if (requested.IsEmpty()) return;
    // A brief disconnect/reconnect invalidates the request even when both links
    // are online again by the time its delayed demo response arrives.
    if (m_pendingConnectivity != m_data.ConnectivityGeneration() || !m_data.CanChangeJob()
        || m_data.job.active || m_commands.IsPending())
    {
        m_requestFeedback = L"연결·운전 조건 변경 · 적용 취소, 기존 값 유지";
        m_data.Log(L"[시연] 레시피 적용 취소: 연결 또는 상태 조건 변경");
    }
    else if (m_data.ApplyDemoRecipe(requested))
        m_requestFeedback = L"로컬 적용 완료 (시연) · MCU / AI 적용 미확인";
    else m_requestFeedback = L"적용 요청 거부 · 기존 적용값 유지";
    NotifyParent();
}
