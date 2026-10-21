#include "pch.h"
#include "CVisionIntegration.h"
#include <filesystem>

namespace {
CString Wide(const std::string& text){
    const int n=MultiByteToWideChar(CP_UTF8,0,text.data(),static_cast<int>(text.size()),nullptr,0);
    CString value;auto p=value.GetBuffer(n);MultiByteToWideChar(CP_UTF8,0,text.data(),static_cast<int>(text.size()),p,n);value.ReleaseBuffer(n);return value;
}
std::wstring Ini(const std::filesystem::path& file,const wchar_t* key,const wchar_t* fallback=L""){
    wchar_t value[2048]{};GetPrivateProfileStringW(L"Integration",key,fallback,value,2048,file.c_str());return value;
}
integration::Request Request(const MegaRequestContext& c){return {c.connection,c.session,c.view,c.passage,c.request};}
bool SamePassage(const MegaRequestContext& a,const MegaRequestContext& b){
    return a.connection==b.connection&&a.session==b.session&&a.passage==b.passage;
}
bool SamePassage(const MegaRequestContext& a,const integration::Request& b){
    return a.connection==b.connection&&a.session==b.session&&a.passage==b.passage;
}
constexpr ULONGLONG ResultTimeoutMs=25000;
}
CVisionIntegration::CVisionIntegration(CDataManager& data,CSerialManager& serial,Clock clock)
    :m_data(data),m_serial(serial),m_clock(std::move(clock)){
    wchar_t file[2048]{};
    if(!GetEnvironmentVariableW(L"MOBLE_PIPELINE_CONFIG",file,2048))return;
    std::filesystem::path config=std::filesystem::absolute(file);
    if(Ini(config,L"Enabled",L"0")!=L"1")return;
    try{
        const auto root=std::filesystem::weakly_canonical(config.parent_path()/Ini(config,L"Root",L"../../.."));
        integration::Options options;options.model_config=root/Ini(config,L"ModelConfig",L"integration/pc/config/yolo.yml");
        options.work_order_id=_wtoi(Ini(config,L"WorkOrderId",L"0").c_str());
        options.live_cameras=Ini(config,L"Mode",L"files")==L"live";
        options.camera_mapping_confirmed=Ini(config,L"CamerasConfirmed",L"0")==L"1";
        options.top_device=_wtoi(Ini(config,L"TopDevice",L"-1").c_str());
        options.left_device=_wtoi(Ini(config,L"LeftDevice",L"-1").c_str());
        options.right_device=_wtoi(Ini(config,L"RightDevice",L"-1").c_str());
        const auto fixture=[&](const wchar_t* key){const auto s=Ini(config,key);return s.empty()?std::filesystem::path{}:root/s;};
        options.top_file=fixture(L"TopFile");options.left_file=fixture(L"LeftFile");options.right_file=fixture(L"RightFile");
        m_api=Ini(config,L"ApiEnabled",L"0")==L"1";
        m_validateOnly=Ini(config,L"ApiMode",L"validate")!=L"store";
        m_url=Ini(config,L"ApiUrl");
        m_outbox=root/Ini(config,L"Outbox",L"build/mfc-upload-outbox");
        if(m_data.pcInspectionOwner)throw std::runtime_error("Another PC inspection adapter already owns this UI");
        m_worker=std::make_unique<integration::AsyncWorker>(options);
        m_data.pcInspectionOwner=true;
        m_data.currentInspection={};
        m_data.currentInspection.phase=L"WAITING_REQUEST";
        m_data.currentInspection.stateText=L"PC 검사 연결 준비 · MCU 검사 요청 대기";
        m_data.Log(L"[통합 비전] 요청별 TOP/SIDE 검사 연결 준비 · COM 자동 연결/장비 구동 없음");
    }catch(const std::exception& e){m_data.Log(L"[통합 비전 설정 오류] "+Wide(e.what()));}
}
CVisionIntegration::~CVisionIntegration(){
    if(m_worker){Cancel();m_data.pcInspectionOwner=false;}
}
void CVisionIntegration::Cancel(){
    m_gate.cancel();m_activeContext={};m_deadlineTick=0;
    m_serial.ArmInspection({});if(m_worker)m_worker->cancel();
    if(m_data.liveVision)m_data.liveVisionStale=true;
    if(m_data.pcInspectionOwner){
        m_data.currentInspection={};m_data.currentInspection.stale=true;
        m_data.currentInspection.phase=L"CANCELLED";
        m_data.currentInspection.stateText=L"검사 요청 취소 · 정지/연결/회차 확인 필요";
    }
}
void CVisionIntegration::SetCurrent(const MegaRequestContext& context,
    std::shared_ptr<const ApiInspectionSnapshot> snapshot,const CString& phase,const CString& message){
    // One snapshot feeds the latest MFC UI; legacy fields are aliases for callers
    // of the original adapter, never an independently progressing result store.
    auto& current=m_data.currentInspection;
    current.hasContext=true;current.stale=false;current.context=context;
    current.phase=phase;current.stateText=message;current.inspection=snapshot;
    m_data.liveVision=std::move(snapshot);m_data.liveVisionStale=false;
    m_data.liveVisionSequence=++m_sequence;
}
void CVisionIntegration::Pending(const MegaRequestContext& context){
    auto snapshot=std::make_shared<ApiInspectionSnapshot>();
    const auto& previous=m_data.currentInspection;
    if(context.view=="SIDE_LEFT_RIGHT"&&previous.hasContext&&previous.inspection&&SamePassage(previous.context,context))
        *snapshot=*previous.inspection;
    snapshot->dataSource=L"LOCAL_INSPECTION";
    if(snapshot->inspectionId.IsEmpty())snapshot->inspectionId=Wide(context.session+"_"+std::to_string(context.passage));
    snapshot->executionStatus=L"PENDING";snapshot->finalJudgment.Empty();
    if(context.view=="SIDE_LEFT_RIGHT")for(size_t i=1;i<3;++i){
        snapshot->cameras[i]=ApiCameraResult();snapshot->cameras[i].role=i==1?L"LEFT":L"RIGHT";
    }
    SetCurrent(context,snapshot,L"RUNNING",L"PC 현재 회차 검사 중 · 결과 대기");
    m_data.liveStorageText=L"검사 처리 중 · DB 저장 미시도";
}
void CVisionIntegration::Publish(const integration::Reply& result){
    auto snapshot=std::make_shared<ApiInspectionSnapshot>();
    const auto& previous=m_data.currentInspection;
    if(!result.completed&&result.context.view=="SIDE_LEFT_RIGHT"&&previous.hasContext&&previous.inspection&&
        SamePassage(previous.context,result.context))*snapshot=*previous.inspection;
    snapshot->dataSource=L"LOCAL_INSPECTION";
    if(!result.inspection_id.empty())snapshot->inspectionId=Wide(result.inspection_id);
    if(snapshot->inspectionId.IsEmpty())snapshot->inspectionId=Wide(result.context.session+"_"+std::to_string(result.context.passage));
    if(!result.product.empty())snapshot->componentType=Wide(result.product);
    snapshot->executionStatus=result.completed?L"PENDING":L"FAULT";snapshot->finalJudgment.Empty();
    if(result.completed&&result.product=="CAMERA_MODULE"){
        snapshot->executionStatus=L"COMPLETED";snapshot->finalJudgment=Wide(result.top);
    }else if(result.completed&&result.product=="UNKNOWN"&&result.top=="HOLD"){
        snapshot->executionStatus=L"COMPLETED";snapshot->finalJudgment=L"HOLD";
    }else if(result.completed&&!result.left.empty()&&!result.right.empty()){
        const bool hold=result.top=="HOLD"||result.left=="HOLD"||result.right=="HOLD";
        const bool defect=result.top=="DEFECT"||result.left=="DEFECT"||result.right=="DEFECT";
        if(!(hold&&defect)){
            snapshot->executionStatus=L"COMPLETED";
            snapshot->finalJudgment=hold?L"HOLD":defect?L"DEFECT":L"PASS";
        } // Mixed quality routing remains an explicit MCU/team policy decision.
    }
    const std::string states[]={result.top,result.left,result.right};
    const std::vector<unsigned char>* images[]={&result.top_png,&result.left_png,&result.right_png};
    for(size_t i=0;i<3;++i){
        if(!result.completed&&result.context.view=="SIDE_LEFT_RIGHT"&&i==0)continue;
        auto& c=snapshot->cameras[i];c=ApiCameraResult();c.role=i==0?L"TOP":i==1?L"LEFT":L"RIGHT";
        c.status=states[i].empty()?L"PENDING":Wide(states[i]);
        if(result.completed&&result.product=="CAMERA_MODULE"&&i)c.status=L"NOT_REQUIRED";
        if(!result.completed)c.status=L"ERROR";
        if(!images[i]->empty()){
            c.imageBytes=std::make_shared<const std::vector<BYTE>>(*images[i]);c.imageState=L"READY";
        }else c.imageState=c.status==L"NOT_REQUIRED"?L"NOT_REQUIRED":c.status==L"ERROR"?L"ERROR":L"NONE";
        if(c.status==L"ERROR")c.reason=Wide(result.error);
        else if(c.status==L"HOLD")c.reason=L"검사 근거 불충분 · 품질 보류";
    }
    snapshot->cameras[1].missingPins=result.left_pins;snapshot->cameras[2].missingPins=result.right_pins;
    if(result.top=="DEFECT")snapshot->cameras[0].defectCodes={result.product=="MCP3008"?L"MCP_LABEL_MISSING":L"CAM_LENS_MISSING"};
    for(size_t i=1;i<3;++i)if(snapshot->cameras[i].status==L"DEFECT")snapshot->cameras[i].defectCodes={L"MCP_PIN_MISSING"};
    const CString message=!result.completed?L"검사 실행 오류 · 정지/처리 결과는 MCU 보고 확인":
        snapshot->executionStatus==L"PENDING"?L"현재 요청 검사 완료 · 필수 검사/최종 처분 대기":
        L"현재 회차 검사 결과 수신 · 결과 송신 대기열 등록 / MCU 접수 별도";
    SetCurrent({result.context.connection,result.context.session,result.context.view,result.context.passage,result.context.request,true},
        snapshot,result.completed?L"COMPLETED":L"ERROR",message);
    m_data.liveStorageText=!result.completed?L"검사 실행 오류 · DB 저장 미시도":
        result.storage_note.empty()?L"전송 준비 · 저장 응답 전":Wide(result.storage_note);
    if(result.storage_note.find("Required MCP SIDE")==0)m_data.liveStorageText=L"MCP 측면 검사 대기 · DB 저장 미시도";
    if(result.product=="UNKNOWN")m_data.liveStorageText=L"품종 미확정 · DB 저장 미시도";
    if(result.storage_note.find("work_order_id")==0)m_data.liveStorageText=L"작업 번호 미설정 · DB 저장 미시도";
    if(result.upload&&!m_api)m_data.liveStorageText=L"API 전송 비활성 · DB 저장 미시도";
}
void CVisionIntegration::Pump(){
    if(!m_worker)return;
    const auto now=m_clock?m_clock():GetTickCount64();const auto& machine=m_data.machine;
    const bool invalid=!machine.connected||!machine.fresh||machine.stopRequested||machine.reportedMcuState==L"FAULT"||machine.state==L"FAULT"||machine.faultCode!=0;
    if(invalid||m_lastConnection!=machine.serialGeneration){
        if(!m_cancelled||m_lastConnection!=machine.serialGeneration)Cancel();
        m_cancelled=true;m_lastConnection=machine.serialGeneration;
        if(invalid)return;
    }
    m_cancelled=false;
    const auto context=machine.requestContext;
    if(m_data.currentInspection.hasContext&&
        (m_data.currentInspection.context.session!=std::string(CStringA(machine.mcuSession))||
         m_data.currentInspection.context.passage!=machine.mcuPassage))Cancel();
    if(m_gate.pending()&&(!context.valid||!(Request(m_activeContext)==Request(context))))Cancel();
    if(m_gate.pending()&&m_deadlineTick&&now>=m_deadlineTick){
        m_gate.cancel();m_worker->cancel();m_deadlineTick=0;
        integration::Reply expired;expired.context=Request(context);expired.error="PC inspection response timeout";
        expired.command="INSPECT_ERROR "+context.session+" "+std::to_string(context.passage)+" "+std::to_string(context.request);
        if(m_serial.SendInspectionResult(context,expired.command))Publish(expired);
        m_data.Log(L"[통합 비전 기한 초과] 늦은 결과 폐기 · 자동 재검사 없음");
    }
    for(auto& result:m_worker->drain()){
        if(!context.valid||!(Request(context)==result.context)||!m_gate.accept(result.context,now)){
            m_data.Log(L"[통합 비전 폐기] 정지/만료/회차 변경 후 결과");continue;
        }
        if(!m_serial.SendInspectionResult(context,result.command)){
            m_data.Log(L"[통합 비전 송신 거부] STOP/회차/연결 확인 필요");continue;
        }
        Publish(result);m_data.Log(L"[통합 비전 결과 대기열] "+Wide(result.command)+L" · MCU 접수/물리 완료는 별도");
        if(result.upload&&m_api){
            if(m_uploadQueue.size()<2)m_uploadQueue.push_back(result.upload);
            else m_data.liveStorageText=L"전송 대기열 초과 · 저장 미확인";
        }
    }
    if(context.valid&&m_gate.begin(Request(context),now,ResultTimeoutMs)){
        m_activeContext=context;m_deadlineTick=now+ResultTimeoutMs;
        m_serial.ArmInspection(context);
        if(!m_worker->submit(Request(context))){
            m_gate.cancel();m_deadlineTick=0;
            integration::Reply busy;busy.context=Request(context);busy.error="Previous camera operation still active";
            busy.command="INSPECT_ERROR "+context.session+" "+std::to_string(context.passage)+" "+std::to_string(context.request);
            if(m_serial.SendInspectionResult(context,busy.command))Publish(busy);
            m_data.Log(L"[통합 비전] 이전 촬영 작업 미종료 · 현재 회차 실행 오류 보고 · 자동 재실행 없음");
        }
        else{
            m_data.Log(L"[통합 비전 요청] "+Wide(context.view));
            Pending(context);
        }
    }
    if(m_upload.valid()&&m_upload.wait_for(std::chrono::milliseconds(0))==std::future_status::ready){
        const auto receipt=m_upload.get();
        const CString text=receipt.saved?L"DB 저장 응답 · 회차 "+Wide(receipt.passage_id):
            receipt.validated?CString(L"검증 전용 완료 · DB 미저장"):L"전송 미완료 · outbox 보존: "+Wide(receipt.reason);
        if(m_data.liveVision&&m_data.liveVision->inspectionId==Wide(m_uploadInspectionId))m_data.liveStorageText=text;
        m_data.Log(L"[통합 저장] "+Wide(m_uploadInspectionId)+L" · "+text);
    }
    if(!m_upload.valid()&&!m_uploadQueue.empty()){
        const auto upload=m_uploadQueue.front();m_uploadQueue.pop_front();
        m_uploadInspectionId=upload->inspection_id;
        const auto path=m_outbox;const auto url=m_url;const bool validate=m_validateOnly;
        m_upload=std::async(std::launch::async,[upload,path,url,validate]{return integration::persist_upload(*upload,path,url,validate);});
    }
}
