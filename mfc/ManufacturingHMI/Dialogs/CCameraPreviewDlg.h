#pragma once
#include "afxdialogex.h"
#include "../Core/CDataManager.h"
#include "HmiTheme.h"
#include "../Communication/CCameraFrameInbox.h"

// One camera at a time, using the capture module's shared immutable live frames.
// API inspection still images are never reused as preview frames.
class CCameraPreviewDlg : public CDialogEx
{
public:
    CCameraPreviewDlg(CDataManager& data, CWnd* parent = nullptr);
    void Open(bool activate = true);
    void SetFrameInbox(std::shared_ptr<CCameraFrameInbox> inbox) { m_frameInbox = std::move(inbox); }
    void RefreshState();
    CString SelectedCamera() const;
protected:
    BOOL OnInitDialog() override;
    void DoDataExchange(CDataExchange*) override;
    void OnOK() override {}
    void OnCancel() override;
    afx_msg void OnClose();
    afx_msg void OnTimer(UINT_PTR);
    afx_msg void OnShowWindow(BOOL, UINT);
    afx_msg void OnCameraChanged();
    afx_msg void OnCameraAccepted();
    afx_msg void OnCameraCancelled();
    afx_msg void OnCloseButton();
    afx_msg HBRUSH OnCtlColor(CDC*, CWnd*, UINT);
    DECLARE_MESSAGE_MAP()
private:
    CWnd* m_owner = nullptr;
    CDataManager& m_data;
    std::shared_ptr<CCameraFrameInbox> m_frameInbox;
    CComboBox m_camera;
    CHmiLiveView m_video;
    CStatic m_connection, m_reception;
    CBrush m_videoBackground;
    int m_selectedCamera = 0;
    bool m_timerActive = false;
};

