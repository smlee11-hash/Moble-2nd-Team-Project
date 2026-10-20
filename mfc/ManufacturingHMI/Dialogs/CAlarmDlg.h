#pragma once
#include "HmiTheme.h"
#include <vector>

// Flask quality warnings never change the MCU's equipment FAULT or motion state.
class CAlarmDlg : public CHmiPage
{
public:
    CAlarmDlg(CDataManager& data, CCommandManager& commands, CWnd* parent = nullptr);
    void Build() override;
    void Refresh() override;

protected:
    enum : UINT
    {
        FaultState = 2200,
        FaultDetail = 2201,
        FaultSource = 2202,
        AlertList = 2207,
        AlertHeading = 2208,
        AlertCreated = 2212,
        AlertStatus = 2215,
        Acknowledge = 2216,
        AlertSource = 2250,
        ActionResult = 2251
    };

    afx_msg void OnAlertSelection(NMHDR* header, LRESULT* result);
    afx_msg void OnAcknowledge();
    DECLARE_MESSAGE_MAP()

private:
    CString m_listSignature;
    CString m_selectedAlertId;
    std::vector<CString> m_rowAlertIds;
    bool m_rebuildingList = false;

    int FindAlert(const CString& id) const;
    void RebuildAlertList();
};
