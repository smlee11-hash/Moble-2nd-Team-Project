// Split RX snapshots and safety gates. MemoryChannel only; no physical devices.
#define FINAL025_EMBED_CONTROL
#include "final02_control_check.cpp"

static const std::vector<std::string> ReportLines={
    "LINK_STATUS PHASE=NONE ORIGIN=UNKNOWN PASSAGE=0 INPUT_ALLOWED=0",
    "LINK_AUX PHASE=0 READY=1 PREPARED=0 DONE=0 PWM=0 PENDING=0 STOP_LATCH=0",
    "STATUS STATE=IDLE MODE=BENCH SESSION=F02_CASE PASSAGE=0 REQUEST=0",
    "MAIN_PWM=0 PWM_SETTING=128 INPUT_ALLOWED=0 REASON=FIXTURE LOG_DROPPED=0",
    "SET_TOP=670 ms", "SET_SIDE=900 ms", "SET_MOVE2=2500 ms",
    "S1 PIN=12 SIGNAL=1 KNOWN=1 TARGET_CMD=180 OUTPUT_CMD=180 MOVING=0",
    "S1 HOME=180 EJECT=0 RANGE=0..180 SPEED_CMD_DPS=220 HOME_READY=0",
    "S2 PIN=13 SIGNAL=1 KNOWN=1 TARGET_CMD=0 OUTPUT_CMD=0 MOVING=0",
    "S2 HOME=0 EJECT=180 RANGE=0..180 SPEED_CMD_DPS=220 HOME_READY=0",
    "TOP_LOW=0 TOP_CLEAR=1 SIDE_LOW=0 SIDE_CLEAR=1 PHYSICAL_EXIT=UNVERIFIED",
    "CLEAR_MS=100 TOP_FILTERED_LOW=0 TOP_HIGH_MS=1000 SIDE_FILTERED_LOW=0 SIDE_HIGH_MS=1000"
};
static void Apply(ControlFixture& f,const std::string& line,ULONGLONG now=GetTickCount64()){
    f.data.ApplyMegaMessage(ParseMegaBenchLine(line),f.serial.Generation(),now);
}
static void ApplyRange(ControlFixture& f,size_t first,size_t last,ULONGLONG now=GetTickCount64()){
    for(size_t i=first;i<last;++i)Apply(f,ReportLines[i],now);
}
static void StableSplitAndInitial(){
    ControlFixture initial;
    for(size_t i=0;i<ReportLines.size();++i){
        Apply(initial,ReportLines[i]);
        Check(initial.data.machine.preparationComplete==(i+1==ReportLines.size()),"initial partial report enabled preparation");
    }
    ControlFixture f;f.Bind(false,false);
    const auto tick=f.data.machine.preparationTick;
    Check(f.commands.CanSubmit(L"HOME1"),"baseline HOME button unavailable");
    for(size_t i=0;i<ReportLines.size();++i){
        Apply(f,ReportLines[i],tick+10+i);
        Check(f.data.machine.preparationComplete,"unchanged split report flickered");
        Check(f.commands.CanSubmit(L"HOME1"),"unchanged split report disabled HOME button");
        Check(f.data.machine.externalSessionConfirmed,"unchanged report lost session");
        if(i+1<ReportLines.size())Check(f.data.machine.preparationTick==tick,"partial report extended lifetime");
    }
    Check(f.data.machine.preparationTick>tick,"complete report did not renew snapshot");
    std::cout<<"SPLIT_RX: identical header/body keep SESSION=1 PREPARATION=1 HOME1_BUTTON=1\n";
    // The real transport also delivers reports over separate UI pump calls.
    // The preceding direct fixture used a future fake timestamp. Switch to the
    // real MemoryChannel clock only after it catches up; backward-time rejection
    // in production remains mandatory and unchanged.
    Wait([&]{return GetTickCount64()>=f.data.machine.preparationTick;},"fixture clock catches up before real transport");
    for(const auto& line:ReportLines){
        f.Feed(line);
        f.Until([&]{return !f.data.events.empty()&&f.data.events.front().Find(L"[Mega RX] "+CString(CStringA(line.c_str())))>=0;},"split MemoryChannel line");
        Check(f.data.machine.preparationComplete&&f.commands.CanSubmit(L"HOME1"),"MemoryChannel split disabled button");
    }
}
static void ExpiryAndMissingParts(){
    ControlFixture f;f.Bind(false,false);auto tick=f.data.machine.preparationTick;
    ApplyRange(f,0,3,tick+1000);ApplyRange(f,3,8,tick+1100);
    Apply(f,ReportLines.back(),tick+1200); // Missing HOME/S2/CLEAR fields, not completed.
    Check(f.data.machine.preparationTick==tick,"incomplete report refreshed timestamp");
    f.data.ExpireSerialStatus(tick+3001);
    Check(!f.data.machine.preparationComplete&&!f.commands.CanSubmit(L"HOME1"),"old snapshot outlived 3 seconds");
    ApplyRange(f,8,ReportLines.size(),tick+3010);
    Check(!f.data.machine.preparationComplete,"late suffix restored expired report");
    ApplyRange(f,0,3,tick+3100);ApplyRange(f,3,ReportLines.size(),tick+5100);
    Check(!f.data.machine.preparationComplete,"overlong assembly enabled preparation");
    ApplyRange(f,0,ReportLines.size(),tick+5200);
    Check(f.data.machine.preparationComplete,"complete current report could not recover snapshot");
    // A new header cannot borrow the previous LINK_AUX; nor can LINK_STATUS-only refresh a STATUS.
    f.data.MarkSerialStopRequested();ApplyRange(f,2,ReportLines.size(),tick+5300);
    Check(!f.data.machine.preparationComplete,"old AUX reused without current LINK_STATUS");
    Apply(f,ReportLines[0],tick+5400);ApplyRange(f,2,ReportLines.size(),tick+5400);
    Check(!f.data.machine.preparationComplete,"missing current LINK_AUX reused old auxiliary data");
}
static void ChangedAndInvalid(){
    const std::vector<std::string> changes={
        "LINK_STATUS PHASE=ABORTED ORIGIN=UNKNOWN PASSAGE=0 INPUT_ALLOWED=0",
        "LINK_AUX PHASE=0 READY=0 PWM=0 PENDING=0 STOP_LATCH=0",
        "LINK_AUX PHASE=7 READY=1 PWM=0 PENDING=0 STOP_LATCH=0",
        "LINK_AUX PHASE=0 READY=1 PWM=-128 PENDING=0 STOP_LATCH=0",
        "LINK_AUX PHASE=0 READY=1 PWM=0 PENDING=128 STOP_LATCH=0",
        "LINK_AUX PHASE=0 READY=1 PWM=0 PENDING=0 STOP_LATCH=1",
        "MAIN_PWM=128 PWM_SETTING=128 INPUT_ALLOWED=0",
        "S1 MOVING=1", "S2 MOVING=1", "S1 HOME=179 HOME_READY=0",
        "SET_TOP=671 ms", "SET_SIDE=UNSET", "SET_MOVE2=0 ms",
        "TOP_LOW=0 TOP_CLEAR=0 SIDE_LOW=0 SIDE_CLEAR=1",
        "SENSOR=TOP LOW=1 EDGE_MS=1 CONFIRMED_MS=2",
        "SENSOR=SIDE LOW=1 EDGE_MS=1 CONFIRMED_MS=2",
        "STATUS STATE=IDLE MODE=LIVE SESSION=F02_CASE PASSAGE=0 REQUEST=0",
        "STATUS STATE=IDLE MODE=BENCH SESSION=F02_CASE PASSAGE=1 REQUEST=0",
        "STATUS STATE=IDLE MODE=BENCH SESSION=F02_CASE PASSAGE=0 REQUEST=1",
        "STATE=WAIT_PRODUCT SESSION=F02_CASE PASSAGE=0 MOTOR_PWM=128",
        "ERROR DEVICE_NOT_READY", "S1 MOVING=2", "S2 HOME_READY=2",
        "SET_TOP=abc", "TOP_CLEAR=1 SIDE_CLEAR=2", "LINK_AUX PHASE=9 READY=1 PWM=0 PENDING=0 STOP_LATCH=0",
        "STATUS STATE=IDLE MODE=BENCH SESSION=F02_CASE PASSAGE=0 REQUEST=0 REQUEST=1"
    };
    for(const auto& changed:changes){
        ControlFixture f;f.Bind(false,false);ApplyRange(f,0,3);Apply(f,changed);
        Check(!f.data.machine.preparationComplete,"changed/invalid report retained ready snapshot");
        Check(!f.commands.CanSubmit(L"HOME1"),"changed/invalid data allowed HOME");
    }
    ControlFixture home;home.Bind();ApplyRange(home,0,3);Apply(home,"S1 HOME=180 HOME_READY=0");
    Check(!home.data.machine.preparationComplete,"lost HOME ready retained preparation");
    // Newly positive fields are private until all data arrives; no mixing with old HOME flags.
    ControlFixture positive;positive.Bind(false,false);ApplyRange(positive,0,8);
    Apply(positive,"S1 HOME=180 HOME_READY=1");
    Check(!positive.data.machine.preparationComplete&&!positive.data.machine.homeReady[0],"partial positive HOME leaked");
    ApplyRange(positive,9,ReportLines.size());
    Check(positive.data.machine.preparationComplete&&positive.data.machine.homeReady[0]&&!positive.data.machine.homeReady[1],"complete snapshot did not publish atomically");
}
static void InvalidatedContexts(){
    for(unsigned scenario=0;scenario<8;++scenario){
        ControlFixture f;f.Bind(false,false);ApplyRange(f,0,8);
        if(scenario==0)f.data.MarkSerialStopRequested();
        if(scenario==1)Apply(f,"HALT REASON=USER_STOP REQUEST_INVALIDATED=1 PHYSICAL_STOP=UNMEASURED");
        if(scenario==2)Apply(f,"MAIN_SORTING_TEST v1.4 | MAIN_AUX_INTEGRATION v0.3");
        if(scenario==3)Apply(f,"STATE=WAIT_PRODUCT SESSION=F02_CASE PASSAGE=1 MOTOR_PWM=128");
        if(scenario==4)Apply(f,"STATUS STATE=IDLE MODE=BENCH SESSION=OTHER PASSAGE=0 REQUEST=0");
        if(scenario==5)f.data.SetSerialLink(false,f.serial.Generation()+1);
        if(scenario==6)Apply(f,"ERROR DEVICE_NOT_READY");
        if(scenario==7)Apply(f,"S1 MOVING=INVALID");
        ApplyRange(f,8,ReportLines.size());
        Check(!f.data.machine.preparationComplete,"cancelled context accepted old report suffix");
        Check(!f.commands.CanSubmit(L"HOME1"),"cancelled context enabled HOME");
    }
    ControlFixture f;f.Bind(false,false);const auto tick=f.data.machine.preparationTick;
    f.data.ApplyMegaMessage(ParseMegaBenchLine("ERROR OLD_GENERATION"),f.serial.Generation()+1,tick+1);
    Check(f.data.machine.preparationComplete,"foreign generation mutated valid snapshot");
}
int wmain(){
    try{StableSplitAndInitial();ExpiryAndMissingParts();ChangedAndInvalid();InvalidatedContexts();
        std::cout<<"PASS "<<checks<<" FINAL-03 atomic STATUS assertions; MemoryChannel only; no devices\n";return 0;
    }catch(const std::exception& e){std::cerr<<"FAIL after "<<checks<<": "<<e.what()<<"\n";return 1;}
}
