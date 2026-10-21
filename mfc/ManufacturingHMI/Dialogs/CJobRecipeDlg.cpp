#include "pch.h"
#include "CJobRecipeDlg.h"

BEGIN_MESSAGE_MAP(CJobRecipeDlg, CDialogEx)
    ON_BN_CLICKED(Save, &CJobRecipeDlg::OnSave)
    ON_BN_CLICKED(Close, &CJobRecipeDlg::OnCloseButton)
    ON_CBN_SELCHANGE(Product, &CJobRecipeDlg::OnProductChanged)
    ON_CBN_SELENDOK(Product, &CJobRecipeDlg::OnProductAccepted)
    ON_CBN_SELENDCANCEL(Product, &CJobRecipeDlg::OnProductCancelled)
    ON_CBN_SELCHANGE(Recipe, &CJobRecipeDlg::OnRecipeChanged)
    ON_CBN_SELENDOK(Recipe, &CJobRecipeDlg::OnRecipeAccepted)
    ON_CBN_SELENDCANCEL(Recipe, &CJobRecipeDlg::OnRecipeCancelled)
    ON_WM_TIMER()
    ON_WM_DESTROY()
    ON_WM_CLOSE()
END_MESSAGE_MAP()

CJobRecipeDlg::CJobRecipeDlg(CDataManager& data, CWnd* parent)
    : CDialogEx(IDD, parent), m_data(data), m_owner(parent) {}

void CJobRecipeDlg::Open(bool activate)
{
    if (!GetSafeHwnd() && !Create(IDD, m_owner)) return;
    Refresh();
    if (activate) { CenterWindow(m_owner); ShowWindow(SW_SHOW); SetForegroundWindow(); }
}

BOOL CJobRecipeDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();
    auto* product = static_cast<CComboBox*>(GetDlgItem(Product));
    product->AddString(L"MCP3008"); product->AddString(L"카메라 모듈");
    static_cast<CEdit*>(GetDlgItem(JobId))->SetLimitText(80);
    if (m_data.operations.HasDraft())
    {
        const auto& draft = m_data.operations.Draft();
        SetDlgItemText(JobId, draft.jobId);
        m_selectedProduct = draft.productType == L"CAMERA_MODULE" ? 1 : 0;
        m_selectedRecipeId = draft.recipeId; m_selectedRecipeVersion = draft.recipeVersion;
        const auto& recipes = m_data.operations.Recipes();
        for (size_t index = 0; index < recipes.size(); ++index)
            if (recipes[index].id == draft.recipeId && recipes[index].version == draft.recipeVersion
                && recipes[index].productType == draft.productType)
                m_selectedRecipe = static_cast<int>(index);
    }
    product->SetCurSel(m_selectedProduct);
    RebuildRecipes(); Refresh();
    SetTimer(1, 300, nullptr);
    return TRUE;
}

CString CJobRecipeDlg::ProductCode() const
{
    return m_selectedProduct == 1 ? CString(L"CAMERA_MODULE") : CString(L"MCP3008");
}

bool CJobRecipeDlg::DraftLocked() const
{
    const auto& machine = m_data.machine;
    if (m_data.job.active || machine.inspectionBusy || m_data.HasPendingCommand()) return true;
    if (!machine.connected || !machine.fresh) return false;
    const bool idle = machine.state == L"STOPPED" || machine.state == L"IDLE";
    const bool noKnownMotion = (machine.mainConveyor == L"STOP" || machine.mainConveyor == L"UNKNOWN")
        && (machine.subConveyor == L"STOP" || machine.subConveyor == L"UNKNOWN");
    return !idle || !noKnownMotion;
}

void CJobRecipeDlg::RebuildRecipes()
{
    auto* combo = static_cast<CComboBox*>(GetDlgItem(Recipe));
    if (!combo || combo->GetDroppedState()) return;
    combo->ResetContent();
    const auto& catalog = m_data.operations.Recipes();
    m_catalogRevision = m_data.operations.CatalogRevision();
    combo->AddString(m_data.operations.CatalogReceived()
        ? L"레시피 미선택" : L"레시피 목록 미수신");
    combo->SetItemData(0, 0);
    int selected = 0;
    for (size_t index = 0; index < catalog.size(); ++index)
    {
        const auto& recipe = catalog[index];
        if (recipe.productType != ProductCode()) continue;
        CString label;
        label.Format(L"%s · v%s%s%s", recipe.id.GetString(), recipe.version.GetString(),
            recipe.label.IsEmpty() ? L"" : L" · ", recipe.label.GetString());
        const int row = combo->AddString(label);
        combo->SetItemData(row, static_cast<DWORD_PTR>(index + 1));
        if (recipe.id == m_selectedRecipeId && recipe.version == m_selectedRecipeVersion)
        {
            selected = row; m_selectedRecipe = static_cast<int>(index);
        }
    }
    if (!selected)
    {
        m_selectedRecipe = -1; m_selectedRecipeId.Empty(); m_selectedRecipeVersion.Empty();
    }
    combo->SetCurSel(selected);
    combo->EnableWindow(!DraftLocked() && combo->GetCount() > 1);
}

void CJobRecipeDlg::Refresh()
{
    if (!GetSafeHwnd()) return;
    const bool locked = DraftLocked();
    GetDlgItem(JobId)->EnableWindow(!locked); GetDlgItem(Product)->EnableWindow(!locked);
    GetDlgItem(Save)->EnableWindow(!locked);
    auto* combo = static_cast<CComboBox*>(GetDlgItem(Recipe));
    if (m_catalogRevision != m_data.operations.CatalogRevision() && !combo->GetDroppedState())
        RebuildRecipes();
    combo->EnableWindow(!locked && combo->GetCount() > 1);
    // No provider currently implements these actions. A local draft or recipe
    // selection must never enable them or overwrite m_data.job.
    GetDlgItem(Start)->EnableWindow(FALSE); GetDlgItem(Finish)->EnableWindow(FALSE);
    GetDlgItem(Apply)->EnableWindow(FALSE);
    SetDlgItemText(Inspection, ProductCode() == L"MCP3008"
        ? L"TOP: YOLO  /  LEFT: OpenCV (핀 1~8)  /  RIGHT: OpenCV (핀 9~16)"
        : L"TOP: YOLO  /  LEFT: 해당 없음 (N/A)  /  RIGHT: 해당 없음 (N/A)");
    CString current;
    if (m_data.job.jobId.IsEmpty()) current = L"현재 작업: 미수신\r\n적용 레시피: 확인 불가";
    else current.Format(L"%s작업: %s  /  상태: %s\r\n제품: %s  /  레시피: %s  /  버전: %s",
        m_data.simulation ? L"[시연] " : L"현재 수신 ", m_data.job.jobId.GetString(),
        m_data.job.active ? L"활성 보고" : L"비활성 보고", m_data.job.productType.GetString(),
        m_data.job.recipeId.IsEmpty() ? L"미수신" : m_data.job.recipeId.GetString(),
        m_data.job.recipeVersion.IsEmpty() ? L"미수신" : m_data.job.recipeVersion.GetString());
    SetDlgItemText(Current, current);
    CString draftState = L"보관된 로컬 초안 없음";
    if (m_data.operations.HasDraft())
    {
        const auto& draft = m_data.operations.Draft();
        draftState.Format(L"보관된 초안: %s  /  %s  /  %s\r\n세션 내 보관: %s · 서버 미저장 / 장비 미적용",
            draft.jobId.GetString(), draft.productType.GetString(),
            draft.recipeId.IsEmpty() ? L"레시피 미선택" : draft.recipeId.GetString(), draft.savedAt.GetString());
    }
    SetDlgItemText(DraftState, draftState);
    SetDlgItemText(Reason, locked
        ? L"현재 작업 활성·운전·검사·명령 상태로 초안 편집이 제한됩니다. 시작·종료·적용 규약은 미연결입니다."
        : m_feedback.IsEmpty()
            ? L"로컬 초안만 편집할 수 있습니다. 실제 작업 생성·종료, 레시피 적용은 서버/MCU 규약 및 응답 연결 후 지원합니다."
            : m_feedback.GetString());
}

void CJobRecipeDlg::OnSave()
{
    OperatorJobDraft draft;
    GetDlgItemText(JobId, draft.jobId); draft.productType = ProductCode();
    draft.recipeId = m_selectedRecipeId; draft.recipeVersion = m_selectedRecipeVersion;
    const bool saved = m_data.operations.SaveDraft(draft, DraftLocked(), m_feedback);
    Refresh();
    if (saved) m_data.Log(L"[로컬 초안] " + draft.jobId + L" 보관 · 서버 저장/장비 적용 없음");
}

void CJobRecipeDlg::OnProductChanged()
{
    if (!static_cast<CComboBox*>(GetDlgItem(Product))->GetDroppedState()) OnProductAccepted();
}
void CJobRecipeDlg::OnProductAccepted()
{
    auto* combo = static_cast<CComboBox*>(GetDlgItem(Product));
    const int choice = combo->GetCurSel();
    if (DraftLocked() || choice < 0 || choice > 1) { OnProductCancelled(); return; }
    if (choice != m_selectedProduct)
    {
        m_selectedProduct = choice; m_selectedRecipe = -1;
        m_selectedRecipeId.Empty(); m_selectedRecipeVersion.Empty(); RebuildRecipes();
    }
    Refresh();
}
void CJobRecipeDlg::OnProductCancelled()
{
    static_cast<CComboBox*>(GetDlgItem(Product))->SetCurSel(m_selectedProduct);
}
void CJobRecipeDlg::OnRecipeChanged()
{
    if (!static_cast<CComboBox*>(GetDlgItem(Recipe))->GetDroppedState()) OnRecipeAccepted();
}
void CJobRecipeDlg::OnRecipeAccepted()
{
    auto* combo = static_cast<CComboBox*>(GetDlgItem(Recipe));
    const int choice = combo->GetCurSel();
    if (DraftLocked() || choice < 0) { OnRecipeCancelled(); return; }
    const DWORD_PTR data = combo->GetItemData(choice);
    m_selectedRecipe = data && data != static_cast<DWORD_PTR>(CB_ERR)
        ? static_cast<int>(data - 1) : -1;
    const auto& recipes = m_data.operations.Recipes();
    if (m_catalogRevision != m_data.operations.CatalogRevision())
    {
        RebuildRecipes(); return;
    }
    if (m_selectedRecipe >= 0 && static_cast<size_t>(m_selectedRecipe) < recipes.size())
    {
        m_selectedRecipeId = recipes[static_cast<size_t>(m_selectedRecipe)].id;
        m_selectedRecipeVersion = recipes[static_cast<size_t>(m_selectedRecipe)].version;
    }
    else { m_selectedRecipeId.Empty(); m_selectedRecipeVersion.Empty(); }
}
void CJobRecipeDlg::OnRecipeCancelled()
{
    auto* combo = static_cast<CComboBox*>(GetDlgItem(Recipe));
    int selected = 0;
    for (int row = 1; row < combo->GetCount(); ++row)
        if (combo->GetItemData(row) == static_cast<DWORD_PTR>(m_selectedRecipe + 1)) selected = row;
    combo->SetCurSel(selected);
}
void CJobRecipeDlg::OnTimer(UINT_PTR id) { if (id == 1 && IsWindowVisible()) Refresh(); CDialogEx::OnTimer(id); }
void CJobRecipeDlg::OnDestroy() { KillTimer(1); CDialogEx::OnDestroy(); }
void CJobRecipeDlg::OnCancel() { ShowWindow(SW_HIDE); }
void CJobRecipeDlg::OnCloseButton() { OnCancel(); }
void CJobRecipeDlg::OnClose() { OnCancel(); }
