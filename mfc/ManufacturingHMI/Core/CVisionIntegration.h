#pragma once
#include "CDataManager.h"
#include "../Communication/CSerialManager.h"
#include "IntegrationPipeline.h"
#include <future>

// UI-thread adapter. Vision and HTTP execute on separate workers; no COM owner.
class CVisionIntegration {
public:
    using Clock = std::function<ULONGLONG()>;
    CVisionIntegration(CDataManager&,CSerialManager&,Clock clock={});
    ~CVisionIntegration();
    void Pump();
    void Cancel();
private:
    CDataManager& m_data;
    CSerialManager& m_serial;
    Clock m_clock;
    std::unique_ptr<integration::AsyncWorker> m_worker;
    integration::RequestGate m_gate;
    bool m_cancelled=false,m_api=false,m_validateOnly=true;
    std::uint64_t m_lastConnection=0,m_sequence=0;
    std::wstring m_url;
    std::filesystem::path m_outbox;
    std::future<integration::UploadReceipt> m_upload;
    std::string m_uploadInspectionId;
    std::deque<std::shared_ptr<const integration::Upload>> m_uploadQueue;
    MegaRequestContext m_activeContext;
    ULONGLONG m_deadlineTick=0;
    void Pending(const MegaRequestContext&);
    void SetCurrent(const MegaRequestContext&,std::shared_ptr<const ApiInspectionSnapshot>,const CString&,const CString&);
    void Publish(const integration::Reply&);
};
