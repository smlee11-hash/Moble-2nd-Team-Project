#pragma once
#include "HmiTheme.h"
#include "COperatorWidgets.h"
#include <array>

class CMonitoringDlg : public CHmiPage
{
public:
    CMonitoringDlg(CDataManager&, CCommandManager&, CWnd* parent = nullptr);
    CSize LayoutSize() const override { return CSize(1660, 740); }
    void Build() override;
    void Refresh() override;
    BOOL PreTranslateMessage(MSG* message) override;
private:
    friend class CHmiUiSmokeApp;
    friend class COperatorUiTestApp;
    enum : UINT
    {
        InspectionTitle = 2007, InspectionNote = 2008, FinalResult = 2009,
        TopImage = 2011, LeftImage = 2012, RightImage = 2013,
        CountTotal = 2017, CountPass = 2018, CountDefect = 2019,
        CountHold = 2020, Detail = 2021, MachineTitle = 2070,
        RouteStatus = 2072, CounterSource = 2074,
        CameraStateFirst = 2090, CameraProcessFirst = 2093,
        Product = 2096, MissingPins = 2097, Discharge = 2098,
        ReadinessReason = 2100, OutputStates = 2101, SideEstimate = 2102,
        SaveLocal = 2103, SendServer = 2104, SaveDatabase = 2105,
        StorageReceipt = 2106, FlowStatus = 2130,
        CountSummary = 2131, QualityStatus = 2132,
        PreviewCamera = 2140, QualityDetails = 2141,
        ResultLabelFirst = 2160
    };
    COperatorProcessFlow m_flow;
    CBrush m_flowHeaderBackground{RGB(248, 250, 252)};
    std::array<COperatorQualityCard, 3> m_qualityCards;
    CToolTipCtrl m_resultTips;
    void SetResultValue(UINT id, const CString& value);
    void ArrangeWidgets();
    afx_msg void OnSize(UINT type, int cx, int cy);
    afx_msg HBRUSH OnCtlColor(CDC*, CWnd*, UINT);
    afx_msg void OnOperatorAction(UINT);
    afx_msg void OnPreviewCamera();
    afx_msg void OnQualityDetails();
    DECLARE_MESSAGE_MAP()
};
