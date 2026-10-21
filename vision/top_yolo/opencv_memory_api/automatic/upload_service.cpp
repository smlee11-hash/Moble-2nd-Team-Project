#include "upload_service.h"

UploadService::UploadService(std::filesystem::path root,HttpOptions options)
    :box_(std::move(root)),http_(options),validation_(options.validation_only){}
SendResult UploadService::deliver(const std::filesystem::path& path,const FrozenSubmission& request) {
    auto r=http_.send(request);
    if(r.saved) { box_.saveReceipt(path,r.response_json); box_.mark(path,"completed"); }
    else if(r.validated)box_.mark(path,"validated");
    else if(!r.retryable) {
        if(!r.response_json.empty())box_.saveReceipt(path,r.response_json);
        box_.mark(path,"review");
    }
    return r;
}
SendResult UploadService::submit(const CycleResult& cycle) {
    try {
        if(!frozen_ || frozen_->request_id!=cycle.request_id) {
            FrozenSubmission next;
            try { next=build_submission(cycle); }
            catch(const std::exception& e) {
                box_.localReview(cycle,e.what());
                return {false,std::string("Not eligible for final upload: ")+e.what(),false,false};
            }
            auto path=box_.store(next); // 반드시 전송 전에 durable outbox commit
            path_=path;frozen_=std::move(next);
        }
        return deliver(path_,*frozen_);
    }catch(const std::exception& e){return {false,std::string("Outbox error: ")+e.what(),false,false};}
}
SendResult UploadService::replay() {
    try {
        for(const auto& path:box_.list("pending")) {
            auto result=deliver(path,box_.load(path));
            if(!result.saved)return result;
        }
        // 저장 API가 실제로 배포된 뒤 mode=store로 명시적으로 바꾼 경우에만 검증분 재전송.
        for(const auto& path:box_.list("validated")) {
            if(validation_)return {false,"Validated requests retained; storage API not enabled",false,true};
            auto result=deliver(path,box_.load(path));if(!result.saved)return result;
        }
        if(!box_.list("review").empty())return {false,"Review queue requires operator action; not automatically resent",false,false};
        return {true,"Outbox clear",false,false};
    }catch(const std::exception& e){return {false,e.what(),false,false};}
}
