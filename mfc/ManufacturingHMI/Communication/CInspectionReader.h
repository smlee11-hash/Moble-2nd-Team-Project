#pragma once
#include "../Models/ApiInspection.h"
#include <atomic>
#include <condition_variable>
#include <deque>
#include <mutex>
#include <thread>

// Owns one persistent worker. Events are immutable; only the UI consumes them.
class CInspectionReader
{
public:
    CInspectionReader() = default;
    ~CInspectionReader();
    CInspectionReader(const CInspectionReader&) = delete;
    CInspectionReader& operator=(const CInspectionReader&) = delete;
    // Existing UI keeps latest polling; storage receipts can select one DB passage.
    static constexpr const wchar_t* LatestPath = L"/api/v1/mfc/inspections/latest";
    std::uint64_t Start(const CString& base);
    std::uint64_t Start(const CString& base, std::int64_t passageId);
    std::uint64_t Stop();
    bool TryPop(ApiReadEvent& event);
    bool IsBusy() const { return m_busy.load(); }
private:
    struct RequestConfig
    {
        CString base;
        std::uint64_t generation = 0;
        std::shared_ptr<std::atomic_bool> cancelled;
        std::int64_t passageId = 0; // Zero is internal latest mode, not a valid explicit ID.
    };
    mutable std::mutex m_mutex;
    std::condition_variable m_wake;
    std::thread m_worker;
    std::deque<ApiReadEvent> m_inbox;
    RequestConfig m_config;
    bool m_enabled = false, m_terminate = false;
    std::uint64_t m_generation = 0, m_sequence = 0;
    std::atomic_bool m_busy{false};
    std::uint64_t StartRequest(const CString& base, std::int64_t passageId);
    void Run();
    void ReadCycle(const RequestConfig& config, std::uint64_t sequence);
    void Emit(const RequestConfig& config, ApiReadEvent event);
};
