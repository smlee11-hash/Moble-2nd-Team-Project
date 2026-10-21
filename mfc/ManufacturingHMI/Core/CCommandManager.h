#pragma once
#include "CDataManager.h"
#include "../Communication/CSerialManager.h"
#include <functional>

// Existing demo lifecycle plus restricted stage-1 serial command dispatch.
// The MCU remains responsible for authoritative sequencing and interlocks.
class CCommandManager
{
public:
    explicit CCommandManager(CDataManager& data);
    void SetSerialSender(std::function<bool(const CString&)> sender) { m_sender=std::move(sender); }
    void ObserveSerialEvent(const SerialEvent&);
    bool Submit(const CString& command, const CString& argument = L"");
    void Tick(ULONGLONG now);
    bool IsPending() const;
    const CommandResult& Last() const;

private:
    std::function<bool(const CString&)> m_sender;
    bool m_realStop=false, m_written=false;
    CDataManager& m_data;
    CommandResult m_last;
    unsigned m_sequence = 0;
    unsigned m_connectionEpoch = 0;
    ULONGLONG m_submittedAt = 0;
    ULONGLONG m_lastHeartbeat = 0;
    bool m_pending = false;
    bool m_acked = false;

    bool CheckRequest(const CString&, const CString&, CString& reason) const;
    void ApplySimulatedStatus();
    void Reject(const CString& reason);
    void Unknown(const CString& reason);
};
