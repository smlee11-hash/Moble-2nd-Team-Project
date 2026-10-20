#pragma once
#include "HmiTheme.h"

class CJobRecipeDlg : public CHmiPage
{
public:
    CJobRecipeDlg(CDataManager& data, CCommandManager& commands, CWnd* parent = nullptr);
    void Build() override;
    void Refresh() override;
private:
    // Retain existing IDs for controls that remain in the minimal UI.
    enum ControlId : UINT
    {
        JobState = 2300, JobId = 2301, JobProduct = 2302, JobRecipe = 2303,
        StartJob = 2305, FinishJob = 2306, GateReason = 2307,
        RecipeCombo = 2312, RecipeProduct = 2313, RecipeTop = 2314, RecipeSide = 2315,
        AppliedRecipe = 2317, ApplyRecipe = 2318, RequestState = 2319, JobSource = 2357
    };
    static constexpr UINT_PTR RecipeTimer = 23;
    CString m_pendingRecipe;
    unsigned m_pendingConnectivity = 0;
    CString m_requestFeedback = L"MCU / AI 적용 여부는 아직 확인되지 않았습니다.";
    void NotifyParent();
    afx_msg void OnStartJob();
    afx_msg void OnFinishJob();
    afx_msg void OnRecipeAccepted();
    afx_msg void OnRecipeCancelled();
    afx_msg void OnApplyRecipe();
    afx_msg void OnTimer(UINT_PTR timerId);
    DECLARE_MESSAGE_MAP()
};
