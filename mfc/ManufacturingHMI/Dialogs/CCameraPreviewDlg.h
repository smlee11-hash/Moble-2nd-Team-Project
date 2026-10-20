#pragma once
#include "afxdialogex.h"
#include "../Core/CDataManager.h"

// One camera at a time. The stream adapter can later render into IDC_CAMERA_VIDEO.
// No camera device is opened or shared by the UI prototype.
class CCameraPreviewDlg : public CDialogEx
{
public:
    CCameraPreviewDlg(CDataManager& data, CWnd* parent = nullptr);
    void Open(bool activate = true);
    void RefreshState();
    CString SelectedCamera() const;
protected:
    BOOL OnInitDialog() override;
    void DoDataExchange(CDataExchange*) override;
    void OnOK() override {}
    void OnCancel() override;
    afx_msg void OnClose();
    afx_msg void OnTimer(UINT_PTR);
    afx_msg void OnCameraChanged();
    afx_msg void OnCloseButton();
    afx_msg HBRUSH OnCtlColor(CDC*, CWnd*, UINT);
    DECLARE_MESSAGE_MAP()
private:
    CWnd* m_owner = nullptr;
    CDataManager& m_data;
    CComboBox m_camera;
    CStatic m_video, m_connection, m_reception;
    CFont m_videoFont;
    CBrush m_videoBackground;
    CString m_lastVideoText;
};

