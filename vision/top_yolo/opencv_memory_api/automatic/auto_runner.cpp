#define NOMINMAX
#include <Windows.h>
#include "auto_runner.h"
#include "camera_frames.h"
#include "upload_service.h"
#include "serial_board.h"
#include "yolo_top_inspector.h"
#include <fstream>
#include <iterator>
#include <iostream>
#include <thread>
#include <atomic>
#include <chrono>

static std::atomic<bool> quitting{false};
static BOOL WINAPI control_handler(DWORD event) {
    if (event == CTRL_C_EVENT || event == CTRL_BREAK_EVENT) { quitting = true; return TRUE; }
    return FALSE;
}
static std::wstring wide(const std::string& value) {
    if (value.empty()) return {};
    int n = MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), nullptr, 0);
    if (!n) throw std::runtime_error("Invalid UTF-8 configuration");
    std::wstring out(n, L' ');
    MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, value.data(), static_cast<int>(value.size()), out.data(), n);
    return out;
}
int run_automatic(bool demo, bool retry_only) {
    CameraSettings cameras = load_camera_settings();
    YoloTopInspector yolo("yolo_config.yml");
    auto inspect_side = [&](const cv::Mat& image, int role) {
        auto range = role == RIGHT_CAMERA_ROLE ? cameras.right_search : default_search_range(false);
        auto r = inspect_live_frame(image, role, u8"미지정", DEFAULT_CONTRAST, &range);
        r.device_index = device_for_role(cameras, role); r.backend_name = cameras.backend_name;
        return r;
    };
    if (demo) {
        std::cout << u8"[DEMO] 가상 정지 신호/가상 시간/빈 프레임 + 실제 ONNX. 카메라·Arduino·API 연결 없음.\n";
        FlowOptions demo_flow; demo_flow.work_order_id=1; // Simulation only; never uploaded.
        InspectionController controller(demo_flow, [](int) { return cv::Mat(480, 640, CV_8UC3, cv::Scalar(0,0,0)); },
            [&](const TopCapture& c) { return yolo.inspect(c); }, inspect_side,
            [](const CycleResult& result) { std::cout << make_payload(result) << '\n'; return SendResult{false, "DEMO only; no API", false, false}; },
            [](const std::string& command) { std::cout << "[SIMULATED Arduino] " << command << '\n'; });
        controller.onSignal({SignalKind::Stopped, "demo01"}, 0);
        controller.tick(2499);
        controller.tick(2500);
        std::cout << u8"[DEMO] 메모리 검사 종료. 실제 DB에 저장하지 않았습니다.\n";
        return controller.result().execution == "Completed" ? 0 : 1;
    }
    std::ifstream file("automation_config.yml", std::ios::binary);
    if (!file) throw std::runtime_error("automation_config.yml missing");
    std::string text((std::istreambuf_iterator<char>(file)), {});
    cv::FileStorage cfg(text, cv::FileStorage::READ | cv::FileStorage::MEMORY);
    int configured = 0; cfg["configured"] >> configured;
    if (configured != 1 && !retry_only) throw std::runtime_error("Arduino protocol/API contract not confirmed. Configure automation_config.yml before --auto.");
    FlowOptions flow;
    cfg["station_id"] >> flow.station_id; cfg["settle_ms"] >> flow.settle_ms;
    cfg["stop_timeout_ms"] >> flow.stop_timeout_ms;
    std::string port, url, token_env, mode, outbox;
    int work_order = 0; cfg["work_order_id"] >> work_order; cfg["api_mode"] >> mode; cfg["outbox_dir"] >> outbox;
    if(mode!="validate" && mode!="store")throw std::runtime_error("api_mode must be validate or store");
    if(outbox.empty())throw std::runtime_error("outbox_dir required");
    int baud = 0, allow_http = 0;
    cfg["serial_port"] >> port; cfg["baud"] >> baud; cfg["api_url"] >> url;
    cfg["token_env"] >> token_env; cfg["allow_http"] >> allow_http;
    if (!retry_only && (baud < 1200 || baud > 2000000)) throw std::runtime_error("Invalid serial baud");
    HttpOptions http; http.url = wide(url); http.allow_http = allow_http == 1; http.validation_only = mode=="validate";
    const std::string suffix=mode=="validate"?"/api/v1/inspection-submissions/validate":"/api/v1/inspection-submissions";
    if(url.size()<suffix.size()||url.compare(url.size()-suffix.size(),suffix.size(),suffix)!=0)throw std::runtime_error("API URL does not match configured mode");
    cfg["api_timeout_ms"] >> http.timeout_ms;
    if (!token_env.empty()) {
        const auto name = wide(token_env);
        DWORD n = GetEnvironmentVariableW(name.c_str(), nullptr, 0);
        if (!n) throw std::runtime_error("Configured API token environment variable is missing");
        std::wstring token(n, L'\0');
        GetEnvironmentVariableW(name.c_str(), token.data(), n); token.resize(n - 1); http.bearer_token = token;
    }
    UploadService uploads(std::filesystem::u8path(outbox), http);
    quitting=false;SetConsoleCtrlHandler(control_handler, TRUE);
    unsigned int attempt=0;
    while(!quitting) {
        auto restored=uploads.replay();
        if(restored.saved)break;
        std::cerr << restored.reason << '\n';
        if(!restored.retryable) { SetConsoleCtrlHandler(control_handler,FALSE); return 2; }
        const int delays[]={2000,5000,10000,30000};
        int delay=delays[attempt<3?attempt++:3];
        for(int elapsed=0;elapsed<delay&&!quitting;elapsed+=100)std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    SetConsoleCtrlHandler(control_handler,FALSE);
    if(quitting)return 1;
    if(retry_only)return 0;
    if(work_order<=0)throw std::runtime_error("Set a server-confirmed work_order_id before capture");
    SerialBoard board(wide(port), static_cast<unsigned long>(baud));
    CameraFrames frames(cameras);
    InspectionController controller(flow, [&](int role) { return frames.fresh(role); },
        [&](const TopCapture& c) { return yolo.inspect(c); }, inspect_side,
        [&](const CycleResult& result) { return uploads.submit(result); },
        [&](const std::string& cmd) { board.command(cmd); },
        []() {
            // Explicit local handoff until the server/MFC work-order protocol is defined.
            std::ifstream input("automation_config.yml",std::ios::binary);
            if(!input)throw std::runtime_error("Cannot read current work order");
            std::string data((std::istreambuf_iterator<char>(input)),{});
            cv::FileStorage current(data,cv::FileStorage::READ|cv::FileStorage::MEMORY);
            auto value=current["work_order_id"];
            if(!value.isInt() || int(value)<=0)throw std::runtime_error("Current server work_order_id must be a positive integer");
            return int(value);
        });
    quitting = false; SetConsoleCtrlHandler(control_handler, TRUE);
    std::cout << u8"자동 검사 대기. STOPPED 후 2.5초(설정값) 대기, 검사 후 JSON+PNG 전송 대기 보관 및 multipart 전송. 종료 Ctrl+C.\n";
    std::string printed, last_error;
    try {
        while (!quitting) {
            auto now = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
            for (const auto& event : board.poll()) controller.onSignal(event, now);
            controller.tick(now);
            if (!controller.pendingJson().empty() && printed != controller.result().inspection_id) {
                printed = controller.result().inspection_id;
                std::cout << controller.pendingJson() << '\n';
            }
            if (last_error != controller.deliveryError()) {
                last_error = controller.deliveryError();
                if (!last_error.empty()) std::cerr << last_error << u8" / 전송 대기 자료 보관, 다음 제품 보류\n";
            }
            if (controller.state() == FlowState::Fault || controller.state()==FlowState::NeedsReview || controller.state()==FlowState::ValidatedOnly) {
                std::cerr << u8"자동 진행 보류: 검증 전용 또는 사용자 확인 필요. DB 저장 완료로 간주하지 않습니다.\n";
                break;
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
        }
    } catch (...) { SetConsoleCtrlHandler(control_handler, FALSE); throw; }
    SetConsoleCtrlHandler(control_handler, FALSE);
    if (controller.state() == FlowState::PendingApi) std::cerr << u8"전송 미확인 요청은 outbox에 보관됩니다. 재시작 시 복원합니다.\n";
    return controller.state() == FlowState::AwaitClear || controller.state()==FlowState::Idle ? 0 : 2;
}
