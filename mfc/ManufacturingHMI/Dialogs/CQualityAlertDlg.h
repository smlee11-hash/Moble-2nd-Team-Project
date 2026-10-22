#pragma once
#include "afxdialogex.h"
#include "../Core/CQualityMonitor.h"
#include "../resource.h"

// Modeless quality notices never disable the main STOP or change equipment.
class CQualityAlertDlg final : public CDialogEx
{
public:
    CQualityAlertDlg(CQualityMonitor& quality, CWnd* owner);
    void Open(bool activate = true);
    void ShowNotice(const QualityNotice&, bool activate = true);
    void Refresh();
protected:
    BOOL OnInitDialog() override;
    void OnOK() override {}
    void OnCancel() override;
    afx_msg void OnClose();
    afx_msg void OnAcknowledge();
    afx_msg void OnSelection(NMHDR*, LRESULT*);
    afx_msg BOOL OnEraseBkgnd(CDC*);
    afx_msg LRESULT OnPrintClient(WPARAM, LPARAM);
    afx_msg HBRUSH OnCtlColor(CDC*, CWnd*, UINT);
    DECLARE_MESSAGE_MAP()
private:
    CQualityMonitor& m_quality;
    CWnd* m_owner;
    CListCtrl m_list;
    std::uint64_t m_selected = 0;
    bool m_rebuilding = false;
    CBrush m_background{RGB(241,244,248)};
};
