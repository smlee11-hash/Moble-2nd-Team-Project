#include "pch.h"
#include "CSerialManager.h"
#include <algorithm>
#include <sstream>

CJsonLinesFramer::CJsonLinesFramer(size_t maxLineBytes)
    : m_limit((std::max)(size_t(1), (std::min)(maxLineBytes, size_t(1024 * 1024)))) {}

SerialFrames CJsonLinesFramer::Append(const char* bytes, size_t count)
{
    SerialFrames output;
    if (bytes == nullptr || count == 0) return output;
    for (size_t i = 0; i < count; ++i)
    {
        const char next = bytes[i];
        if (m_discardUntilNewline)
        {
            if (next == '\n') m_discardUntilNewline = false;
            continue;
        }
        if (next == '\n')
        {
            if (!m_buffer.empty() && m_buffer.back() == '\r') m_buffer.pop_back();
            if (!m_buffer.empty())
            {
                if (output.lines.size() < 256) output.lines.push_back(m_buffer);
                else ++output.droppedLines;
            }
            m_buffer.clear();
            continue;
        }
        if (m_buffer.size() >= m_limit)
        {
            ++output.oversizedLines;
            m_buffer.clear();
            m_discardUntilNewline = true;
            continue;
        }
        m_buffer.push_back(next);
    }
    return output;
}

void CJsonLinesFramer::Reset() { m_buffer.clear(); m_discardUntilNewline = false; }
size_t CJsonLinesFramer::BufferedBytes() const { return m_buffer.size(); }


namespace {
class Win32SerialChannel final : public ISerialChannel {
    HANDLE m_handle=INVALID_HANDLE_VALUE;
    static CString Error(const wchar_t* stage) {
        CString s; s.Format(L"%s (Windows 오류 %lu)",stage,GetLastError()); return s;
    }
public:
    bool Open(const CString& port,unsigned baud,CString& error) override {
        if (port.Left(3)!=L"COM" || port.GetLength()<4 || port.GetLength()>6 || baud!=115200) {
            error=L"실제 Mega 포트 COM번호와 115200bps 필요"; return false;
        }
        for (int i=3;i<port.GetLength();++i)
            if (port[i]<L'0'||port[i]>L'9') {error=L"잘못된 COM 이름";return false;}
        m_handle=CreateFileW(CString(L"\\\\.\\")+port,GENERIC_READ|GENERIC_WRITE,0,nullptr,OPEN_EXISTING,0,nullptr);
        if (m_handle==INVALID_HANDLE_VALUE) {error=Error(L"COM 열기 실패");return false;}
        DCB dcb{};dcb.DCBlength=sizeof(dcb);
        bool ok=!!GetCommState(m_handle,&dcb);
        dcb.BaudRate=baud;dcb.ByteSize=8;dcb.Parity=NOPARITY;dcb.StopBits=ONESTOPBIT;
        dcb.fBinary=TRUE;dcb.fParity=FALSE;dcb.fOutxCtsFlow=FALSE;dcb.fOutxDsrFlow=FALSE;
        dcb.fDtrControl=DTR_CONTROL_ENABLE;dcb.fRtsControl=RTS_CONTROL_DISABLE;
        dcb.fDsrSensitivity=FALSE;dcb.fOutX=FALSE;dcb.fInX=FALSE;dcb.fAbortOnError=FALSE;
        dcb.fNull=FALSE;dcb.fErrorChar=FALSE;dcb.fTXContinueOnXoff=TRUE;
        COMMTIMEOUTS t{};t.ReadIntervalTimeout=MAXDWORD;t.ReadTotalTimeoutConstant=20;
        t.WriteTotalTimeoutConstant=250;
        if (!ok || !SetCommState(m_handle,&dcb) || !SetCommTimeouts(m_handle,&t) ||
            !SetupComm(m_handle,8192,1024) || !PurgeComm(m_handle,PURGE_RXCLEAR|PURGE_TXCLEAR)) {
            error=Error(L"COM 115200/8N1 설정 실패");Close();return false;
        }
        return true; // DTR may reset an Arduino; only explicit user Connect opens it.
    }
    bool Read(char* b,size_t n,size_t& received,CString& error) override {
        DWORD count=0;
        if (!ReadFile(m_handle,b,static_cast<DWORD>(n),&count,nullptr)) {error=Error(L"COM 수신 실패");return false;}
        received=count;return true;
    }
    bool Write(const std::string& bytes,CString& error) override {
        DWORD count=0;
        if (!WriteFile(m_handle,bytes.data(),static_cast<DWORD>(bytes.size()),&count,nullptr) || count!=bytes.size()) {
            error=Error(L"COM 송신 실패 또는 부분 송신");return false;
        }
        return true; // OS write, not MCU acknowledgement or physical completion.
    }
    void Close() override {
        if(m_handle!=INVALID_HANDLE_VALUE) {CloseHandle(m_handle);m_handle=INVALID_HANDLE_VALUE;}
    }
    ~Win32SerialChannel() override {Close();}
};
}
CSerialManager::CSerialManager(std::unique_ptr<ISerialChannel> channel)
    :m_channel(channel?std::move(channel):std::make_unique<Win32SerialChannel>()) {}
CSerialManager::~CSerialManager(){Disconnect();}
bool CSerialManager::Connect(const CString& port,unsigned baud) {
    Disconnect();
    CString error;
    if(!m_channel->Open(port,baud,error)) {
        m_channel->Close();std::lock_guard<std::mutex> lock(m_mutex);m_lastError=error;return false;
    }
    m_quit=false;m_connected=true;++m_generation;m_framingErrors=0;
    {std::lock_guard<std::mutex> lock(m_mutex);m_lastError.Empty();}
    try {m_worker=std::thread(&CSerialManager::Run,this,m_generation.load());}
    catch(...) {m_connected=false;m_channel->Close();std::lock_guard<std::mutex> lock(m_mutex);
        m_lastError=L"Serial 작업 스레드 시작 실패";return false;}
    return true;
}
void CSerialManager::Disconnect() {
    m_quit=true;m_connected=false;
    if(m_worker.joinable())m_worker.join();
    m_channel->Close();m_framer.Reset();++m_generation;
    std::lock_guard<std::mutex> lock(m_mutex);
    m_queries.clear();m_events.clear();m_stopQueued=false;m_resultStopLatched=false;
    m_resultContext={};m_resultLine.clear();
}
bool CSerialManager::IsConnected() const{return m_connected;}
CString CSerialManager::LastError() const {std::lock_guard<std::mutex> lock(m_mutex);return m_lastError;}
bool CSerialManager::SendLine(const CString& input) {
    if(input==L"STOP"||input==L"!")return SendPriorityStop();
    std::lock_guard<std::mutex> lock(m_mutex);
    if(!m_connected){m_lastError=L"COM 미연결";return false;}
    if(input!=L"STATUS" && input!=L"HELP"){m_lastError=L"1단계 허용 명령: STATUS / HELP / STOP";return false;}
    const std::string query=input==L"STATUS"?"STATUS\n":"HELP\n";
    if(m_queries.size()>=8){m_lastError=L"Serial 조회 대기열 초과";return false;}
    // Polling must not flood the single writer or delay a STOP.
    if(std::find(m_queries.begin(),m_queries.end(),query)==m_queries.end())m_queries.push_back(query);
    return true;
}
bool CSerialManager::SendPriorityStop() {
    std::lock_guard<std::mutex> lock(m_mutex);
    if(!m_connected){m_lastError=L"COM 미연결: 정지 송신 불가";return false;}
    m_queries.clear();m_stopQueued=true;m_resultStopLatched=true;
    m_resultContext={};m_resultLine.clear();return true;
}
void CSerialManager::ArmInspection(const MegaRequestContext& context){
    std::lock_guard<std::mutex> lock(m_mutex);
    if(!context.valid){m_resultContext={};m_resultLine.clear();return;}
    if(m_connected&&!m_resultStopLatched&&context.connection==m_generation){m_resultContext=context;m_resultLine.clear();}
}
bool CSerialManager::SendInspectionResult(const MegaRequestContext& c,const std::string& line){
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto& a=m_resultContext;
    if(!m_connected||m_resultStopLatched||m_stopQueued||!c.valid||!a.valid||c.connection!=m_generation||
       c.connection!=a.connection||c.session!=a.session||c.passage!=a.passage||c.request!=a.request||c.view!=a.view||
       !m_resultLine.empty()||c.session.empty()||c.session.size()>31||
       c.session.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-")!=std::string::npos)return false;
    std::istringstream in(line);std::vector<std::string> words;std::string word;
    while(in>>word)words.push_back(word);
    if(line.find_first_of("\r\n")!=std::string::npos||words.size()<4||words[1]!=c.session||
       words[2]!=std::to_string(c.passage)||words[3]!=std::to_string(c.request))return false;
    const auto verdict=[](const std::string& v){return v=="PASS"||v=="DEFECT"||v=="HOLD";};
    bool allowed=words[0]=="INSPECT_ERROR"&&words.size()==4;
    if(words.size()==6&&verdict(words[5])){
       if(c.view=="TOP"&&words[0]=="TOP_RESULT")allowed=words[4]=="CAMERA_MODULE"||words[4]=="MCP3008"||(words[4]=="UNKNOWN"&&words[5]=="HOLD");
       if(c.view=="SIDE_LEFT_RIGHT"&&words[0]=="SIDE_RESULT")allowed=verdict(words[4]);
    }
    if(!allowed)return false;m_resultLine=line+"\n";return true;
}
std::vector<SerialEvent> CSerialManager::DrainEvents() {
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<SerialEvent> out(m_events.begin(),m_events.end());m_events.clear();return out;
}
SerialFrames CSerialManager::FrameReceivedBytes(const char* bytes,size_t count) {
    // Sole worker owns the framer while connected. Public seam remains usable offline.
    if(m_connected && std::this_thread::get_id()!=m_worker.get_id())return {};
    auto frames=m_framer.Append(bytes,count);
    m_framingErrors+=frames.oversizedLines+frames.droppedLines;return frames;
}
void CSerialManager::Push(SerialEvent event) {
    std::lock_guard<std::mutex> lock(m_mutex);
    if(m_events.size()>=512) {
        m_events.clear();m_connected=false;m_quit=true;
        m_lastError=L"Serial 수신 대기열 초과: 연결 상태 무효";
        event={SerialEvent::Kind::Error,event.generation,event.sequence,"EVENT_QUEUE_OVERFLOW"};
    }
    m_events.push_back(std::move(event));
}
void CSerialManager::Fail(const CString& error,std::uint64_t generation) {
    {std::lock_guard<std::mutex> lock(m_mutex);m_lastError=error;}
    m_connected=false;m_quit=true;Push({SerialEvent::Kind::Error,generation,0,"SERIAL_IO_FAILED"});
}
void CSerialManager::Run(std::uint64_t generation) {
    std::uint64_t sequence=0;
    try {
        while(!m_quit) {
            std::string output;bool resultWritten=false,resultFailed=false;CString resultError;
            {
                std::lock_guard<std::mutex> lock(m_mutex);
                if(m_stopQueued){output="!\n";m_stopQueued=false;}
                else if(!m_resultLine.empty()){
                    // Linearize a result write against STOP under the same lock.
                    // An already-started OS write cannot be retracted; STOP then
                    // wins the next write. New results cannot follow its latch.
                    output=std::move(m_resultLine);m_resultLine.clear();m_resultContext={};
                    if(!m_resultStopLatched){resultWritten=true;resultFailed=!m_channel->Write(output,resultError);}
                    else output.clear();
                }
                else if(!m_queries.empty()){output=m_queries.front();m_queries.pop_front();}
            }
            CString error;
            if(resultFailed){Fail(resultError,generation);break;}
            if(!output.empty()) {
                if(!resultWritten&&!m_channel->Write(output,error)){Fail(error,generation);break;}
                output.pop_back();Push({SerialEvent::Kind::Written,generation,++sequence,output});
            }
            if(m_quit)break;
            char buffer[512];size_t count=0;
            if(!m_channel->Read(buffer,sizeof(buffer),count,error)){Fail(error,generation);break;}
            // Called directly here: avoids a race reading m_worker during thread startup.
            const auto frames=m_framer.Append(buffer,count);
            m_framingErrors+=frames.oversizedLines+frames.droppedLines;
            if(frames.oversizedLines||frames.droppedLines) {Fail(L"Serial 줄 제한 초과: 상태 무효",generation);break;}
            for(const auto& line:frames.lines){
                const auto message=ParseMegaBenchLine(line);
                {std::lock_guard<std::mutex> lock(m_mutex);
                    if(m_resultContext.valid){
                        const auto& c=m_resultContext;std::uint32_t p=0,r=0;
                        const bool terminal=message.kind==MegaMessageKind::Boot||message.kind==MegaMessageKind::Halt;
                        const bool state=message.kind==MegaMessageKind::Status||message.kind==MegaMessageKind::State;
                        const auto expected=c.view=="TOP"?"WAIT_TOP_RESULT":"WAIT_SIDE_RESULT";
                        if(terminal||(state&&(!message.valid||message.Get("SESSION")!=c.session||
                            !message.UInt("PASSAGE",p)||p!=c.passage||message.Get("STATE")!=expected||
                            (message.kind==MegaMessageKind::Status&&(!message.UInt("REQUEST",r)||r!=c.request))))){m_resultContext={};m_resultLine.clear();}
                    }
                }
                Push({SerialEvent::Kind::Line,generation,++sequence,line});
            }
        }
    } catch(...) {Fail(L"Serial 작업 스레드 오류",generation);}
    m_channel->Close(); // Failed IO must release COM even before an explicit reconnect.
    m_connected=false;
}
