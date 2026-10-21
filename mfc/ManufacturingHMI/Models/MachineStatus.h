#pragma once
#include <afxstr.h>
#include "../Communication/CMegaBenchProtocol.h"

// MCU report snapshot. Output values do not prove physical motion or discharge.
struct MachineStatus
{
    // Stage-1 serial observations; never a DB identity or physical exit proof.
    std::uint64_t serialGeneration = 0;
    ULONGLONG lastSerialTick = 0;
    CString reportedMcuState, mcuSession, mcuView;
    std::uint32_t mcuPassage = 0, mcuRequest = 0, lastInspectionRequest = 0;
    MegaRequestContext requestContext;
    bool sideIr = false, stopRequested = false, stopWritten = false;
    bool connected = false;
    bool fresh = false;
    bool topIr = false;
    bool inspectionBusy = false;
    CString mode = L"UNKNOWN";
    CString state = L"UNKNOWN";
    CString processStep = L"UNKNOWN";
    CString mainConveyor = L"UNKNOWN";
    CString subConveyor = L"UNKNOWN";
    CString servoState = L"UNKNOWN";
    CString sidePosition = L"NOT_ESTIMATED";
    CString inspectionId;
    // MCU-reported route acknowledgement is distinct from the AI target route.
    // Empty values mean no matching route report, not successful discharge.
    CString acceptedRouteCode;
    CString routeInspectionId;
    CString lastReceived;
    CString faultMessage;
    int faultCode = 0;
    unsigned sideElapsedMs = 0;
    unsigned sideTargetMs = 0; // No approved timing parameter has been received.
};

struct CommandResult
{
    CString id;
    CString command;
    CString argument;
    CString phase = L"IDLE";
    CString ackText = L"대기 중인 명령 없음";
    CString statusText = L"후속 상태 없음";
    CString reason;
};
