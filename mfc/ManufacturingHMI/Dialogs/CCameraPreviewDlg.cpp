#include "pch.h"
#include "CCameraPreviewDlg.h"
#include "HmiTheme.h"
#include "../resource.h"

BEGIN_MESSAGE_MAP(CCameraPreviewDlg, CDialogEx)
    ON_WM_CLOSE()
    ON_WM_TIMER()
    ON_WM_CTLCOLOR()
    ON_CBN_SELCHANGE(IDC_CAMERA_SELECT, &CCameraPreviewDlg::OnCameraChanged)
    ON_BN_CLICKED(IDC_CAMERA_CLOSE, &CCameraPreviewDlg::OnCloseButton)
END_MESSAGE_MAP()

CCameraPreviewDlg::CCameraPreviewDlg(CDataManager& data, CWnd* parent)
    : CDialogEx(IDD_CAMERA_PREVIEW_DLG, parent), m_owner(parent), m_data(data), m_videoBackground(Hmi::Navy)
{
}

void CCameraPreviewDlg::DoDataExchange(CDataExchange* exchange)
{
    CDialogEx::DoDataExchange(exchange);
    DDX_Control(exchange, IDC_CAMERA_SELECT, m_camera);
    DDX_Control(exchange, IDC_CAMERA_VIDEO, m_video);
    DDX_Control(exchange, IDC_CAMERA_CONNECTION, m_connection);
    DDX_Control(exchange, IDC_CAMERA_RECEPTION, m_reception);
}

BOOL CCameraPreviewDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();
    m_camera.AddString(L"TOP · 상부 카메라");
    m_camera.AddString(L"LEFT · 좌측 카메라");
    m_camera.AddString(L"RIGHT · 우측 카메라");
    m_camera.SetCurSel(0);
    Hmi::Font(m_videoFont, 17, true);
    m_video.SetFont(&m_videoFont);
    RefreshState();
    return TRUE;
}

CString CCameraPreviewDlg::SelectedCamera() const
{
    const wchar_t* cameras[] = {L"TOP", L"LEFT", L"RIGHT"};
    const int index = m_camera.GetCurSel();
    return index >= 0 && index < 3 ? cameras[index] : L"TOP";
}

void CCameraPreviewDlg::Open(bool activate)
{
    if (!GetSafeHwnd() && !Create(IDD_CAMERA_PREVIEW_DLG, m_owner)) return;
    RefreshState();
    if (activate)
    {
        SetTimer(1, 200, nullptr);
        CenterWindow(m_owner);
        ShowWindow(SW_SHOW);
        SetForegroundWindow();
    }
}

void CCameraPreviewDlg::RefreshState()
{
    if (!m_video.GetSafeHwnd()) return;
    const bool known = m_data.machine.connected && m_data.machine.fresh;
    const bool inspection = known && m_data.machine.inspectionBusy;
    CString message = SelectedCamera() + L" · ";
    CString reception;
    if (!known)
    {
        message += L"설비 상태 확인 대기";
        reception = L"영상 수신: 중지 · 설비 상태 확인 필요";
    }
    else if (inspection)
    {
        message += L"자동 검사 중 · 미리보기 일시중지";
        reception = L"영상 수신: 일시중지 · 검사 촬영 우선";
    }
    else
    {
        message += L"영상 연결 대기";
        reception = L"영상 수신: 대기";
    }
    if (message != m_lastVideoText)
    {
        m_lastVideoText = message;
        m_video.SetWindowText(message);
    }
    m_connection.SetWindowText(L"카메라 연결: 미연결");
    m_reception.SetWindowText(reception);
}

void CCameraPreviewDlg::OnCameraChanged() { RefreshState(); }
void CCameraPreviewDlg::OnTimer(UINT_PTR id)
{
    if (id == 1) RefreshState();
    CDialogEx::OnTimer(id);
}
void CCameraPreviewDlg::OnCloseButton() { OnCancel(); }
void CCameraPreviewDlg::OnCancel() { KillTimer(1); ShowWindow(SW_HIDE); }
void CCameraPreviewDlg::OnClose() { OnCancel(); }
HBRUSH CCameraPreviewDlg::OnCtlColor(CDC* dc, CWnd* control, UINT type)
{
    HBRUSH brush = CDialogEx::OnCtlColor(dc, control, type);
    if (control->GetDlgCtrlID() == IDC_CAMERA_VIDEO)
    {
        dc->SetBkColor(Hmi::Navy);
        dc->SetTextColor(RGB(204, 222, 234));
        return static_cast<HBRUSH>(m_videoBackground.GetSafeHandle());
    }
    return brush;
}

