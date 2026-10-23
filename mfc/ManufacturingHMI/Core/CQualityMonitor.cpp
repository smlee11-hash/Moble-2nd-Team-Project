#include "pch.h"
#include "CQualityMonitor.h"
#include <algorithm>
#include <chrono>

namespace
{
    constexpr std::uint64_t MinimumCount = 100;
    constexpr std::uint64_t WindowSeconds = 60 * 60;
    constexpr std::uint64_t MaxWindowEndAgeSeconds = 60;
    constexpr ULONGLONG MaxReceiveAgeMs = 5000;
    constexpr std::size_t MaxRecords = 100;

    std::uint64_t UtcNow()
    {
        return static_cast<std::uint64_t>(std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()).count());
    }

    // Compare defect/valid with percent/100 without overflow or floating-point
    // rounding at the exact 3% and 5% boundaries, even at UINT64_MAX.
    bool AtLeastPercent(std::uint64_t defect, std::uint64_t valid, unsigned percent)
    {
        const auto threshold = (valid / 100) * percent
            + ((valid % 100) * percent + 99) / 100;
        return defect >= threshold;
    }

    QualityLevel Level(std::uint64_t defects, std::uint64_t valid)
    {
        if (valid < MinimumCount) return QualityLevel::Collecting;
        if (AtLeastPercent(defects, valid, 5)) return QualityLevel::InspectionRequested;
        if (AtLeastPercent(defects, valid, 3)) return QualityLevel::Caution;
        return QualityLevel::Normal;
    }

    unsigned Severity(QualityLevel level)
    {
        if (level == QualityLevel::InspectionRequested) return 2;
        if (level == QualityLevel::Caution) return 1;
        return 0;
    }
}

CQualityMonitor::CQualityMonitor()
{
    m_cards[0].code = L"MCP_LABEL_MISSING"; m_cards[0].label = L"라벨 누락";
    m_cards[1].code = L"MCP_PIN_MISSING"; m_cards[1].label = L"핀 누락";
    m_cards[2].code = L"CAM_LENS_MISSING"; m_cards[2].label = L"렌즈 누락";
}

void CQualityMonitor::ClearDisplay()
{
    m_hasSummary = false;
    m_pending.clear();
    for (auto& card : m_cards)
    {
        card.validCount = card.defectCount = 0;
        card.rate = 0;
        card.level = QualityLevel::Unavailable;
    }
}

void CQualityMonitor::SetSourceConnection(bool connected, std::uint64_t generation)
{
    if (!generation || generation < m_generation) return;
    if (generation == m_generation)
    {
        // An old health callback cannot reopen a generation already invalidated.
        if (!connected) MarkUnavailable();
        return;
    }
    m_generation = generation;
    m_sequence = 0;
    m_receivedTick = 0;
    m_connected = connected;
    ClearDisplay();
}

void CQualityMonitor::MarkUnavailable()
{
    m_connected = false;
    ClearDisplay();
    // Preserve episode suppression and local records across a temporary outage.
}

void CQualityMonitor::Expire(ULONGLONG now, ULONGLONG maxAgeMs)
{
    if (m_hasSummary && (now < m_receivedTick || now - m_receivedTick > maxAgeMs))
        ClearDisplay();
}

bool CQualityMonitor::Publish(const QualitySummary& summary, ULONGLONG now,
    CString& error, std::uint64_t nowUtcSeconds)
{
    error.Empty();
    auto reject = [&error](LPCWSTR message) { error = message; return false; };
    if (!m_connected || !m_generation)
        return reject(L"품질 집계 미연결");
    if (summary.source != QualitySource::ActualAggregate)
        return reject(L"실제 품질 집계가 아님");
    if (summary.connectionGeneration != m_generation || !summary.sequence || summary.sequence <= m_sequence)
        return reject(L"이전 품질 집계 응답");
    if (summary.receivedTick > now || now - summary.receivedTick > MaxReceiveAgeMs
        || (m_sequence && summary.receivedTick < m_receivedTick))
        return reject(L"품질 집계 수신 시각 만료");
    if (summary.windowMinutes != 60 || !summary.windowStartUtcSeconds
        || summary.windowEndUtcSeconds < summary.windowStartUtcSeconds
        || summary.windowEndUtcSeconds - summary.windowStartUtcSeconds != WindowSeconds)
        return reject(L"최근 60분 집계 구간 불일치");
    if (!nowUtcSeconds) nowUtcSeconds = UtcNow();
    if ((summary.windowEndUtcSeconds > nowUtcSeconds
            && summary.windowEndUtcSeconds - nowUtcSeconds > 5)
        || (summary.windowEndUtcSeconds <= nowUtcSeconds
            && nowUtcSeconds - summary.windowEndUtcSeconds > MaxWindowEndAgeSeconds))
        return reject(L"품질 집계 구간 시각 만료");
    if (summary.types.size() != m_cards.size())
        return reject(L"품질 집계 유형 누락 또는 중복");

    auto next = m_cards;
    std::array<bool, 3> found{};
    for (const auto& count : summary.types)
    {
        const auto item = std::find_if(next.begin(), next.end(), [&count](const QualityCard& card) {
            return card.code == count.code;
        });
        if (item == next.end()) return reject(L"알 수 없는 품질 집계 유형");
        const auto index = static_cast<std::size_t>(item - next.begin());
        if (found[index]) return reject(L"품질 집계 유형 중복");
        if (count.defectCount > count.validCount) return reject(L"불량 수량이 유효 검사 수량을 초과");
        found[index] = true;
        item->validCount = count.validCount;
        item->defectCount = count.defectCount;
        item->rate = count.validCount
            ? static_cast<double>(static_cast<long double>(count.defectCount) * 100.0L / count.validCount) : 0.0;
        item->level = Level(count.defectCount, count.validCount);
    }

    // Commit atomically only after every type and its own denominator validates.
    m_cards = next;
    m_sequence = summary.sequence;
    m_receivedTick = summary.receivedTick;
    m_hasSummary = true;
    for (std::size_t i = 0; i < m_cards.size(); ++i) UpdateNotice(i, now);
    return true;
}

void CQualityMonitor::RemovePending(const CString& code)
{
    m_pending.erase(std::remove_if(m_pending.begin(), m_pending.end(), [&code](const QualityNotice& notice) {
        return notice.code == code;
    }), m_pending.end());
}

void CQualityMonitor::UpdateNotice(std::size_t index, ULONGLONG now)
{
    const auto& card = m_cards[index];
    const auto severity = Severity(card.level);
    // Pending notices always reflect the latest level; normal/collecting cannot
    // leave an obsolete high-severity popup queued behind another dialog.
    const auto pending = std::find_if(m_pending.begin(), m_pending.end(), [&card](const QualityNotice& notice) {
        return notice.code == card.code;
    });
    if (pending != m_pending.end() && pending->level != card.level) RemovePending(card.code);

    if (card.level == QualityLevel::Normal)
    {
        m_episodeHighest[index] = 0;
        for (auto& record : m_records)
            if (record.code == card.code && !record.recovered)
            {
                record.recovered = true;
                record.recoveredTick = now;
            }
        return;
    }
    if (!severity || severity <= m_episodeHighest[index])
    {
        // Refresh still-queued values without opening a second notification.
        for (auto& notice : m_pending)
            if (notice.code == card.code)
            {
                notice.validCount = card.validCount;
                notice.defectCount = card.defectCount;
                notice.rate = card.rate;
            }
        return;
    }

    m_episodeHighest[index] = severity;
    for (auto& record : m_records)
        if (record.code == card.code && !record.recovered) record.superseded = true;
    RemovePending(card.code);
    QualityNotice notice;
    notice.id = m_nextNoticeId++;
    notice.code = card.code;
    notice.label = card.label;
    notice.level = card.level;
    notice.validCount = card.validCount;
    notice.defectCount = card.defectCount;
    notice.rate = card.rate;
    notice.createdTick = now;
    m_pending.push_back(notice); // At most one queued notice per three types.
    m_records.push_back(notice);
    while (m_records.size() > MaxRecords) m_records.pop_front();
}

bool CQualityMonitor::TryPop(QualityNotice& notice)
{
    if (!m_connected || !m_hasSummary) return false;
    while (!m_pending.empty())
    {
        auto next = m_pending.front();
        m_pending.pop_front();
        const auto record = std::find_if(m_records.begin(), m_records.end(), [&next](const QualityNotice& entry) {
            return entry.id == next.id;
        });
        const auto card = std::find_if(m_cards.begin(), m_cards.end(), [&next](const QualityCard& entry) {
            return entry.code == next.code;
        });
        if (record != m_records.end() && !record->acknowledged && !record->recovered
            && !record->superseded && card != m_cards.end() && card->level == next.level)
        {
            notice = next;
            return true;
        }
    }
    return false;
}

unsigned CQualityMonitor::UnreadCount() const
{
    return static_cast<unsigned>(std::count_if(m_records.begin(), m_records.end(),
        [](const QualityNotice& notice) { return !notice.acknowledged; }));
}

bool CQualityMonitor::Acknowledge(std::uint64_t id)
{
    const auto record = std::find_if(m_records.begin(), m_records.end(), [id](const QualityNotice& entry) {
        return entry.id == id;
    });
    if (record == m_records.end()) return false;
    record->acknowledged = true;
    m_pending.erase(std::remove_if(m_pending.begin(), m_pending.end(), [id](const QualityNotice& entry) {
        return entry.id == id;
    }), m_pending.end());
    return true;
}
