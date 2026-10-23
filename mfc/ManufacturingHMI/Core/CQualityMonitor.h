#pragma once
#include "../Models/QualityStatus.h"
#include <array>
#include <deque>

// UI-thread-owned quality summary/notice state. No networking, machine commands,
// production counter, DB writes or implicit reset on acknowledgement.
class CQualityMonitor
{
public:
    CQualityMonitor();
    const std::array<QualityCard, 3>& Cards() const { return m_cards; }
    const std::deque<QualityNotice>& Records() const { return m_records; }
    // Opening/closing the history and rate recovery do not confirm unread notices.
    unsigned UnreadCount() const;
    bool SourceConnected() const { return m_connected; }
    bool HasSummary() const { return m_hasSummary; }

    // A separate aggregate-source connection, never inferred from API health.
    // Every reconnection uses a greater generation; stale callbacks are ignored.
    void SetSourceConnection(bool connected, std::uint64_t generation);
    bool Publish(const QualitySummary&, ULONGLONG now, CString& error,
        std::uint64_t nowUtcSeconds = 0);
    void MarkUnavailable();
    void Expire(ULONGLONG now, ULONGLONG maxAgeMs = 5000);
    bool TryPop(QualityNotice& notice);
    bool Acknowledge(std::uint64_t id);

private:
    std::array<QualityCard, 3> m_cards;
    std::array<unsigned, 3> m_episodeHighest{};
    std::deque<QualityNotice> m_pending, m_records;
    bool m_connected = false, m_hasSummary = false;
    std::uint64_t m_generation = 0, m_sequence = 0, m_nextNoticeId = 1;
    ULONGLONG m_receivedTick = 0;
    void ClearDisplay();
    void RemovePending(const CString& code);
    void UpdateNotice(std::size_t index, ULONGLONG now);
};

