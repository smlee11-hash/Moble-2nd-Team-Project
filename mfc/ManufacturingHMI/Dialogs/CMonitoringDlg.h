#pragma once
#include "HmiTheme.h"

class CMonitoringDlg : public CHmiPage
{
public:
    CMonitoringDlg(CDataManager&, CCommandManager&, CWnd* parent = nullptr);
    CSize LayoutSize() const override { return CSize(1660, 740); }
    void Build() override;
    void Refresh() override;
protected:
    afx_msg void OnCameraPreview();
    DECLARE_MESSAGE_MAP()
private:
    friend class CHmiUiSmokeApp;
    enum : UINT
    {
        InspectionTitle = 2007, InspectionNote = 2008, FinalResult = 2009,
        TopImage = 2011, LeftImage = 2012, RightImage = 2013,
        CameraPreview = 2022,
        CountTotal = 2017, CountPass = 2018, CountDefect = 2019,
        CountHold = 2020, Detail = 2021, MachineTitle = 2070,
        RouteStatus = 2072, CounterSource = 2074,
        CameraStateFirst = 2090, CameraProcessFirst = 2093,
        Product = 2096, MissingPins = 2097, Discharge = 2098,
        ReadinessReason = 2100, OutputStates = 2101, SideEstimate = 2102,
        SaveLocal = 2103, SendServer = 2104, SaveDatabase = 2105,
        StorageReceipt = 2106,
        CurrentMode = 2650, CurrentRequest = 2651, CurrentExecution = 2652
    };
};
