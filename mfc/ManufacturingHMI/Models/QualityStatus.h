#pragma once
#include <afxstr.h>
#include <cstdint>
#include <vector>

// Internal handoff model for a future aggregate adapter, not an API/JSON contract.
// Counts must come from an authoritative recent-60-minute aggregate. Do not
// count latest-result polling, camera frames or DEMO records in this model.
enum class QualitySource { ActualAggregate, Demo };
enum class QualityLevel { Unavailable, Collecting, Normal, Caution, InspectionRequested };

struct QualityTypeCount
{
    CString code;
    std::uint64_t validCount = 0;  // Denominator valid for this defect type only.
    std::uint64_t defectCount = 0;
};

struct QualitySummary
{
    QualitySource source = QualitySource::Demo;
    std::uint64_t connectionGeneration = 0;
    std::uint64_t sequence = 0;
    ULONGLONG receivedTick = 0; // Local monotonic time stamped by the adapter.
    unsigned windowMinutes = 60;
    std::uint64_t windowStartUtcSeconds = 0;
    std::uint64_t windowEndUtcSeconds = 0;
    // Exactly one MCP_LABEL_MISSING, MCP_PIN_MISSING and CAM_LENS_MISSING.
    std::vector<QualityTypeCount> types;
};

struct QualityCard
{
    CString code, label;
    std::uint64_t validCount = 0, defectCount = 0;
    double rate = 0.0; // Display only; unavailable must be rendered as a dash.
    QualityLevel level = QualityLevel::Unavailable;
};

struct QualityNotice
{
    std::uint64_t id = 0;
    CString code, label;
    QualityLevel level = QualityLevel::Unavailable;
    std::uint64_t validCount = 0, defectCount = 0;
    double rate = 0.0;
    ULONGLONG createdTick = 0;
    bool acknowledged = false; // Local operator confirmation, not resolution.
    bool recovered = false;    // Later valid >=100 sample snapshot was normal.
    bool superseded = false;  // Replaced by a higher-severity notice.
    ULONGLONG recoveredTick = 0;
};

