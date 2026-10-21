#define wmain Int01OriginalChecks
#include "../../../tests/integration/mfc_mega_serial_check.cpp"
#undef wmain
#include "Core/CVisionIntegration.h"
#include "Communication/CInspectionReader.h"
#include <filesystem>
#include <fstream>

static void ResultTransportChecks(){
    auto ptr=std::make_unique<MemoryChannel>();auto* memory=ptr.get();memory->gateRead=true;
    CSerialManager serial(std::move(ptr));Check(serial.Connect(L"MEMORY",115200),"result memory connect");
    Wait([&]{std::lock_guard<std::mutex> l(memory->mutex);return memory->atGate;},"result writer gate");
    MegaRequestContext c{serial.Generation(),"PC_FIXTURE","TOP",1,1,true};
    serial.ArmInspection(c);
    auto wrong=c;wrong.request=2;
    Check(!serial.SendInspectionResult(wrong,"TOP_RESULT PC_FIXTURE 1 2 CAMERA_MODULE PASS"),"stale context not rejected");
    Check(!serial.SendInspectionResult(c,"TOP_RESULT PC_FIXTURE 1 1 CAMERA_MODULE PASS\nSTART"),"injected line not rejected");
    Check(serial.SendInspectionResult(c,"TOP_RESULT PC_FIXTURE 1 1 CAMERA_MODULE PASS"),"typed result rejected");
    Check(!serial.SendInspectionResult(c,"TOP_RESULT PC_FIXTURE 1 1 CAMERA_MODULE PASS"),"queued duplicate accepted");
    Check(serial.SendPriorityStop(),"STOP failed during pending result");
    serial.ArmInspection(c);
    Check(!serial.SendInspectionResult(c,"TOP_RESULT PC_FIXTURE 1 1 CAMERA_MODULE PASS"),"STOP latch rearmed by old request");
    {std::lock_guard<std::mutex> l(memory->mutex);memory->gateRead=false;memory->gate.notify_all();}
    Wait([&]{return memory->Writes()>0;},"STOP after parked read");
    Check(memory->Writes()==1&&memory->Last()=="!\n","result survived priority STOP");serial.Disconnect();
}
static void PipelineChecks(const std::filesystem::path& root,const std::wstring& api=L""){
    if(!api.empty())Check(api.find(L"http://127.0.0.1:")==0,"MFC storage fixture must use isolated loopback API");
    std::string api_ascii;for(wchar_t c:api){if(c>127)throw std::runtime_error("ASCII loopback URL required");api_ascii.push_back(static_cast<char>(c));}
    const auto ini=root/"build/pc-fixtures/mfc-test.ini";
    {std::ofstream file(ini);file<<"[Integration]\nEnabled=1\nRoot="<<root.generic_string()
      <<"\nMode=files\nModelConfig=integration/pc/config/yolo.yml\nWorkOrderId="<<(api.empty()?0:1)
      <<"\nApiEnabled="<<(api.empty()?0:1)<<"\nApiMode=store\nApiUrl="<<api_ascii
      <<"\nOutbox=build/mfc-test-outbox"
      <<"\nTopFile=vision/top_yolo/dataset/images/val/mcp3008_normal_1792388239113560.jpg"
      <<"\nLeftFile=build/pc-fixtures/left.png\nRightFile=build/pc-fixtures/right.png\n";}
    SetEnvironmentVariableW(L"MOBLE_PIPELINE_CONFIG",ini.c_str());
    CDataManager data;auto ptr=std::make_unique<MemoryChannel>();auto* memory=ptr.get();
    CSerialManager serial(std::move(ptr));Check(serial.Connect(L"MEMORY",115200),"pipeline memory connect");
    data.SetSerialLink(true,serial.Generation());
    Apply(data,"STATUS STATE=WAIT_TOP_RESULT MODE=BENCH SESSION=PC_FIXTURE PASSAGE=1 REQUEST=1",GetTickCount64());
    Apply(data,"INSPECT SESSION=PC_FIXTURE PASSAGE=1 REQUEST=1 VIEW=TOP PRODUCT=UNKNOWN",GetTickCount64());
    CVisionIntegration pipeline(data,serial);
    Wait([&]{pipeline.Pump();return memory->Last()=="TOP_RESULT PC_FIXTURE 1 1 MCP3008 PASS\n";},"MFC -> actual TOP -> typed result");
    Check(data.liveVision&&data.liveVision->dataSource==L"LOCAL_INSPECTION","local result not separated from DB query");
    Check(data.liveVision->cameras[1].status==L"PENDING"&&data.liveVision->finalJudgment.IsEmpty()&&data.liveVision->executionStatus==L"PENDING","MFC TOP incorrectly completed MCP");
    Check(data.liveVision->cameras[0].imageBytes&&!data.liveVision->cameras[0].imageBytes->empty(),"MFC immutable TOP PNG missing");
    Check(!data.apiInspection,"local vision overwrote API snapshot");
    Apply(data,"STATUS STATE=WAIT_SIDE_RESULT MODE=BENCH SESSION=PC_FIXTURE PASSAGE=1 REQUEST=2",GetTickCount64());
    Apply(data,"INSPECT SESSION=PC_FIXTURE PASSAGE=1 REQUEST=2 VIEW=SIDE_LEFT_RIGHT PRODUCT=MCP3008",GetTickCount64());
    Wait([&]{pipeline.Pump();return memory->Last()=="SIDE_RESULT PC_FIXTURE 1 2 HOLD HOLD\n";},"MFC -> original SIDE -> typed result");
    Check(data.liveVision->cameras[1].imageBytes&&data.liveVision->cameras[2].imageBytes,"MFC SIDE PNG missing");
    Check(data.liveVision->finalJudgment==L"HOLD","uncertain SIDE evidence not shown as HOLD");
    if(!api.empty()){
        Wait([&]{pipeline.Pump();return data.liveStorageText.Find(L"DB 저장 응답")>=0;},"MFC background original API storage");
        const auto offset=data.liveStorageText.Find(L"회차 ");
        Check(offset>=0,"MFC storage receipt missing DB passage id");
        std::ofstream receipt(root/"build/pc-fixtures/mfc-receipt.txt");
        receipt<<CStringA(data.liveStorageText.Mid(offset+3)).GetString()<<"\n";
        const CString passage=data.liveStorageText.Mid(offset+3);
        CInspectionReader reader;
        const auto base=api.substr(0,api.find(L"/api/v1/"));
        reader.Start(base.c_str()); // Preview test only: latest-only API in MFC 417589f.
        std::shared_ptr<const ApiInspectionSnapshot> loaded;
        Wait([&]{ApiReadEvent event;while(reader.TryPop(event))if(event.kind==ApiReadEvent::Kind::Images&&event.success)loaded=event.inspection;
            return loaded!=nullptr;},"Existing MFC HTTP reader -> stored result and image");
        Check(loaded->dataSource==L"DATABASE"&&loaded->componentType==L"MCP3008","MFC stored query mismatch");
        Check(loaded->passageId&&*loaded->passageId==_wtoi64(passage),"Latest result no longer matches isolated stored passage");
        Check(loaded->cameras[0].imageBytes&&loaded->cameras[1].imageBytes&&loaded->cameras[2].imageBytes,"MFC actual HTTP PNG retrieval failed");
        reader.Stop();
    }
    const auto before=memory->Writes();for(int i=0;i<15;++i)pipeline.Pump();
    Check(memory->Writes()==before,"same inspection emitted duplicate result");
    data.MarkSerialStopRequested();serial.SendPriorityStop();pipeline.Pump();
    Check(data.liveVisionStale,"STOP kept old local image current");
    serial.Disconnect();pipeline.Cancel();SetEnvironmentVariableW(L"MOBLE_PIPELINE_CONFIG",nullptr);
}
int wmain(int argc,wchar_t** argv){
    if(Int01OriginalChecks()!=0)return 1;
    try{if(argc<2)throw std::runtime_error("root argument required");
        ResultTransportChecks();PipelineChecks(argv[1],argc>2?argv[2]:L"");
        std::cout<<"PASS "<<checks<<" combined MFC/transport/pipeline assertions; MEMORY channel only\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL "<<e.what()<<" after "<<checks<<"\n";return 1;}
}
