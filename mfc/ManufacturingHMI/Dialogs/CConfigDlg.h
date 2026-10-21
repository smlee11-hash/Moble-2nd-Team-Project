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
    void PumpSerial();
    void CloseSerial();
    CString ServerUrl() const;
    CString InspectionPath() const;
private:
    enum ControlId : UINT
    {
        ComPort = 2400, BaudRate = 2401, McuState = 2402,
        McuConnect = 2403, McuDisconnect = 2404, McuFeedback = 2405,
        ApiBase = 2407, ApiState = 2408, ApiTest = 2410, ApiFeedback = 2411,
        QueryTarget = 2412, QueryNotice = 2413, ApiStop = 2415, PassageId = 2416,
        CameraTopState = 2420, CameraLeftState = 2421, CameraRightState = 2422,
        CameraTopInfo = 2423, CameraLeftInfo = 2424, CameraRightInfo = 2425,
        ManualHostNotice = 2426
    };
    CString m_mcuFeedback = L"USB Serial 통신 연동 대기";
    CString m_apiFeedback;
    CSerialManager m_serial;
    std::unique_ptr<CManualDlg> m_manual;
    bool m_hasPorts = false;
    ULONGLONG m_lastSerialPoll=0;
    int m_querySelection = 0;
    void ArrangeManual();
    void RefreshCameras();
    void NotifyParent();
    afx_msg void OnMcuConnect();
    afx_msg void OnMcuDisconnect();
    afx_msg void OnApiTest();
    afx_msg void OnApiStop();
    afx_msg void OnQueryAccepted();
    afx_msg void OnQueryCancelled();
    afx_msg void OnQueryChanged();
    afx_msg void OnSize(UINT type, int cx, int cy);
    afx_msg LRESULT OnManualChanged(WPARAM, LPARAM);
    DECLARE_MESSAGE_MAP()
};
