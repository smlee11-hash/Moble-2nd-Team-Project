#include "pch.h"
#include "CCameraPreviewDlg.h"
#include "HmiTheme.h"
#include "../resource.h"

BEGIN_MESSAGE_MAP(CCameraPreviewDlg, CDialogEx)
    ON_WM_CLOSE()
    ON_WM_TIMER()
    ON_WM_SHOWWINDOW()
    ON_WM_CTLCOLOR()
    ON_CBN_SELCHANGE(IDC_CAMERA_SELECT, &CCameraPreviewDlg::OnCameraChanged)
    ON_CBN_SELENDOK(IDC_CAMERA_SELECT, &CCameraPreviewDlg::OnCameraAccepted)
    ON_CBN_SELENDCANCEL(IDC_CAMERA_SELECT, &CCameraPreviewDlg::OnCameraCancelled)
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
    m_video.ModifyStyle(SS_TYPEMASK, SS_LEFT);
    RefreshState();
    return TRUE;
}

CString CCameraPreviewDlg::SelectedCamera() const
{
    const wchar_t* cameras[] = {L"TOP", L"LEFT", L"RIGHT"};
    const int index = m_selectedCamera;
    return index >= 0 && index < 3 ? cameras[index] : L"TOP";
}

void CCameraPreviewDlg::Open(bool activate)
{
    if (!GetSafeHwnd() && !Create(IDD_CAMERA_PREVIEW_DLG, m_owner)) return;
    RefreshState();
    if (activate)
    {
        CenterWindow(m_owner);
        ShowWindow(SW_SHOW);
        SetForegroundWindow();
    }
}

void CCameraPreviewDlg::RefreshState()
{
    if (!m_video.GetSafeHwnd()) return;
    if (m_frameInbox) m_frameInbox->DrainTo(m_data);
    const CString selected = SelectedCamera();
    m_video.channel = selected;
    const auto* frame = m_data.Camera(selected);
    const ULONGLONG now = GetTickCount64();
    const bool inspection = m_data.machine.inspectionBusy;
    const bool known = m_data.machine.connected && m_data.machine.fresh;
    CString reception;
    if (inspection)
    {
        m_video.SetFrame(nullptr, true, now);
        reception = known ? L"영상 수신: 일시중지 · 검사 촬영 우선" :
            L"영상 수신: 일시중지 · 마지막 검사 상태 확인 필요";
    }
    else
    {
        // All three physical cameras remain selectable for maintenance even
        // when the last inspected camera-module product did not need sides.
        m_video.SetFrame(frame, true, now);
        if (!frame || !frame->connected) reception = L"영상 수신: 영상 연결 대기";
        else if (frame->demo) reception = L"영상 수신: 시연 프레임 · 실제 카메라 아님";
        else if (m_video.IsFrameFresh())
        {
            reception.Format(L"영상 수신: 수신 중 · %s · 프레임 %llu", selected.GetString(),
                static_cast<unsigned long long>(m_video.Sequence()));
        }
        else if (!m_data.CameraFresh(selected, now)) reception = L"영상 수신: 중단 / 대기 · 최신 프레임 없음";
        else reception = L"영상 수신: 이미지 디코딩 실패";
    }
    const bool fresh = frame && !frame->demo && m_data.CameraFresh(selected, now);
    m_connection.SetWindowText(selected + (fresh ? L" 카메라 연결: 프레임 수신 확인" :
        L" 카메라 연결: 미연결 / 최신 수신 확인 불가"));
    m_reception.SetWindowText(reception);
}

void CCameraPreviewDlg::OnCameraChanged()
{
    if (!m_camera.GetDroppedState()) OnCameraAccepted();
}
void CCameraPreviewDlg::OnCameraAccepted()
{
    const int choice = m_camera.GetCurSel();
    if (choice >= 0 && choice < 3) m_selectedCamera = choice;
    RefreshState();
}
void CCameraPreviewDlg::OnCameraCancelled()
{
    m_camera.SetCurSel(m_selectedCamera);
    RefreshState();
}
void CCameraPreviewDlg::OnShowWindow(BOOL show, UINT status)
{
    CDialogEx::OnShowWindow(show, status);
    if (show)
    {
        if (!m_timerActive) m_timerActive = SetTimer(1, 33, nullptr) != 0;
        RefreshState();
    }
    else
    {
        KillTimer(1); m_timerActive = false;
        m_video.SetFrame(nullptr, true, GetTickCount64());
    }
}
void CCameraPreviewDlg::OnTimer(UINT_PTR id)
{
    if (id == 1) RefreshState();
    CDialogEx::OnTimer(id);
}
void CCameraPreviewDlg::OnCloseButton() { OnCancel(); }
void CCameraPreviewDlg::OnCancel()
{
    KillTimer(1); m_timerActive = false;
    m_video.SetFrame(nullptr, true, GetTickCount64());
    ShowWindow(SW_HIDE);
}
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

