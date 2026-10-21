#include "pch.h"
#include "ManufacturingHMI.h"
#include "ManufacturingHMIDlg.h"

BEGIN_MESSAGE_MAP(CManufacturingHMIApp, CWinApp)
END_MESSAGE_MAP()

CManufacturingHMIApp theApp;
CManufacturingHMIApp::CManufacturingHMIApp() {}

BOOL CManufacturingHMIApp::InitInstance()
{
    INITCOMMONCONTROLSEX controls{sizeof(INITCOMMONCONTROLSEX), ICC_WIN95_CLASSES | ICC_LISTVIEW_CLASSES};
    InitCommonControlsEx(&controls);
    CWinApp::InitInstance();
    SetRegistryKey(L"MobleTeam");
    AfxEnableControlContainer();
    CManufacturingHMIDlg dialog;
    m_pMainWnd = &dialog;
    dialog.DoModal();
    return FALSE;
}
