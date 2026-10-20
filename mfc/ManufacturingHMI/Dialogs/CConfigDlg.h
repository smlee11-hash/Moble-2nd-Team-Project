#pragma once
#include "HmiTheme.h"
#include "../Communication/CSerialManager.h"
#include "../Communication/CApiClient.h"

class CManualDlg;

class CConfigDlg : public CHmiPage
{
public:
    CConfigDlg(CDataManager& data, CCommandManager& commands, CWnd* parent = nullptr);
    ~CConfigDlg() override;
    CSize LayoutSize() const override { return {1660, 740}; }
    void Build() override;
    void Refresh() override;
    CString ServerUrl() const;
private:
    enum ControlId : UINT
    {
        ComPort = 2400, BaudRate = 2401, McuState = 2402,
        McuConnect = 2403, McuDisconnect = 2404, McuFeedback = 2405,
        ApiBase = 2407, ApiState = 2408, ApiTest = 2410, ApiFeedback = 2411,
        ProductPreview = 2412, ProductNotice = 2413,
        CameraTopState = 2420, CameraLeftState = 2421, CameraRightState = 2422,
        CameraTopInfo = 2423, CameraLeftInfo = 2424, CameraRightInfo = 2425,
        ManualHostNotice = 2426
    };
    CString m_mcuFeedback = L"USB Serial 통신 연동 대기";
    CString m_apiFeedback = L"HTTP / JSON 통신 연동 대기";
    CSerialManager m_serial;
    CApiClient m_api;
    std::unique_ptr<CManualDlg> m_manual;
    bool m_hasPorts = false;
    void ArrangeManual();
    void RefreshCameras();
    void NotifyParent();
    afx_msg void OnMcuConnect();
    afx_msg void OnMcuDisconnect();
    afx_msg void OnApiTest();
    afx_msg void OnProductAccepted();
    afx_msg void OnProductCancelled();
    afx_msg void OnSize(UINT type, int cx, int cy);
    afx_msg LRESULT OnManualChanged(WPARAM, LPARAM);
    DECLARE_MESSAGE_MAP()
};
