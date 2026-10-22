#define FINAL025_EMBED_CONTROL
#include "final02_control_check.cpp"
using Action=CCommandManager::OperatorAction;
static void ReportDone(ControlFixture& f){
    f.Until([&]{return f.commands.Last().phase==L"REPORT_RECEIVED";},"sequence command report");
}
static void Ack(ControlFixture& f,const std::string& echo,const std::string& state="IDLE",const std::string& mode="BENCH",
    bool h1=true,bool h2=true,unsigned phase=0,bool ready=true,bool latch=false,const std::string& link="NONE",unsigned passage=0){
    std::cout<<"ACK "<<CStringA(f.commands.Last().command).GetString()<<" -> "<<state<<" "<<mode<<std::endl;
    f.Written();if(!echo.empty())f.Feed(echo);
    if(echo.rfind("OPERATOR_EMPTY_ACK ",0)==0)f.Feed("STATE=IDLE SESSION="+f.session+" PASSAGE=0 MOTOR_PWM=0");
    f.Report(state,mode,h1,h2,phase,ready,latch,link,passage);ReportDone(f);
    f.commands.Tick(GetTickCount64());
}
static void StartedStatus(ControlFixture& f,const std::string& state,const std::string& mode,unsigned phase=0,bool ready=true,bool latch=false,const std::string& link="NONE",unsigned passage=0){
    Ack(f,"",state,mode,true,true,phase,ready,latch,link,passage);
}
static void Prepare(){
    ControlFixture f;f.Report("IDLE","BENCH",false,false,0,true,false,"NONE",0,0,"BENCH_LOCAL");f.Prepared();
    Check(!f.commands.BeginOperatorAction(Action::Prepare,false,L"F02_CASE"),"HOME physical confirmation required");
    Check(!f.commands.BeginOperatorAction(Action::Prepare,true,L"BAD VALUE"),"workflow session validation");
    Check(f.commands.BeginOperatorAction(Action::Prepare,true,L"F02_CASE"),"explicit prepare begins");
    Check(f.commands.IsPending()&&f.data.HasPendingCommand(),"workflow owns command slot");
    Check(!f.commands.Submit(L"HOME2"),"individual commands cannot interleave sequence");
    f.Written();f.Report("IDLE","BENCH",false,false,0,true,false,"NONE",0,0,"BENCH_LOCAL");ReportDone(f);f.commands.Tick(GetTickCount64());
    Check(f.commands.Last().command==L"SESSION F02_CASE","prepare SESSION first");
    Ack(f,"SESSION=F02_CASE: use a fresh non-reused session name after reset; same-session counters retained","IDLE","BENCH",false,false);
    Check(f.commands.Last().command==L"HOME1","missing HOME1 requested");
    Ack(f,"S1 TARGET_CMD=180 SPEED_CMD_DPS=220 FIRST_TARGET=1","IDLE","BENCH",true,false);
    Check(f.commands.Last().command==L"HOME2","HOME2 after HOME1 report");
    Ack(f,"S2 TARGET_CMD=0 SPEED_CMD_DPS=220 FIRST_TARGET=1");
    Check(f.commands.Last().command==L"MODE LIVE","LIVE after both HOME_READY");
    Ack(f,"MODE=LIVE","IDLE","LIVE");
    Check(f.commands.OperatorActionActive(),"MODE response alone is not PONG");
    f.Feed("PONG SESSION=F02_CASE");f.Until([&]{return f.data.machine.lastPongTick!=0;},"workflow PONG");
    f.commands.Tick(GetTickCount64());
    Check(!f.commands.OperatorActionActive()&&!f.commands.IsPending(),"prepare finishes after PONG");
    Check(!f.Wrote("START"),"prepare never START");
    auto h1=f.Count("HOME1"),h2=f.Count("HOME2"),sessions=f.Count("SESSION F02_CASE");
    Check(f.commands.BeginOperatorAction(Action::Prepare,true,L"UNUSED_NEW"),"reuse explicit ready state");
    Ack(f,"","IDLE","LIVE");
    Check(!f.commands.OperatorActionActive(),"already ready skips all actuation");
    Check(f.Count("HOME1")==h1&&f.Count("HOME2")==h2&&f.Count("SESSION F02_CASE")==sessions,"no repeated HOME/session");
}
static void Next(bool auxiliary){
    ControlFixture f;f.Bind();f.Report("WAIT_CLEAR","BENCH",true,true,auxiliary?6:0,!auxiliary,false,auxiliary?"AUX_COMPLETED":"NONE",1);f.Prepared();
    Check(!f.commands.BeginOperatorAction(Action::NextInspection,false),"empty physical confirmation required");
    Check(f.commands.BeginOperatorAction(Action::NextInspection,true),"next inspection request");
    StartedStatus(f,"WAIT_CLEAR","BENCH",auxiliary?6:0,!auxiliary,false,auxiliary?"AUX_COMPLETED":"NONE",1);
    if(auxiliary){Check(f.commands.Last().command==L"VERIFYEMPTY","aux empty first");Ack(f,"OPERATOR_AUX_EMPTY_ACK PHYSICAL_SENSOR_PROOF=0 NO_AUTOMATIC_RESTART","WAIT_CLEAR","BENCH",true,true,0,true,false,"EMPTY_CONFIRMED",1);}
    else Check(f.Count("VERIFYEMPTY")==0,"normal main omits VERIFYEMPTY");
    Check(f.commands.Last().command==L"CLEAR","completed path CLEAR");
    Ack(f,"OPERATOR_EMPTY_ACK PREVIOUS_PASSAGE=1; not an automatic exit sensor");
    Check(!f.commands.OperatorActionActive(),"CLEAR IDLE completes next preparation");
    Check(!f.Wrote("START")&&!f.Wrote("RESUME"),"next preparation never START/RESUME");
}
static void Recovery(bool live){
    ControlFixture f;f.Bind();
    f.data.MarkSerialStopRequested();f.Report("STOPPED",live?"LIVE":"BENCH",true,true,7,false,true,"CANCELLED",1);f.Prepared();
    Check(f.commands.BeginOperatorAction(Action::Recover,true),"explicit recovery only after physical confirmation");
    StartedStatus(f,"STOPPED",live?"LIVE":"BENCH",7,false,true,"CANCELLED",1);
    if(live){Check(f.commands.Last().command==L"BENCH","cancelled LIVE switches through BENCH");Ack(f,"HALT REASON=BENCH_MANUAL_TAKEOVER REQUEST_INVALIDATED=0 PHYSICAL_STOP=UNMEASURED","STOPPED","BENCH",true,true,7,false,true,"CANCELLED",1);}
    Check(f.commands.Last().command==L"VERIFYEMPTY","cancelled auxiliary requires operator verify");
    Ack(f,"OPERATOR_AUX_EMPTY_ACK PHYSICAL_SENSOR_PROOF=0 NO_AUTOMATIC_RESTART","STOPPED","BENCH",true,true,0,false,true,"EMPTY_CONFIRMED",1);
    Check(f.commands.Last().command==L"RESUME","recovery RESUME follows verify acknowledgement");
    Ack(f,"BENCH_RETRY_READY: operator checked product/device; no automatic motion; old AUTO stays aborted","STOPPED","BENCH",true,true,0,true,false,"EMPTY_CONFIRMED",1);
    Check(f.commands.Last().command==L"CLEAR","recovery CLEAR follows RESUME report");
    Ack(f,"OPERATOR_EMPTY_ACK PREVIOUS_PASSAGE=1; not an automatic exit sensor");
    Check(!f.commands.OperatorActionActive()&&!f.data.machine.stopRequested,"explicit clear unlock");
    Check(!f.Wrote("HOME1")&&!f.Wrote("HOME2")&&!f.Wrote("MODE LIVE")&&!f.Wrote("START"),"recovery never HOME/LIVE/START");
}
static void AbortCases(){
    for(int scenario=0;scenario<5;++scenario){
        ControlFixture f;f.Bind(false,false);Check(f.commands.BeginOperatorAction(Action::Prepare,true,L"F02_CASE"),"abort fixture begin");
        StartedStatus(f,"IDLE","BENCH"); // refreshed ready homes; requests MODE LIVE
        f.Written();
        if(scenario==0)f.Feed("REJECT RESUME: NC ESTOP input still OPEN");
        if(scenario==1)f.commands.Tick(GetTickCount64()+4000);
        if(scenario==2)f.data.SetSerialLink(false,f.serial.Generation());
        if(scenario==3)f.Feed("MAIN_SORTING_TEST v1.4 | MAIN_AUX_INTEGRATION v0.3");
        if(scenario==4)Check(f.commands.Submit(L"AUTO_STOP"),"STOP preempts sequence");
        if(scenario==0||scenario==3)f.Until([&]{return !f.data.machine.externalSessionConfirmed||f.commands.Last().phase==L"REJECTED";},"abort report");
        f.commands.Tick(GetTickCount64());f.commands.Tick(GetTickCount64());
        Check(!f.commands.OperatorActionActive(),"failure cancels orchestration");
        Check(!f.Wrote("START")&&!f.Wrote("RESUME")&&!f.Wrote("CLEAR"),"failure never chains movement/recovery");
    }
    ControlFixture partial;partial.Bind();Check(partial.commands.BeginOperatorAction(Action::Prepare,true),"partial STATUS begin");partial.Written();
    partial.Feed("STATUS STATE=IDLE MODE=BENCH SESSION=F02_CASE PASSAGE=0 REQUEST=0");
    std::this_thread::sleep_for(std::chrono::milliseconds(20));partial.Pump();partial.commands.Tick(GetTickCount64());
    Check(partial.commands.Last().command==L"STATUS"&&partial.commands.OperatorActionActive(),"partial STATUS cannot advance");
    Check(!partial.Wrote("MODE LIVE"),"no next command on header only");
}
static void EnvironmentChecks(){
    CDataManager d;const auto now=GetTickCount64();
    Check(d.environmentHistory.Samples().empty(),"no synthetic environment samples");
    Check(!d.ApplyEnvironmentLine("ENV,1,1,2000,nan,40.0,NORMAL,0,1",now),"invalid ENV rejected");
    Check(d.ApplyEnvironmentLine("ENV,1,1,2000,25.8,40.0,NORMAL,0,1",now),"validated ENV received");
    Check(d.environmentHistory.Samples().size()==1&&d.environmentLastReceivedTick==now,"actual ENV history timestamp");
    d.ApplyEnvironmentLine("ENV,1,1,2000,25.8,40.0,NORMAL,0,1",now+1);
    Check(d.environmentHistory.Samples().size()==1&&d.environmentLastReceivedTick==now,"replayed ENV cannot refresh freshness");
    d.SetSerialLink(false,2);Check(d.environmentLastReceivedTick==0,"disconnect invalidates environment freshness");
}
static void EstopAndHeartbeat(){
    ControlFixture f;f.Bind();f.data.MarkSerialStopRequested();f.Report("FAULT","BENCH",true,true,7,false,true,"CANCELLED",1);f.Prepared();
    Check(f.commands.BeginOperatorAction(Action::Recover,true),"ESTOP recovery fixture");
    StartedStatus(f,"FAULT","BENCH",7,false,true,"CANCELLED",1);
    Ack(f,"OPERATOR_AUX_EMPTY_ACK PHYSICAL_SENSOR_PROOF=0 NO_AUTOMATIC_RESTART","FAULT","BENCH",true,true,0,false,true,"EMPTY_CONFIRMED",1);
    Check(f.commands.Last().command==L"RESUME","actual RESUME before NC rejection");f.Written();
    f.Feed("REJECT RESUME: NC ESTOP input still OPEN");f.Until([&]{return f.commands.Last().phase==L"REJECTED";},"NC reject received");
    f.commands.Tick(GetTickCount64());Check(!f.commands.OperatorActionActive()&&!f.Wrote("CLEAR")&&f.data.machine.stopRequested,"ESTOP rejection never CLEAR or unlock");
    ControlFixture ping;ping.Bind();Check(ping.commands.BeginOperatorAction(Action::Prepare,true),"prepare heartbeat fixture");
    StartedStatus(ping,"IDLE","BENCH");Ack(ping,"MODE=LIVE","IDLE","LIVE");
    ping.commands.Tick(GetTickCount64()+2600);ping.Until([&]{return ping.Wrote("!");},"missing PONG -> priority STOP");
    Check(!ping.commands.OperatorActionActive()&&!ping.Wrote("START"),"missing heartbeat aborts preparation");
    ControlFixture home;home.Bind(false,false);Check(home.commands.BeginOperatorAction(Action::Prepare,true),"HOME STOP fixture");
    Ack(home,"","IDLE","BENCH",false,false);Check(home.commands.Last().command==L"HOME1","HOME1 pending fixture");home.Written();
    Check(home.commands.Submit(L"AUTO_STOP"),"STOP during HOME pending");home.Feed("S1 TARGET_CMD=180 SPEED_CMD_DPS=220 FIRST_TARGET=0");home.Report();
    home.Prepared();home.commands.Tick(GetTickCount64());
    Check(!home.commands.OperatorActionActive()&&!home.Wrote("HOME2")&&!home.Wrote("MODE LIVE"),"late HOME report never restarts sequence");
}
static void QualityChecks(){
    CQualityMonitor q;CString error;QualitySummary s;s.source=QualitySource::ActualAggregate;s.connectionGeneration=1;s.sequence=1;
    s.receivedTick=100;s.windowStartUtcSeconds=2400;s.windowEndUtcSeconds=6000;
    s.types={{L"MCP_LABEL_MISSING",100,3},{L"MCP_PIN_MISSING",99,5},{L"CAM_LENS_MISSING",100,0}};
    Check(!q.Publish(s,100,error,6000),"API health alone cannot publish quality");q.SetSourceConnection(true,1);
    Check(q.Publish(s,100,error,6000),"ZIP actual aggregate seam retained");
    Check(q.Cards()[0].level==QualityLevel::Caution&&q.Cards()[1].level==QualityLevel::Collecting,"ZIP threshold and minimum sample boundaries");
    Check(!q.Publish(s,100,error,6000),"duplicate aggregate rejected");
    QualityNotice notice;Check(q.TryPop(notice)&&q.UnreadCount()==1,"ZIP quality notification queued");
    Check(q.Acknowledge(notice.id)&&q.UnreadCount()==0&&q.Cards()[0].defectCount==3,"acknowledgement does not reset quality counts");
    s.sequence=2;s.source=QualitySource::Demo;Check(!q.Publish(s,101,error,6000),"demo cannot pretend to be actual aggregate");
    q.Expire(5101);Check(!q.HasSummary()&&q.Cards()[0].level==QualityLevel::Unavailable,"expired quality is unavailable");
}
static void LostEmptyAck(){
    ControlFixture f;f.Bind();f.data.MarkSerialStopRequested();
    f.Report("STOPPED","BENCH",true,true,0,false,true,"EMPTY_CONFIRMED",1);f.Prepared();
    Check(!f.data.machine.operatorEmptyConfirmed,"lost ACK is not fabricated from AUX_IDLE");
    Check(f.commands.BeginOperatorAction(Action::Recover,true),"operator explicit recovery after lost empty ACK");
    StartedStatus(f,"STOPPED","BENCH",0,false,true,"EMPTY_CONFIRMED",1);
    Check(f.commands.Last().command==L"BENCH","existing BENCH creates a new cancelled context");
    Ack(f,"HALT REASON=BENCH_MANUAL_TAKEOVER REQUEST_INVALIDATED=0 PHYSICAL_STOP=UNMEASURED","STOPPED","BENCH",true,true,7,false,true,"CANCELLED",1);
    Check(f.commands.Last().command==L"VERIFYEMPTY"&&!f.Wrote("RESUME"),"fresh empty ACK required after BENCH");
    Ack(f,"OPERATOR_AUX_EMPTY_ACK PHYSICAL_SENSOR_PROOF=0 NO_AUTOMATIC_RESTART","STOPPED","BENCH",true,true,0,false,true,"EMPTY_CONFIRMED",1);
    Check(f.commands.Last().command==L"RESUME","RESUME only after new empty acknowledgement");
    f.commands.Submit(L"AUTO_STOP");
}
int wmain(){try{Prepare();Next(false);Next(true);Recovery(false);Recovery(true);AbortCases();EstopAndHeartbeat();EnvironmentChecks();QualityChecks();LostEmptyAck();
    std::cout<<"PASS "<<checks<<" operator sequence assertions; MemoryChannel only; no actual devices\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL after "<<checks<<": "<<e.what()<<"\n";return 1;}}
