#pragma once
#include "resource.h"
#include "Dialogs/HmiTheme.h"
#include "Communication/CInspectionReader.h"
#include "Dialogs/CCameraPreviewDlg.h"
#include "Core/CInspectionWorker.h"
#include <array>

class CManufacturingHMIDlg : public CDialogEx
{
public:
    CManufacturingHMIDlg(CWnd* parent = nullptr, bool preview = false);
    enum { IDD = IDD_MANUFACTURINGHMI_DIALOG };
    // Hand this shared inbox to the capture worker; workers never touch CWnd or data.
    std::shared_ptr<CCameraFrameInbox> LiveFrameInbox() const { return m_liveFrames; }
    // UI-thread setup only. The handler must own its captures, honour cancellation,
    // and never touch CWnd, command sending, production counts or DB writes.
    void SetInspectionHandler(CInspectionWorker::Handler handler, unsigned timeoutMs = 5000);
protected:
    BOOL OnInitDialog() override;
    void OnOK() override {}
    void OnCancel() override;
    afx_msg void OnPaint();
    afx_msg LRESULT OnPrintClient(WPARAM, LPARAM);
    afx_msg BOOL OnEraseBkgnd(CDC*);
    afx_msg HBRUSH OnCtlColor(CDC*, CWnd*, UINT);
    afx_msg void OnSize(UINT, int, int);
    afx_msg void OnGetMinMaxInfo(MINMAXINFO*);
    afx_msg void OnTimer(UINT_PTR);
    afx_msg void OnDestroy();
    afx_msg void OnNavigate(UINT);
    afx_msg void OnStart();
    afx_msg void OnStop();
    afx_msg void OnWebHistory();
    afx_msg LRESULT OnDataChanged(WPARAM, LPARAM);
    afx_msg LRESULT OnApiReadRequested(WPARAM, LPARAM);
    afx_msg LRESULT OnCameraPreviewRequested(WPARAM, LPARAM);
    DECLARE_MESSAGE_MAP()
private:
    friend class CHmiUiSmokeApp;
    bool m_preview = false, m_ready = false;
    int m_page = 0;
    CDataManager m_data;
    CCommandManager m_commands;
    std::unique_ptr<CInspectionReader> m_apiReader;
    std::unique_ptr<CInspectionWorker> m_inspectionWorker;
    CInspectionWorker::Handler m_inspectionHandler;
    unsigned m_inspectionTimeoutMs = 5000;
    std::shared_ptr<CCameraFrameInbox> m_liveFrames = std::make_shared<CCameraFrameInbox>();
    std::unique_ptr<CCameraPreviewDlg> m_cameraPreview;
    // The operator interface owns the monitoring and configuration pages.
    std::array<std::unique_ptr<CHmiPage>, 2> m_pages;
    std::array<CHmiButton, 2> m_navigation;
    CHmiButton m_start, m_stop, m_webHistory;
    CStatic m_mark, m_title, m_subtitle, m_jobLabel, m_jobValue;
    CStatic m_recipeLabel, m_recipeValue, m_demo, m_pageTitle, m_pageDescription;
    CStatic m_sideState, m_sideNotice, m_footer, m_clock, m_clockLabel;
    std::array<CStatic, 6> m_statusLabels, m_statusValues;
    std::array<Hmi::Tone, 6> m_statusTones{};
    CFont m_titleFont, m_font, m_boldFont, m_captionFont;
    CBrush m_navyBrush, m_headerBrush, m_whiteBrush, m_toolbarBrush, m_backgroundBrush;
    HICON m_icon = nullptr;
    void Arrange();
    void Refresh();
    void SwitchPage(int);
    void DrawCanvas(CDC&);
    void DrainApiEvents();
    void PumpInspection();
};
