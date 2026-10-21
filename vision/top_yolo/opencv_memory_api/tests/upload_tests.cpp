#include "../automatic/upload_service.h"
#include <fstream>
#include <iostream>
#include <stdexcept>
namespace fs=std::filesystem;
static void check(bool ok,const char* s){if(!ok)throw std::runtime_error(s);}
static CycleResult fixture(bool mcp) {
    CycleResult r;r.work_order_id=7;r.inspection_id=new_uuid();r.request_id=new_uuid();r.execution="Completed";
    TopInspectionResult t;t.inspection_id=r.inspection_id;t.execution_status=TopExecutionStatus::Completed;
    t.product_type=mcp?TopProductType::MCP3008:TopProductType::CameraModule;t.judgment=TopJudgment::Pass;
    t.model_version="test-model";t.criteria_version="test-criteria";t.inspected_at=inspection_time_iso();
    t.annotated_image=cv::Mat(480,640,CV_8UC3,cv::Scalar(10,20,30));r.top=t;
    if(mcp)for(int role:{1,2}) {
        SideResult s;s.role=role;s.execution="Completed";s.judgment=role==1?"DEFECT":"HOLD";
        s.inspected_at=inspection_time_iso();s.inspection.original=t.annotated_image.clone();s.inspection.marked_image=t.annotated_image.clone();
        if(role==1)s.inspection.pins.missing_pin_numbers={3,6};else s.reason="uncertain \"핀\"\ncontrast";
        r.sides.push_back(s);
    }
    return r;
}
int main(int argc,char* argv[]) {
    try {
        auto mcp=fixture(true),camera=fixture(false);
        auto a=build_submission(mcp),b=build_submission(camera);
        check(a.images.size()==3&&b.images.size()==1,"Wrong PNG channels");
        check(a.metadata.find("\"image_path\":null")!=std::string::npos,"Must emit JSON null");
        check(a.metadata.find("missing_pin_numbers")==std::string::npos,"Diagnostic fields leaked into DTO");
        check(b.metadata.find("NOT_REQUIRED")!=std::string::npos,"Missing NOT_REQUIRED sides");
        check(a.body.find("name=\"metadata\"; filename")==std::string::npos,"metadata must be text field");
        bool rejected=false;auto invalid=mcp;invalid.top->product_type=TopProductType::Unknown;
        try{build_submission(invalid);}catch(...){rejected=true;}check(rejected,"Unknown product submitted");
        rejected=false;invalid=mcp;invalid.sides[0].inspection.pins.missing_pin_numbers={9};
        try{build_submission(invalid);}catch(...){rejected=true;}check(rejected,"LEFT pin9 accepted");
        rejected=false;invalid=mcp;invalid.work_order_id=0;try{build_submission(invalid);}catch(...){rejected=true;}check(rejected,"Unset work order accepted");
        auto root=fs::current_path()/("upload_test_"+new_uuid());fs::path saved;
        {Outbox box(root);saved=box.store(a);check(box.load(saved).body==a.body,"Frozen body changed");}
        {Outbox box(root);check(box.list("pending").size()==1,"Restart recovery lost request");
            auto restored=box.load(saved);check(restored.body==a.body&&restored.request_id==a.request_id,"Restart changed IDs/bytes");
            saved=box.mark(saved,"validated");check(box.list("completed").empty(),"Validation treated as saved");}
        {Outbox box(root);std::ofstream out(saved/"request.bin",std::ios::binary|std::ios::app);out<<'x';out.close();
            rejected=false;try{box.load(saved);}catch(...){rejected=true;}check(rejected,"Corrupt spool accepted");}
        if(argc>1) {
            std::string base=argv[1];
            auto options=[&](const std::string& endpoint,bool validate=false){std::string url=base+endpoint;return HttpOptions{std::wstring(url.begin(),url.end()),L"",2000,true,validate};};
            for(const auto& endpoint:{"/saved","/already","/validated","/400","/409","/422","/413","/415","/503","/bad-id","/bad-code","/wrong-passage","/plain200"}) {
                HttpResultClient client(options(endpoint));auto reply=client.send(a);std::string path=endpoint;
                check(reply.saved==(path=="/saved"||path=="/already"),"Wrong saved response handling");
                if(reply.saved)check(reply.passage_id=="123"&&!reply.response_json.empty(),"Server passage ID lost");
                if(path=="/409")check(reply.response_code=="SUBMISSION_CONFLICT","Conflict code lost");
                if(path=="/422")check(reply.response_code=="WORK_ORDER_NOT_RUNNING","Work order error lost");
                check(reply.validated==(path=="/validated"),"Wrong validated-only handling");
                check(reply.retryable==(path=="/503"),"Wrong retryability");
            }
            check(!HttpResultClient(options("/saved",true)).send(a).saved,"Validate mode falsely accepted DB saved");
            check(HttpResultClient(options("/validated",true)).send(b).validated,"Camera multipart validation failed");
            auto serviceRoot=root/"service";
            {UploadService service(serviceRoot,options("/flaky"));check(service.submit(mcp).retryable,"503 should retain request");}
            {UploadService service(serviceRoot,options("/flaky"));check(service.replay().saved,"Restart retry failed");}
            {Outbox box(serviceRoot);check(box.list("completed").size()==1&&box.list("pending").empty(),"Saved request was not moved");
                check(fs::exists(box.list("completed")[0]/"server_receipt.json"),"Saved receipt missing");}
            {UploadService service(root/"blocked",options("/saved"));invalid=mcp;invalid.top->product_type=TopProductType::Unknown;
                auto result=service.submit(invalid);check(!result.saved&&!result.retryable,"Unknown result reached API");}
            for(const auto& endpoint:{"/already","/409","/422"}) {
                auto location=root/(std::string(endpoint).substr(1));
                {UploadService service(location,options(endpoint));auto reply=service.submit(mcp);
                    check(reply.saved==(std::string(endpoint)=="/already"),"Service response incorrect");}
                {Outbox box(location);auto entries=box.list(std::string(endpoint)=="/already"?"completed":"review");
                    check(entries.size()==1&&box.load(entries[0]).metadata==a.metadata,"Response changed original work/order data");
                    check(fs::exists(entries[0]/"server_receipt.json"),"Response receipt missing");}
            }
        }
        std::cout<<"PASS upload contract: UUID32, exact metadata, PNG fields, local eligibility, durable restore/hash, immutable multipart, ACK/error policy\n";
        return 0;
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
