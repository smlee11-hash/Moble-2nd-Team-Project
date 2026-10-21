#include "../automatic/inspection_controller.h"
#include "../automatic/http_result_client.h"
#include "../automatic/yolo_top_inspector.h"
#include <iostream>
#include <stdexcept>
#include <filesystem>

namespace fs = std::filesystem;
static void check(bool test, const char* text) { if (!test) throw std::runtime_error(text); }
static size_t file_count() { return static_cast<size_t>(std::distance(fs::directory_iterator(fs::current_path()), fs::directory_iterator{})); }
int main(int argc, char* argv[]) {
    try {
        const auto files_before = file_count();
        const cv::Mat frame(480,640,CV_8UC3,cv::Scalar(30,30,30));
        std::vector<int> capture_order; std::vector<std::string> commands, bodies;
        int top_calls=0, send_calls=0;
        FlowOptions flow; flow.work_order_id=7; int current_work=7;
        auto top = [&](const TopCapture& c) {
            ++top_calls; check(c.image_path.empty() && !c.image_saved && !c.image.empty(), "Frame must be memory-only");
            TopInspectionResult t; t.inspection_id=c.inspection_id;
            t.execution_status=TopExecutionStatus::Completed; t.product_type=TopProductType::MCP3008;
            t.judgment=TopJudgment::Pass; t.annotated_image=c.image.clone(); return t;
        };
        auto side = [&](const cv::Mat& image,int role) {
            LiveInspection s; s.original=image.clone(); s.camera_index=role; s.pins.valid=true; s.status="normal";
            if(role==2) { s.pins.missing_positions={2}; s.pins.missing_pin_numbers={10}; }
            return s;
        };
        auto capture = [&](int role) { capture_order.push_back(role); return frame; };
        auto command = [&](const std::string& s) { commands.push_back(s); };
        InspectionController c(flow,capture,top,side,[&](const CycleResult& cycle){
            const auto json=make_payload(cycle);
            ++send_calls; bodies.push_back(json); return SendResult{send_calls>=2,"temporary failure"};
        },command,[&] { return current_work; });
        c.onSignal({SignalKind::Detected,"cycle1"},0);
        check(commands==std::vector<std::string>{"STOP cycle1"},"Detection must request stop");
        c.tick(1000); check(top_calls==0,"Do not capture before stopped");
        c.onSignal({SignalKind::Stopped,"wrong"},1100); c.tick(2000); check(top_calls==0,"Wrong stop ID accepted");
        c.onSignal({SignalKind::Stopped,"cycle1"},2000);
        c.onSignal({SignalKind::Stopped,"cycle1"},3000); // 재수신으로 타이머 연장 금지
        current_work=99;
        c.tick(4499); check(top_calls==0,"Captured before 2500ms wait");
        c.tick(4500);
        check(capture_order==std::vector<int>({0,1,2}),"Wrong capture order");
        check(c.state()==FlowState::PendingApi && send_calls==1,"Failed API must remain pending");
        check(c.result().work_order_id==7,"Active product changed work order");
        check(c.result().judgment=="DEFECT","Side defect not aggregated");
        c.onSignal({SignalKind::Stopped,"cycle2"},5000); c.tick(6499);
        check(top_calls==1 && send_calls==1,"Busy event caused duplicate capture/send");
        c.tick(6500); check(c.state()==FlowState::AwaitClear,"Successful ACK must await CLEAR");
        check(bodies.size()==2 && bodies[0]==bodies[1],"Retry changed JSON");
        check(commands.back()=="DONE cycle1","Missing completed command");
        cv::FileStorage j(bodies[0],cv::FileStorage::READ|cv::FileStorage::MEMORY);
        check(j["sides"].size()==2 && std::string(j["judgment"])=="DEFECT","Incomplete aggregate JSON");
        c.onSignal({SignalKind::Clear,"wrong"},7600); check(c.state()==FlowState::AwaitClear,"Wrong CLEAR accepted");
        c.onSignal({SignalKind::Clear,"cycle1"},7700); c.onSignal({SignalKind::Stopped,"cycle1"},7800);
        c.tick(12000); check(top_calls==1,"Completed event reprocessed");
        c.onSignal({SignalKind::Stopped,"next_job"},13000);
        check(c.result().work_order_id==99,"Next product did not capture new work order");
        int invalid_frames=0;
        InspectionController missing({},[&](int){++invalid_frames;return frame;},top,side,
            [](const CycleResult&){throw std::runtime_error("Invalid job was submitted");return SendResult{};},command);
        missing.onSignal({SignalKind::Detected,"no_job"},0);missing.tick(10000);
        check(invalid_frames==0&&missing.state()==FlowState::NeedsReview&&commands.back()=="STOP no_job","Missing work order not blocked");
        int only_top=0;
        InspectionController cam(flow,[&](int role){++only_top;check(role==0,"Camera module used side camera");return frame;},
            [&](const TopCapture& in){ auto t=top(in);t.product_type=TopProductType::CameraModule;return t; },side,
            [](const CycleResult&){return SendResult{true,""};},command);
        cam.onSignal({SignalKind::Stopped,"cam1"},0);cam.tick(2500);
        check(only_top==1 && cam.result().sides.empty(),"Camera side skipping failed");
        int timeout_frames=0;
        InspectionController timeout(flow,[&](int){++timeout_frames;return frame;},top,side,
            [](const CycleResult&){return SendResult{true,""};},command);
        timeout.onSignal({SignalKind::Detected,"timeout"},0);timeout.tick(10000);
        check(timeout_frames==0 && timeout.state()==FlowState::Fault,"Stop timeout must not capture");
        InspectionController failure(flow,[](int)->cv::Mat{throw std::runtime_error("camera disconnected");},top,side,
            [](const CycleResult&){return SendResult{true,""};},command);
        failure.onSignal({SignalKind::Stopped,"failure"},0);failure.tick(2500);
        check(failure.result().execution=="Error" && failure.state()==FlowState::Fault,"Capture failure was not retained as error");
        InspectionController partial(flow,capture,top,[&](const cv::Mat& im,int role){
            if(role==RIGHT_CAMERA_ROLE) throw std::runtime_error("right inspection failed");
            return side(im,role);
        },[](const CycleResult&){return SendResult{true,""};},command);
        partial.onSignal({SignalKind::Stopped,"partial"},0);partial.tick(2500);
        check(partial.result().top.has_value() && partial.result().sides.size()==2
            && partial.result().sides[0].execution=="Completed" && partial.result().sides[1].execution=="Error"
            && partial.result().execution=="Error","Partial side results were lost");
        int validation_sends=0;size_t previous_commands=commands.size();
        InspectionController validation(flow,capture,top,side,[&](const CycleResult&){++validation_sends;return SendResult{false,"validated only",false,true};},command);
        validation.onSignal({SignalKind::Stopped,"validation"},0);validation.tick(2500);validation.tick(50000);
        check(validation.state()==FlowState::ValidatedOnly && validation_sends==1 && commands.size()==previous_commands,
              "Validation must not acknowledge DB saved, send DONE, or retry forever");
        int rejected_sends=0;
        InspectionController rejected(flow,capture,top,side,[&](const CycleResult&){++rejected_sends;return SendResult{false,"HTTP 409",false,false};},command);
        rejected.onSignal({SignalKind::Stopped,"rejected"},0);rejected.tick(2500);rejected.tick(50000);
        check(rejected.state()==FlowState::NeedsReview&&rejected_sends==1,"Permanent failure retried automatically");
        if(argc>=3) {
            YoloTopInspector model(fs::u8path(argv[1]));
            int count=0;
            for(const auto& entry:fs::directory_iterator(fs::u8path(argv[2]))) {
                if(entry.path().extension()!=".jpg")continue;
                TopCapture input;input.inspection_id="model_"+std::to_string(++count);
                input.image=load_image(entry.path()); // 테스터만 샘플을 파일에서 읽음. 추론 입력에는 경로를 전달하지 않음
                auto t=model.inspect(input);
                check(t.execution_status==TopExecutionStatus::Completed,"Real ONNX memory inference failed");
            }
            check(count>0,"No model samples");std::cout<<"Actual ONNX in-memory samples: "<<count<<'\n';
        }
        check(file_count()==files_before,"Inspection created files");
        std::cout<<"PASS: stop ACK, 2500ms delay, memory frames, order, aggregate, same-body retry, busy/duplicate suppression, camera skip, stop timeout, error, no result files\n";
        return 0;
    } catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
