#include "inspection_controller.h"
#include "submission.h"
#include <stdexcept>
#include <utility>

static bool valid_id(const std::string& id) {
    return !id.empty() && id.size() <= 64 && id.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-") == std::string::npos;
}
InspectionController::InspectionController(FlowOptions o, FrameSource f, TopInspector t, SideInspector s, ApiSender a, BoardCommand c, WorkOrderProvider w)
    : options_(std::move(o)), frame_(std::move(f)), top_(std::move(t)), side_(std::move(s)), send_(std::move(a)), command_(std::move(c)), work_order_(std::move(w)) {
    if (!valid_id(options_.station_id) || options_.settle_ms < 2000 || options_.settle_ms > 3000
        || options_.stop_timeout_ms < 100 || options_.retry_ms < 100 || !frame_ || !top_ || !side_ || !send_ || !command_)
        throw std::runtime_error("Invalid controller options");
}
void InspectionController::onSignal(const Signal& signal, long long now) {
    if (!valid_id(signal.event_id)) return;
    if (state_ == FlowState::AwaitClear) {
        if (signal.kind == SignalKind::Clear && signal.event_id == result_.event_id) state_ = FlowState::Idle;
        return;
    }
    if (state_ == FlowState::AwaitStop && signal.kind == SignalKind::Stopped && signal.event_id == result_.event_id) {
        deadline_ = now + options_.settle_ms; state_ = FlowState::Settling; return;
    }
    if (state_ != FlowState::Idle || signal.kind == SignalKind::Clear || seen_.count(signal.event_id)) return;
    if (seen_.size() >= 100000) { state_ = FlowState::Fault; return; }
    seen_.insert(signal.event_id);
    result_ = CycleResult{};
    try {
        result_.work_order_id = work_order_ ? work_order_() : options_.work_order_id;
        if (result_.work_order_id <= 0) throw std::runtime_error("Server work_order_id required; capture blocked");
    } catch (const std::exception& e) {
        // Still request a stop for a detected product; never start capture with an invalid job.
        delivery_error_ = e.what();
        if(signal.kind == SignalKind::Detected) {
            try { command_("STOP " + signal.event_id); }
            catch(const std::exception& stop) { delivery_error_ += std::string("; STOP failed: ")+stop.what(); }
        }
        state_ = FlowState::NeedsReview; return;
    }
    result_.station_id = options_.station_id; result_.event_id = signal.event_id;
    result_.inspection_id = new_uuid(); retries_ = 0;
    result_.started_at = inspection_time_iso(); json_.clear(); delivery_error_.clear(); next_send_ = 0;
    if (signal.kind == SignalKind::Stopped) {
        deadline_ = now + options_.settle_ms; state_ = FlowState::Settling;
    } else {
        state_ = FlowState::AwaitStop; deadline_ = now + options_.stop_timeout_ms;
        try { command_("STOP " + signal.event_id); }
        catch (const std::exception& e) { finishError(e.what()); }
    }
}
void InspectionController::freezePayload() {
    result_.finished_at = inspection_time_iso();
    if(result_.request_id.empty())result_.request_id = new_uuid();
    json_ = make_payload(result_); // 이후 ACK까지 같은 바이트와 같은 검사 ID 유지
    state_ = FlowState::PendingApi;
}
void InspectionController::finishError(const std::string& error) {
    result_.execution = "Error"; result_.judgment = "NOT_EVALUATED"; result_.reason = error;
    freezePayload();
}
void InspectionController::inspect() {
    state_ = FlowState::Inspecting;
    try {
        TopCapture capture;
        capture.inspection_id = result_.inspection_id;
        capture.captured_at = inspection_time_iso();
        capture.image = frame_(0).clone(); // 파일/경로 없음. 프레임 소유권 확보
        if (capture.image.empty() || capture.image.type() != CV_8UC3) throw std::runtime_error("TOP capture failed");
        result_.top = top_(capture);
        const auto& t = *result_.top;
        if (t.inspection_id != result_.inspection_id) throw std::runtime_error("TOP result ID mismatch");
        if (t.execution_status != TopExecutionStatus::Completed) throw std::runtime_error("TOP inference error: " + t.reason);
        if (!t.judgment) throw std::runtime_error("TOP judgment missing");
        if(t.annotated_image.empty() || t.annotated_image.type()!=CV_8UC3 || t.annotated_image.size()!=capture.image.size())
            throw std::runtime_error("TOP annotation must preserve original frame dimensions");
        bool hold = t.judgment == TopJudgment::Hold, defect = t.judgment == TopJudgment::Defect;
        if (t.product_type == TopProductType::MCP3008) {
            result_.side_policy = "MCP_PIN_INSPECTION";
            for (int role : {LEFT_CAMERA_ROLE, RIGHT_CAMERA_ROLE}) {
                SideResult s; s.role = role;
                try {
                    cv::Mat image = frame_(role).clone();
                    if (image.empty() || image.type() != CV_8UC3) throw std::runtime_error("Side capture failed");
                    s.inspection = side_(image, role);
                    s.inspected_at = inspection_time_iso();
                    s.execution = "Completed";
                    const auto& p = s.inspection.pins;
                    if (!p.valid || p.numbering_ambiguous || s.inspection.location.numbering_ambiguous) { s.judgment = "HOLD"; hold = true; }
                    else if (!p.missing_positions.empty()) { s.judgment = "DEFECT"; defect = true; }
                    else s.judgment = "PASS";
                    s.reason = p.message;
                    if(s.judgment=="HOLD" && s.reason.empty())s.reason=s.inspection.status.empty()?"Side inspection uncertain":s.inspection.status;
                } catch (const std::exception& e) {
                    s.execution = "Error"; s.reason = e.what(); result_.sides.push_back(std::move(s)); throw;
                }
                result_.sides.push_back(std::move(s));
            }
        } else {
            result_.side_policy = t.product_type == TopProductType::CameraModule ? "NOT_REQUIRED_CAMERA_MODULE" : "SKIPPED_UNKNOWN_PRODUCT";
            if (t.product_type == TopProductType::Unknown) hold = true;
        }
        result_.execution = "Completed"; result_.judgment = hold ? "HOLD" : defect ? "DEFECT" : "PASS";
        if (hold) result_.reason = "At least one required inspection is uncertain; see top/sides reasons";
        freezePayload();
    } catch (const std::exception& e) { finishError(e.what()); }
}
void InspectionController::tick(long long now) {
    if (state_ == FlowState::AwaitStop && now >= deadline_) finishError("STOPPED acknowledgement timeout; no image captured");
    if (state_ == FlowState::Settling && now >= deadline_) inspect();
    if (state_ != FlowState::PendingApi || now < next_send_) return;
    SendResult sent;
    try { sent = send_(result_); }
    catch (const std::exception& e) { sent.reason = e.what(); }
    if (!sent.saved) {
        delivery_error_ = sent.reason;
        if(sent.validated) { state_=FlowState::ValidatedOnly; return; }
        if(!sent.retryable) { state_=FlowState::NeedsReview; return; }
        static const int delays[]={2000,5000,10000,30000};
        next_send_=now+delays[retries_ < 3 ? retries_++ : 3]; return;
    }
    result_.passage_id = sent.passage_id;
    delivery_error_.clear();
    if (result_.execution == "Error") { state_ = FlowState::Fault; return; }
    state_ = FlowState::AwaitClear;
    try { command_("DONE " + result_.event_id); }
    catch (const std::exception& e) { delivery_error_ = e.what(); state_ = FlowState::Fault; }
}
