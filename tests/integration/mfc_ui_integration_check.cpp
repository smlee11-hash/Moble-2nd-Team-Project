#include "pch.h"
#define wmain Int01OriginalChecks
#include "mfc_mega_serial_check.cpp"
#undef wmain
#include "ManufacturingHMIDlg.h"
#include "Dialogs/CMonitoringDlg.h"
#include "Core/CVisionIntegration.h"
#include <filesystem>
#include <fstream>
namespace fs=std::filesystem;
class CHmiUiSmokeApp : public CWinApp {
    int failures=0,total=0; std::ofstream log;
    void Observe(bool value,const char* name) {++total;if(!value)++failures;log<<(value?"PASS ":"FAIL ")<<name<<std::endl;}
    void Text(const char* key,const CString& value) {CW2A utf8(value,CP_UTF8);log<<key<<": "<<static_cast<const char*>(utf8)<<std::endl;}
public:
    BOOL InitInstance() override {
        INITCOMMONCONTROLSEX c{sizeof(c),ICC_WIN95_CLASSES|ICC_LISTVIEW_CLASSES};
        InitCommonControlsEx(&c);CWinApp::InitInstance();AfxEnableControlContainer();
        fs::create_directories("build/verification");
        log.open("build/verification/ui-compatibility-results.txt",std::ios::binary);
        SetEnvironmentVariableW(L"MOBLE_PIPELINE_CONFIG",nullptr);
        try {
            Observe(Int01OriginalChecks()==0,"original_94_memory_serial_regressions");
            CManufacturingHMIDlg dialog(nullptr,true);m_pMainWnd=&dialog;
            Check(dialog.Create(CManufacturingHMIDlg::IDD),"hidden MFC Create");dialog.ShowWindow(SW_HIDE);
            Observe(!dialog.IsWindowVisible(),"hidden_UI_only");
            auto root=fs::current_path();fs::create_directories(root/"build/pc-fixtures");
            auto ini=root/"build/pc-fixtures/merge-ui.ini";
            {std::ofstream f(ini);f<<"[Integration]\nEnabled=1\nRoot="<<root.generic_string()
                <<"\nMode=files\nModelConfig=integration/pc/config/yolo.yml\nWorkOrderId=0\nApiEnabled=0"
                <<"\nTopFile=vision/top_yolo/dataset/images/val/camera_normal_1792387433975769.jpg\n";}
            SetEnvironmentVariableW(L"MOBLE_PIPELINE_CONFIG",ini.c_str());
            auto channel=std::make_unique<MemoryChannel>();auto* memory=channel.get();CSerialManager serial(std::move(channel));
            Check(serial.Connect(L"MEMORY",115200),"memory-only UI fixture link");auto& data=dialog.m_data;
            data.SetSerialLink(true,serial.Generation());auto now=GetTickCount64();
            Apply(data,"STATUS STATE=WAIT_TOP_RESULT MODE=BENCH SESSION=PC_FIXTURE PASSAGE=1 REQUEST=1",now);
            Apply(data,"INSPECT SESSION=PC_FIXTURE PASSAGE=1 REQUEST=1 VIEW=TOP PRODUCT=UNKNOWN",now);
            dialog.PumpInspection();
            auto pipeline=std::make_unique<CVisionIntegration>(data,serial);
            Wait([&]{pipeline->Pump();return data.liveVision&&data.liveVision->executionStatus==L"COMPLETED";},"actual saved TOP result");
            Wait([&]{return memory->Last()=="TOP_RESULT PC_FIXTURE 1 1 CAMERA_MODULE PASS\n";},"TOP memory send");
            Observe(data.liveVision->finalJudgment==L"PASS","integrated_actual_TOP_PASS");
            Observe(data.pcInspectionOwner,"integrated_owner_active");
            std::atomic<int> duplicateCalls{0};
            dialog.SetInspectionHandler([&](const MegaRequestContext&,const InspectionCancellation&){
                ++duplicateCalls;return ApiInspectionSnapshot();});
            for(int i=0;i<5;++i)dialog.PumpInspection();
            Observe(duplicateCalls==0,"second_inspection_handler_not_executed");
            Observe(!data.apiInspection,"current_result_separate_from_DB_history");
            dialog.PumpInspection();
            auto* page=static_cast<CMonitoringDlg*>(dialog.m_pages[0].get());page->Refresh();
            CString title,state,execution;page->GetDlgItemText(CMonitoringDlg::InspectionTitle,title);
            page->GetDlgItemText(CMonitoringDlg::CameraStateFirst,state);page->GetDlgItemText(CMonitoringDlg::CurrentExecution,execution);
            Text("integrated_id",data.liveVision->inspectionId);Text("displayed_id",title);Text("displayed_TOP",state);Text("displayed_execution",execution);
            Observe(title.Find(data.liveVision->inspectionId)>=0,"UI_displays_integrated_result_identity");
            Observe(state==ApiCameraStatusLabel(L"PASS"),"UI_displays_integrated_TOP_PASS");
            Observe(data.currentInspection.phase==L"COMPLETED","UI_execution_agrees_with_completed_integration");
            auto* image=static_cast<CHmiApiImage*>(page->GetDlgItem(CMonitoringDlg::TopImage));
            Observe(image&&image->HasLoadedImage(),"current_TOP_image_decoded_without_DB_URL");
            Observe(data.currentInspection.context.passage==1&&data.currentInspection.context.request==1,"current_result_context_matches_request");
            CInspectionWorker uncertain;
            uncertain.SetHandler([](const MegaRequestContext&,const InspectionCancellation&){
                ApiInspectionSnapshot r;r.dataSource=L"LOCAL_INSPECTION";r.componentType=L"UNKNOWN";r.executionStatus=L"COMPLETED";
                r.finalJudgment=L"HOLD";r.cameras[0].status=L"HOLD";return r;});
            Wait([&]{uncertain.Pump(data.machine);return uncertain.State().phase==L"ERROR"||uncertain.State().phase==L"COMPLETED";},"UNKNOWN/HOLD contract");
            Text("UNKNOWN_HOLD_phase",uncertain.State().phase);
            Observe(uncertain.State().inspection&&uncertain.State().inspection->finalJudgment==L"HOLD","UNKNOWN_preserves_explicit_HOLD");
            Observe(uncertain.State().inspection&&uncertain.State().inspection->cameras[1].status==L"PENDING","UNKNOWN_does_not_invent_side_NOT_REQUIRED");
            CInspectionWorker invalidUnknown;
            invalidUnknown.SetHandler([](const MegaRequestContext&,const InspectionCancellation&){
                ApiInspectionSnapshot r;r.componentType=L"UNKNOWN";r.executionStatus=L"COMPLETED";
                r.finalJudgment=L"HOLD";r.cameras[0].status=L"PASS";return r;});
            Wait([&]{invalidUnknown.Pump(data.machine);return invalidUnknown.State().phase==L"ERROR";},"reject UNKNOWN TOP PASS");
            Observe(invalidUnknown.State().inspection->executionStatus==L"FAULT","inconsistent_UNKNOWN_result_still_rejected");
            Observe(uncertain.State().inspection&&uncertain.State().inspection->executionStatus!=L"FAULT","quality_UNKNOWN_HOLD_not_execution_FAULT");
            dialog.m_commands.SetSerialSender([&](const CString& line){return serial.SendLine(line);});
            dialog.OnStop();pipeline->Pump();Wait([&]{return memory->Last()=="!\n";},"MFC STOP -> memory");
            Observe(data.machine.stopRequested,"MFC_STOP_latched");
            Observe(!data.currentInspection.hasContext&&data.liveVisionStale,"STOP_invalidates_both_result_models");
            auto count=memory->Writes();for(int i=0;i<20;++i)pipeline->Pump();Observe(memory->Writes()==count,"STOP_no_restart_or_result_resend");
            dialog.m_commands.SetSerialSender({});serial.Disconnect();pipeline->Cancel();
            OperatorJobDraft draft;draft.jobId=L"MEMORY_CHECK";draft.productType=L"CAMERA_MODULE";CString reason,old=data.job.jobId;
            Observe(data.operations.SaveDraft(draft,false,reason),"latest_local_draft_retained");Observe(data.job.jobId==old,"draft_does_not_replace_actual_job");
            CameraFrameSnapshot frame;frame.channel=L"TOP";frame.sequence=1;frame.receivedTick=GetTickCount64();frame.connected=true;
            frame.encodedImage=data.liveVision->cameras[0].imageBytes;
            Observe(dialog.m_liveFrames->Publish(frame),"latest_frame_inbox_retained");Observe(dialog.m_liveFrames->DrainTo(data)==1,"latest_frame_handoff_retained");
            Observe(data.CameraFresh(L"TOP",GetTickCount64()),"frame_freshness_retained");
            pipeline.reset();Observe(!data.pcInspectionOwner,"owner_released_on_adapter_destruction");
            {std::ofstream f(ini);f<<"[Integration]\nEnabled=1\nRoot="<<root.generic_string()
                <<"\nMode=files\nModelConfig=integration/pc/config/yolo.yml\nWorkOrderId=0\nApiEnabled=0"
                <<"\nTopFile=vision/top_yolo/dataset/images/val/mcp3008_normal_1792388239113560.jpg"
                <<"\nLeftFile=build/pc-fixtures/left.png\nRightFile=build/pc-fixtures/right.png\n";}
            Check(serial.Connect(L"MEMORY",115200),"STOP reconnect memory");data.SetSerialLink(true,serial.Generation());
            Observe(data.machine.stopRequested,"STOP_latch_retained_after_reconnect");serial.Disconnect();
            dialog.DestroyWindow();m_pMainWnd=nullptr;SetEnvironmentVariableW(L"MOBLE_PIPELINE_CONFIG",nullptr);
            // Separate fresh app fixture: reconnect alone must never clear STOP.
            CManufacturingHMIDlg mcpDialog(nullptr,true);m_pMainWnd=&mcpDialog;
            Check(mcpDialog.Create(CManufacturingHMIDlg::IDD),"fresh hidden MCP dialog");mcpDialog.ShowWindow(SW_HIDE);
            SetEnvironmentVariableW(L"MOBLE_PIPELINE_CONFIG",ini.c_str());auto& mcpData=mcpDialog.m_data;
            Check(serial.Connect(L"MEMORY",115200),"fresh MCP memory fixture");mcpData.SetSerialLink(true,serial.Generation());
            Apply(mcpData,"STATUS STATE=WAIT_TOP_RESULT MODE=BENCH SESSION=MCP_FIXTURE PASSAGE=2 REQUEST=3",GetTickCount64());
            Apply(mcpData,"INSPECT SESSION=MCP_FIXTURE PASSAGE=2 REQUEST=3 VIEW=TOP PRODUCT=UNKNOWN",GetTickCount64());
            pipeline=std::make_unique<CVisionIntegration>(mcpData,serial);
            Wait([&]{pipeline->Pump();mcpDialog.PumpInspection();return mcpData.currentInspection.phase==L"COMPLETED";},"MCP TOP completion");
            Observe(mcpData.currentInspection.inspection->componentType==L"MCP3008","new_passage_product_replaced");
            Observe(mcpData.currentInspection.inspection->executionStatus==L"PENDING"&&mcpData.currentInspection.inspection->finalJudgment.IsEmpty(),"MCP_TOP_not_final_PASS");
            Observe(mcpData.currentInspection.inspection->cameras[1].status==L"PENDING","MCP_side_wait_not_camera_NOT_REQUIRED");
            Apply(mcpData,"STATUS STATE=WAIT_SIDE_RESULT MODE=BENCH SESSION=MCP_FIXTURE PASSAGE=2 REQUEST=4",GetTickCount64());
            Apply(mcpData,"INSPECT SESSION=MCP_FIXTURE PASSAGE=2 REQUEST=4 VIEW=SIDE_LEFT_RIGHT PRODUCT=MCP3008",GetTickCount64());
            Wait([&]{pipeline->Pump();mcpDialog.PumpInspection();return mcpData.currentInspection.context.request==4&&mcpData.currentInspection.phase==L"COMPLETED";},"MCP SIDE completion");
            auto* mcpPage=static_cast<CMonitoringDlg*>(mcpDialog.m_pages[0].get());mcpPage->Refresh();mcpPage->GetDlgItemText(CMonitoringDlg::InspectionTitle,title);
            Observe(title.Find(mcpData.currentInspection.inspection->inspectionId)>=0,"MCP_SIDE_UI_same_inspection_identity");
            Observe(mcpData.currentInspection.inspection->cameras[0].status==L"PASS","MCP_SIDE_retains_TOP_PASS");
            Observe(mcpData.currentInspection.inspection->cameras[1].status==L"HOLD"&&mcpData.currentInspection.inspection->finalJudgment==L"HOLD","insufficient_SIDE_evidence_is_quality_HOLD");
            for(UINT id:{CMonitoringDlg::TopImage,CMonitoringDlg::LeftImage,CMonitoringDlg::RightImage}){
                auto* shown=static_cast<CHmiApiImage*>(mcpPage->GetDlgItem(id));Observe(shown&&shown->HasLoadedImage(),"MCP_channel_image_decoded");}
            Observe(!mcpData.apiInspection,"MCP_pipeline_does_not_overwrite_DB_query");
            pipeline->Cancel();pipeline.reset();
            Apply(mcpData,"STATUS STATE=WAIT_TOP_RESULT MODE=BENCH SESSION=MCP_FIXTURE PASSAGE=3 REQUEST=5",GetTickCount64());
            Apply(mcpData,"INSPECT SESSION=MCP_FIXTURE PASSAGE=3 REQUEST=5 VIEW=TOP PRODUCT=UNKNOWN",GetTickCount64());
            ULONGLONG clock=100;
            pipeline=std::make_unique<CVisionIntegration>(mcpData,serial,[&]{return clock;});
            pipeline->Pump();clock+=25000;pipeline->Pump();mcpDialog.PumpInspection();
            Wait([&]{return memory->Last()=="INSPECT_ERROR MCP_FIXTURE 3 5\n";},"bounded PC inspection timeout");
            Observe(mcpData.currentInspection.phase==L"ERROR"&&mcpData.currentInspection.inspection->executionStatus==L"FAULT","deadline_is_execution_error_not_quality_HOLD");
            const auto afterTimeout=memory->Writes();for(int i=0;i<10;++i)pipeline->Pump();
            Observe(memory->Writes()==afterTimeout,"expired_inspection_no_automatic_retry");
            pipeline->Cancel();serial.Disconnect();pipeline.reset();
            mcpDialog.DestroyWindow();m_pMainWnd=nullptr;SetEnvironmentVariableW(L"MOBLE_PIPELINE_CONFIG",nullptr);
        }catch(const std::exception& e){++failures;log<<"HARNESS_ERROR "<<e.what()<<std::endl;}
        log<<"SUMMARY checks="<<total<<" compatibility_failures="<<failures<<"; memory Serial / saved image / hidden MFC only"<<std::endl;
        log.close();return FALSE;
    }
    int ExitInstance() override {CWinApp::ExitInstance();return failures?2:0;}
} mergeCheckApp;
