// Device-free DHT11 ENV/ENV_SET integration. MemoryChannel never opens COM.
#define FINAL025_EMBED_CONTROL
#include "final02_control_check.cpp"
#include <limits>

struct EnvironmentFixture : ControlFixture {
    EnvironmentFixture(){commands.SetEnvironmentCancelHandler([this]{serial.CancelEnvironmentSettings();});}
    ~EnvironmentFixture(){commands.SetEnvironmentCancelHandler({});}
    void PumpEnvironment(){
        for(const auto& e:serial.DrainEvents()){
            if(e.kind==SerialEvent::Kind::Line){
                if(e.text.rfind("ENV",0)==0){commands.ObserveSerialEvent(e);data.ApplyEnvironmentLine(e.text,GetTickCount64());continue;}
                data.ApplyMegaMessage(ParseMegaBenchLine(e.text),e.generation,GetTickCount64());
            }
            commands.ObserveSerialEvent(e);
        }
    }
    void UntilEnvironment(const std::function<bool()>& f,const char* name){Wait([&]{PumpEnvironment();return f();},name);}
    void ReadyEnvironment(){
        Bind();Feed("ENV_READY,DHT11,MEGA_INTEGRATED,115200");Feed("ENV,1,1,2000,25.8,40.0,NORMAL,0,1");
        UntilEnvironment([&]{return data.environmentLastReceivedTick!=0;},"first actual ENV");
    }
    void EnvironmentWritten(){UntilEnvironment([&]{return data.environmentAwaitingAck;},"ENV actual OS write");}
};

static void Measurements(){
    EnvironmentFixture f;f.Bind();const auto statusTick=f.data.machine.lastSerialTick,preparedTick=f.data.machine.preparationTick,pong=f.data.machine.lastPongTick;
    Check(!f.commands.CanApplyEnvironment(),"unreceived ENV cannot enable setting");
    f.Feed("ENV_READY,DHT11,MEGA_INTEGRATED,115200");
    f.UntilEnvironment([&]{return f.data.environmentProtocol;},"ENV_READY recognized");
    Check(!f.commands.CanApplyEnvironment(),"ready banner alone is not actual measurement");
    f.Feed("ENV,1,1,2000,25.8,40.0,NORMAL,0,1");
    f.UntilEnvironment([&]{return f.data.environmentHistory.Samples().size()==1;},"first measurement");
    Check(f.commands.CanApplyEnvironment(),"fresh stopped BENCH enables setting");
    Check(f.data.machine.lastSerialTick==statusTick&&f.data.machine.preparationTick==preparedTick&&f.data.machine.lastPongTick==pong,
        "ENV never refreshes process status preparation or PONG");
    const auto envTick=f.data.environmentLastReceivedTick;
    Check(f.data.ApplyEnvironmentLine("ENV,1,1,2000,25.8,40.0,NORMAL,0,1",envTick+100),"duplicate ENV consumed");
    Check(f.data.environmentLastReceivedTick==envTick,"duplicate cannot extend ENV freshness");
    Check(!f.data.ApplyEnvironmentLine("ENV,1,2,4000,nan,40.0,NORMAL,0,1",envTick+100),"invalid measurement rejected");
    Check(f.data.ApplyEnvironmentLine("ENV,1,2,4000,nan,nan,SENSOR_ERROR,0,0",envTick+100),"real sensor error displayed independently");
    Check(!f.data.environmentHistory.Samples().back().valid,"failed measurement never fabricated valid");
    f.data.machine.mode=L"LIVE";Check(!f.commands.CanApplyEnvironment(),"LIVE setting blocked");f.data.machine.mode=L"BENCH";
    f.data.machine.mcuPassage=1;Check(!f.commands.CanApplyEnvironment(),"occupied passage setting blocked");f.data.machine.mcuPassage=0;
    f.data.machine.axisMoving[1]=true;Check(!f.commands.CanApplyEnvironment(),"moving servo blocks setting");f.data.machine.axisMoving[1]=false;
    f.data.machine.auxPending=128;Check(!f.commands.CanApplyEnvironment(),"reserved auxiliary output blocks setting");f.data.machine.auxPending=0;
    f.data.machine.manualActive=true;Check(!f.commands.CanApplyEnvironment(),"active manual blocks setting");f.data.machine.manualActive=false;
    f.data.environmentLastReceivedTick=GetTickCount64()-6501;Check(!f.commands.CanApplyEnvironment(),"stale ENV setting blocked");
}

static void Settings(){
    EnvironmentFixture f;f.ReadyEnvironment();
    Check(!f.commands.ApplyEnvironmentThresholds(std::numeric_limits<double>::quiet_NaN(),65,35,80),"NaN setting rejected");
    Check(!f.commands.ApplyEnvironmentThresholds(28,65,std::numeric_limits<double>::infinity(),80),"infinity setting rejected");
    for(const auto* bad:{L"ENV_SET,28,65.0,35.0,80.0",L"ENV_SET,28.0,65.0,35.0,80.0,EXTRA",L"ENV_SET,28.0,65.0,35.0,80.0\nSTART",L"ENV_SET,35.0,65.0,35.0,80.0",L"ENV_SET,-1.0,65.0,35.0,80.0"})
        Check(!f.serial.SendLine(bad),"transport strict canonical finite ranged setting");
    Check(!f.commands.ApplyEnvironmentThresholds(28.01,65,28.04,80),"rounding cannot collapse thresholds");
    Check(f.commands.ApplyEnvironmentThresholds(30,65,35,80),"explicit environment apply accepted");
    Check(f.commands.IsPending()&&!f.commands.CanApplyEnvironment(),"one pending environment request owns command slot");
    Check(!f.commands.Submit(L"HOME1")&&!f.commands.BeginOperatorAction(CCommandManager::OperatorAction::Prepare,true),"no interleaved control/orchestration");
    Check(!f.data.environmentAwaitingAck,"queued request is not OS sent");
    f.commands.ObserveSerialEvent({SerialEvent::Kind::Line,f.serial.Generation(),0,"ENV_ACK,SET,30.0,65.0,35.0,80.0"});
    Check(f.commands.IsPending(),"pre-write ACK cannot finish request");
    f.EnvironmentWritten();Check(f.data.machine.preparationComplete,"setting request preserves full preparation report");
    f.Feed("ENV_ACK,SET,31.0,65.0,35.0,80.0");
    f.UntilEnvironment([&]{return !f.data.environmentAudit.empty()&&f.data.environmentAudit.front().category==L"MCU ACK 미일치";},"mismatched ACK observed");
    Check(f.commands.IsPending(),"mismatched ACK not success");
    f.Feed("ENV_ACK,SET,30.0,65.0,35.0,80.0");f.UntilEnvironment([&]{return !f.commands.IsPending();},"matching ACK completes");
    Check(f.commands.Last().phase==L"REPORT_RECEIVED"&&!f.data.environmentApplyUncertain,"strict MCU ACK success");
    Check(f.data.machine.reportedMcuState==L"IDLE"&&f.data.machine.mode==L"BENCH"&&!f.Wrote("START"),"environment setting never starts or changes mode");
    Check(f.Count("ENV_SET,30.0,65.0,35.0,80.0")==1,"only one wire apply");
    Check(f.commands.ApplyEnvironmentThresholds(28,65,35,80),"new explicit apply after success");f.EnvironmentWritten();
    f.Feed("ENV_ERR,BAD_THRESHOLDS");f.UntilEnvironment([&]{return !f.commands.IsPending();},"environment rejection");
    Check(f.commands.Last().reason.Find(L"ENV_ERR,BAD_THRESHOLDS")>=0&&!f.data.machine.stopRequested,"environment rejection never process STOP");
    Check(f.commands.Submit(L"STATUS"),"ordinary command after environment rejection");f.Written();
    f.Feed("ENV_ERR,BUSY");std::this_thread::sleep_for(std::chrono::milliseconds(10));f.PumpEnvironment();
    Check(f.commands.IsPending()&&f.commands.Last().phase==L"WRITTEN","stray ENV_ERR cannot reject STATUS");
    f.Report();f.Done();
}

static void CancelAndTimeout(){
    for(int scenario=0;scenario<6;++scenario){
        EnvironmentFixture f;f.ReadyEnvironment();Check(f.commands.ApplyEnvironmentThresholds(30,65,35,80),"cancellation fixture apply");f.EnvironmentWritten();
        if(scenario==0)Check(f.commands.Submit(L"AUTO_STOP"),"STOP preempts environment ACK wait");
        if(scenario==1)f.data.SetSerialLink(false,f.serial.Generation());
        if(scenario==2){f.Feed("MAIN_SORTING_TEST v1.4 | MAIN_AUX_INTEGRATION v0.5");f.UntilEnvironment([&]{return !f.commands.IsPending();},"boot cancels ENV");}
        if(scenario==3)f.commands.Tick(f.data.environmentSentTick+4500);
        if(scenario==4){f.Feed("ENV_READY,DHT11,MEGA_INTEGRATED,115200");f.UntilEnvironment([&]{return !f.commands.IsPending();},"ENV boot cancels pending apply");}
        if(scenario==5){f.Feed("ERROR UNKNOWN_COMMAND_OR_ARGUMENTS");f.UntilEnvironment([&]{return !f.commands.IsPending();},"MCU error clears environment wait");}
        f.commands.Tick(GetTickCount64());
        Check(!f.data.environmentAwaitingAck&&f.data.environmentPendingCommand.IsEmpty(),"failure cancels environment transaction");
        f.Feed("ENV_ACK,SET,30.0,65.0,35.0,80.0");f.Feed("ENV,1,2,4000,30.0,65.0,WARNING,0,1");
        std::this_thread::sleep_for(std::chrono::milliseconds(10));f.PumpEnvironment();
        Check(f.data.environmentApplyNotice.Find(L"적용 확인(일치 ACK)")<0,"late ACK or measurements cannot fake setting success");
        Check(f.Count("ENV_SET,30.0,65.0,35.0,80.0")==1,"no automatic resend after failure");
        Check(!f.commands.CanApplyEnvironment(),"uncertain request requires explicit reconnect");
    }
    EnvironmentFixture stopped;stopped.ReadyEnvironment();
    {std::lock_guard<std::mutex> l(stopped.memory->mutex);stopped.memory->atGate=false;stopped.memory->gateRead=true;}
    stopped.UntilEnvironment([&]{std::lock_guard<std::mutex> l(stopped.memory->mutex);return stopped.memory->atGate;},"park writer before ENV");
    const auto prior=stopped.memory->Writes();Check(stopped.commands.ApplyEnvironmentThresholds(30,65,35,80),"queued ENV before STOP");
    Check(stopped.commands.Submit(L"AUTO_STOP"),"STOP cancels unsent ENV");
    {std::lock_guard<std::mutex> l(stopped.memory->mutex);stopped.memory->gateRead=false;stopped.memory->gate.notify_all();}
    stopped.UntilEnvironment([&]{return stopped.Wrote("!");},"STOP is next serial write");
    Check(stopped.memory->Writes()==prior+1&&!stopped.Wrote("ENV_SET,30.0,65.0,35.0,80.0"),"STOP discards unsent environment setting");
    Check(!stopped.serial.SendLine(L"ENV_SET,30.0,65.0,35.0,80.0"),"STOP transport latch blocks new ENV apply");
    EnvironmentFixture changed;changed.ReadyEnvironment();
    {std::lock_guard<std::mutex> l(changed.memory->mutex);changed.memory->atGate=false;changed.memory->gateRead=true;}
    changed.UntilEnvironment([&]{std::lock_guard<std::mutex> l(changed.memory->mutex);return changed.memory->atGate;},"park writer before state change");
    Check(changed.commands.ApplyEnvironmentThresholds(30,65,35,80),"queued ENV state-change fixture");
    changed.data.machine.manualActive=true;changed.commands.Tick(GetTickCount64());
    {std::lock_guard<std::mutex> l(changed.memory->mutex);changed.memory->gateRead=false;changed.memory->gate.notify_all();}
    std::this_thread::sleep_for(std::chrono::milliseconds(10));changed.PumpEnvironment();
    Check(!changed.Wrote("ENV_SET,30.0,65.0,35.0,80.0")&&!changed.data.environmentAwaitingAck,"state change cancels unsent ENV without retry");
}

int wmain(){try{Measurements();Settings();CancelAndTimeout();
    std::cout<<"PASS "<<checks<<" environment assertions; MemoryChannel only; no COM/camera/API/device use\n";return 0;
}catch(const std::exception& e){std::cerr<<"FAIL after "<<checks<<": "<<e.what()<<"\n";return 1;}}
