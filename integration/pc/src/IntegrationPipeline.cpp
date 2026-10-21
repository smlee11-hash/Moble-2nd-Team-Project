#define NOMINMAX
#include "IntegrationPipeline.h"
#include "automatic/yolo_top_inspector.h"
#include "automatic/camera_frames.h"
#include "automatic/submission.h"
#include "automatic/http_result_client.h"
#include "automatic/outbox.h"
#include <opencv2/imgcodecs.hpp>
#include <algorithm>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <fstream>
#include <mutex>
#include <stdexcept>
#include <thread>

namespace integration {
bool Request::operator==(const Request& x) const {
    return connection==x.connection && session==x.session && passage==x.passage && request==x.request && view==x.view;
}
static bool valid(const Request& r) {
    return r.connection && r.passage && r.request && !r.session.empty() && r.session.size()<=31 &&
        r.session.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")==std::string::npos &&
        (r.view=="TOP" || r.view=="SIDE_LEFT_RIGHT");
}
bool RequestGate::begin(const Request& r,std::uint64_t now,std::uint64_t timeout) {
    if(!valid(r)||pending_||!timeout||timeout>120000||seen_.size()>=100000||
        std::find(seen_.begin(),seen_.end(),r)!=seen_.end())return false;
    current_=r;seen_.push_back(r);deadline_=now+timeout;pending_=true;return true;
}
bool RequestGate::accept(const Request& r,std::uint64_t now) {
    if(!pending_||!(current_==r))return false;
    pending_=false;return now<deadline_;
}
void RequestGate::cancel(){pending_=false;}
static std::string judgment(TopJudgment j){return j==TopJudgment::Pass?"PASS":j==TopJudgment::Defect?"DEFECT":"HOLD";}
static void png(const cv::Mat& image,std::vector<unsigned char>& out){
    if(!image.empty()&&!cv::imencode(".png",image,out))throw std::runtime_error("Display PNG encoding failed");
}
struct Engine::Impl {
    Options options;
    YoloTopInspector yolo;
    std::unique_ptr<CameraFrames> cameras;
    CycleResult cycle;
    Request top_context;
    explicit Impl(Options o):options(std::move(o)),yolo(options.model_config) {
        if(options.live_cameras){
            if(!options.camera_mapping_confirmed || options.top_device<0 || options.left_device<0 || options.right_device<0)
                throw std::runtime_error("Confirm TOP/LEFT/RIGHT device mapping before live capture");
            CameraSettings settings;settings.top_device=options.top_device;
            settings.left_device=options.left_device;settings.right_device=options.right_device;
            cameras=std::make_unique<CameraFrames>(settings);
        }
    }
    cv::Mat frame(int role) {
        if(cameras)return cameras->fresh(role);
        const auto& p=role==0?options.top_file:role==1?options.left_file:options.right_file;
        if(p.empty())throw std::runtime_error("No fixture file configured for requested camera role");
        std::ifstream in(p,std::ios::binary);
        std::vector<unsigned char> b((std::istreambuf_iterator<char>(in)),{});
        cv::Mat image=cv::imdecode(b,cv::IMREAD_COLOR);
        if(image.empty())throw std::runtime_error("Capture/file decode failed for role "+std::to_string(role));
        return image;
    }
    SideResult side(int role) {
        SideResult s;s.role=role;
        // Original v3 pin inspection. No threshold, search or numbering changes.
        s.inspection=inspect_live_frame(frame(role),role,"",DEFAULT_CONTRAST);
        s.execution="Completed";s.inspected_at=inspection_time_iso();
        const auto& pins=s.inspection.pins;
        s.judgment=(!pins.valid||pins.numbering_ambiguous||s.inspection.location.numbering_ambiguous)?"HOLD":
            pins.missing_positions.empty()?"PASS":"DEFECT";
        s.reason=pins.message;
        if(s.judgment=="HOLD"&&s.reason.empty())s.reason="Pin evidence insufficient or numbering ambiguous";
        return s;
    }
};
Engine::Engine(Options options):impl_(std::make_unique<Impl>(std::move(options))){}
Engine::~Engine()=default;
void Engine::reset(){impl_->cycle={};impl_->top_context={};}
Reply Engine::inspect(const Request& r) {
    Reply out;out.context=r;
    if(!valid(r)){out.error="Invalid MCU inspection context";return out;}
    const auto prefix=r.session+" "+std::to_string(r.passage)+" "+std::to_string(r.request);
    try {
        auto& state=*impl_;
        if(r.view=="TOP") {
            reset();state.top_context=r;
            state.cycle.inspection_id=new_uuid();state.cycle.work_order_id=state.options.work_order_id;
            state.cycle.station_id="mfc-mega";state.cycle.event_id=r.session+"_"+std::to_string(r.passage);
            state.cycle.started_at=inspection_time_iso();
            TopCapture capture;capture.inspection_id=state.cycle.inspection_id;
            capture.image=state.frame(0);capture.captured_at=inspection_time_iso();
            // Reuse memory-frame YOLO directly; do not call the standalone
            // runner's STOP/event/DONE protocol or its immediate SIDE sequence.
            state.cycle.top=state.yolo.inspect(capture);
            const auto& t=*state.cycle.top;
            if(t.execution_status!=TopExecutionStatus::Completed||!t.judgment)
                throw std::runtime_error(t.reason.empty()?"TOP inference failed":t.reason);
            out.top=judgment(*t.judgment);
            out.product=t.product_type==TopProductType::MCP3008?"MCP3008":
                t.product_type==TopProductType::CameraModule?"CAMERA_MODULE":"UNKNOWN";
            out.command="TOP_RESULT "+prefix+" "+out.product+" "+out.top;
        } else {
            const auto& c=state.top_context;
            if(c.connection!=r.connection||c.session!=r.session||c.passage!=r.passage||r.request<=c.request||
                !state.cycle.top||state.cycle.top->product_type!=TopProductType::MCP3008||!state.cycle.sides.empty())
                throw std::runtime_error("SIDE request has no matching MCP TOP context");
            state.cycle.sides.push_back(state.side(LEFT_CAMERA_ROLE));
            state.cycle.sides.push_back(state.side(RIGHT_CAMERA_ROLE));
            out.product="MCP3008";out.top=judgment(*state.cycle.top->judgment);
            out.left=state.cycle.sides[0].judgment;out.right=state.cycle.sides[1].judgment;
            out.command="SIDE_RESULT "+prefix+" "+out.left+" "+out.right;
        }
        out.inspection_id=state.cycle.inspection_id;
        png(state.cycle.top->annotated_image,out.top_png);
        if(!state.cycle.sides.empty()){
            png(state.cycle.sides[0].inspection.marked_image,out.left_png);
            png(state.cycle.sides[1].inspection.marked_image,out.right_png);
            out.left_pins=state.cycle.sides[0].inspection.pins.missing_pin_numbers;
            out.right_pins=state.cycle.sides[1].inspection.pins.missing_pin_numbers;
        }
        out.completed=true;
        bool final_ready=state.cycle.top->product_type==TopProductType::CameraModule||state.cycle.sides.size()==2;
        if(final_ready){
            state.cycle.execution="Completed";state.cycle.finished_at=inspection_time_iso();
            state.cycle.request_id=new_uuid();
            // Original uploader checks required views, IDs, PNG and work order.
            // An unset job blocks storage, not the stage result sent to the MCU.
            try {
                auto frozen=build_submission(state.cycle);
                auto upload=std::make_shared<Upload>();
                upload->inspection_id=frozen.inspection_id;upload->request_id=frozen.request_id;
                upload->metadata=std::move(frozen.metadata);upload->body=std::move(frozen.body);
                upload->boundary=std::move(frozen.boundary);upload->images=std::move(frozen.images);
                out.upload=std::move(upload);
            }catch(const std::exception& e){out.storage_note=e.what();}
        }else out.storage_note="Required MCP SIDE information not yet received; no API submission";
    }catch(const std::exception& e){
        out.completed=false;out.error=e.what();out.upload.reset();
        out.command="INSPECT_ERROR "+prefix;
    }
    return out;
}
UploadReceipt send_upload(const Upload& r,const std::wstring& url,bool validate_only){
    HttpOptions options;options.url=url;options.allow_http=true;options.validation_only=validate_only;options.timeout_ms=3000;
    FrozenSubmission f;f.inspection_id=r.inspection_id;f.request_id=r.request_id;f.metadata=r.metadata;f.boundary=r.boundary;f.body=r.body;
    auto result=HttpResultClient(options).send(f);
    return {result.saved,result.validated,result.retryable,result.reason,result.passage_id};
}
UploadReceipt persist_upload(const Upload& r,const std::filesystem::path& path,const std::wstring& url,bool validate_only){
    try{
        FrozenSubmission f;f.inspection_id=r.inspection_id;f.request_id=r.request_id;f.metadata=r.metadata;
        f.boundary=r.boundary;f.body=r.body;f.images=r.images;
        Outbox box(path);auto entry=box.store(f);
        HttpOptions options;options.url=url;options.allow_http=true;options.validation_only=validate_only;options.timeout_ms=3000;
        auto result=HttpResultClient(options).send(f);
        if(result.saved){box.saveReceipt(entry,result.response_json);box.mark(entry,"completed");}
        else if(result.validated)box.mark(entry,"validated");
        else if(!result.retryable){if(!result.response_json.empty())box.saveReceipt(entry,result.response_json);box.mark(entry,"review");}
        return {result.saved,result.validated,result.retryable,result.reason,result.passage_id};
    }catch(const std::exception& e){return {false,false,false,e.what(),{}};}
}

struct AsyncWorker::Impl {
    Options options;std::thread thread;
    std::mutex mutex;std::condition_variable changed;
    std::deque<Request> jobs;std::deque<Reply> replies;
    std::atomic<std::uint64_t> epoch{1};bool quit=false,busy=false;
    explicit Impl(Options o):options(std::move(o)){
        thread=std::thread([this]{run();});
    }
    void run(){
        std::unique_ptr<Engine> engine;std::string init_error;
        try{engine=std::make_unique<Engine>(options);}catch(const std::exception& e){init_error=e.what();}
        std::uint64_t previous_epoch=0;
        for(;;){
            Request job;std::uint64_t token;
            {std::unique_lock<std::mutex> lock(mutex);changed.wait(lock,[&]{return quit||!jobs.empty();});
                if(quit)return;job=jobs.front();jobs.pop_front();busy=true;token=epoch.load();}
            if(engine&&previous_epoch!=token)engine->reset();previous_epoch=token;
            Reply result;
            if(engine)result=engine->inspect(job);
            else{result.context=job;result.error=init_error;result.command="INSPECT_ERROR "+job.session+" "+std::to_string(job.passage)+" "+std::to_string(job.request);}
            {std::lock_guard<std::mutex> lock(mutex);busy=false;
                if(!quit&&token==epoch&&replies.size()<2)replies.push_back(std::move(result));}
        }
    }
    ~Impl(){ {std::lock_guard<std::mutex> lock(mutex);quit=true;++epoch;jobs.clear();}changed.notify_all();if(thread.joinable())thread.join(); }
};
AsyncWorker::AsyncWorker(Options o):impl_(std::make_unique<Impl>(std::move(o))){}
AsyncWorker::~AsyncWorker()=default;
bool AsyncWorker::submit(const Request& r){
    auto& p=*impl_;std::lock_guard<std::mutex> lock(p.mutex);
    if(!valid(r)||p.quit||p.busy||!p.jobs.empty())return false;p.jobs.push_back(r);p.changed.notify_one();return true;
}
void AsyncWorker::cancel(){auto& p=*impl_;std::lock_guard<std::mutex> lock(p.mutex);++p.epoch;p.jobs.clear();p.replies.clear();}
std::vector<Reply> AsyncWorker::drain(){auto& p=*impl_;std::lock_guard<std::mutex> lock(p.mutex);std::vector<Reply> out;
    while(!p.replies.empty()){out.push_back(std::move(p.replies.front()));p.replies.pop_front();}return out;}
}
