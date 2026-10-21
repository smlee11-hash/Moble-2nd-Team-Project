#pragma once
#include <afxstr.h>
#include "../Communication/CMegaBenchProtocol.h"

// MCU report snapshot. Output values do not prove physical motion or discharge.
struct MachineStatus
{
    // Stage-1 serial observations are independent of server inspection IDs.
    std::uint64_t serialGeneration = 0;
    ULONGLONG lastSerialTick = 0;
    ULONGLONG lastTopSensorTick = 0, lastSideSensorTick = 0;
    CString reportedMcuState, mcuSession, mcuView;
    std::uint32_t mcuPassage = 0, mcuRequest = 0, lastInspectionRequest = 0;
    MegaRequestContext requestContext;
    bool stopRequested = false, stopWritten = false;
    bool connected = false;
    bool fresh = false;
    // Each known flag is set only by an explicit sensor value in an MCU report.
    // False by default means unknown, never a received "not detected" value.
    bool topIrKnown = false;
    bool topIr = false;
    bool sideIrKnown = false;
    bool sideIr = false; // One shared position sensor for LEFT/RIGHT inspection.
    bool inspectionBusy = false;
    CString mode = L"UNKNOWN";
    CString state = L"UNKNOWN";
    CString processStep = L"UNKNOWN";
    CString mainConveyor = L"UNKNOWN";
    CString subConveyor = L"UNKNOWN";
    CString servoState = L"UNKNOWN";
    CString inspectionId;
    // MCU-reported route acknowledgement is distinct from the AI target route.
    // Empty values mean no matching route report, not successful discharge.
    CString acceptedRouteCode;
    CString routeInspectionId;
    CString lastReceived;
    CString faultMessage;
    int faultCode = 0;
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
