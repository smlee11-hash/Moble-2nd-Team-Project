#pragma once
#include "../Models/MachineStatus.h"
#include "../Models/InspectionResult.h"
#include "../Models/QualityAlert.h"
#include "../Models/JobRecipe.h"
#include "../Models/CameraFrame.h"
#include "../Models/ApiInspection.h"
#include "../Models/CurrentInspection.h"
#include "COperatorManagement.h"
#include <array>
#include <deque>
#include <vector>

CString RouteLabel(const CString&);
CString ResultLabel(const CString&);
CString ProcessLabel(const CString&);
CString NowText();
bool InspectionComplete(const InspectionResult&);
CString InspectionDisplayResult(const InspectionResult&);

// UI-thread-owned snapshot store. Real HTTP/serial workers must post validated
// messages to the UI thread rather than mutate this object concurrently.
class CDataManager
{
public:
    explicit CDataManager(bool demoFixture = false);

    MachineStatus machine;
    std::vector<InspectionResult> inspections;
    std::vector<QualityAlert> alerts;
    JobRecipe job;
    COperatorManagement operations;
    CurrentInspectionState currentInspection;
    // UI-thread ownership switch. The PC adapter and callback worker are exclusive.
    bool pcInspectionOwner = false;
    ProductionSummary production;
    std::deque<CString> events;
    bool apiConnected = false;
    bool simulation = false;
    bool productionReceived = false;
    bool qualityReceived = false;
    int selectedInspection = 0;
    int selectedAlert = 0;
    CString draftRecipeId;
    CString serverBaseUrl; // Loaded from the operator's saved connection setting.
    CString userWebBaseUrl; // Flask user web is a separate, currently unconfigured address.
    std::shared_ptr<const ApiInspectionSnapshot> apiInspection;
    // Local inspection evidence remains separate from DB query snapshots.
    std::shared_ptr<const ApiInspectionSnapshot> liveVision;
    bool liveVisionStale=false;
    std::uint64_t liveVisionSequence=0;
    CString liveStorageText;
    bool apiPolling = false, apiRequestBusy = false, apiInspectionStale = false;
    CString apiHealthText = L"미연결", apiReadError, apiResultText, apiLastResultAt;
    std::uint64_t apiGeneration = 0, apiRequestSequence = 0, apiInspectionSequence = 0;
    CString previewProductType = L"MCP3008"; // UI preview, never an applied recipe.

    void Log(const CString&);
    const InspectionResult* SelectedInspection() const;
    // Inspections are newest first. Only validated final server dispositions
    // PASS/DEFECT/HOLD qualify; the MCU's in-progress inspectionId is unrelated.
    const InspectionResult* LastConfirmedInspection() const;
    CString DisplayProductType() const;
    CString StartBlockedReason(bool commandPending = false) const;
    // UI-thread-only handoff seams. A frame has no production/DB/MCU side effects.
    bool PublishCameraFrame(const CameraFrameSnapshot& frame);
    const CameraFrameSnapshot* Camera(const CString& channel) const;
    // A demo frame must never make physical camera health look connected.
    bool CameraFresh(const CString& channel, ULONGLONG nowTick,
        ULONGLONG maxAgeMs = 2000) const;
    void DisconnectCamera(const CString& channel);
    const QualityAlert* SelectedAlert() const;
    bool CanChangeJob() const;
    bool HasPendingCommand() const { return m_commandPending; }
    bool StartDemoJob();
    bool FinishDemoJob();
    bool ApplyDemoRecipe(const CString&);
    bool AcknowledgeDemoAlert(int);
    bool SaveDemoAction(int, const CString&);
    void SetMcuConnected(bool); // Existing demo-only path.
    void SetSerialLink(bool connected, std::uint64_t generation);
    void ApplyMegaMessage(const MegaMessage&, std::uint64_t generation, ULONGLONG now);
    void ExpireSerialStatus(ULONGLONG now);
    void MarkSerialStopRequested();
    void MarkSerialStopWritten();
    bool CanRequestStop() const { return machine.connected; }
    void SetApiConnected(bool);
    // UI requests spanning either connection can cancel on a link bounce.
    // Pending MCU commands continue to use their separate MCU-only epoch.
    unsigned ConnectivityGeneration() const { return m_connectivityGeneration; }

private:
    friend class CCommandManager;
    bool m_commandPending = false;
    unsigned m_connectionEpoch = 0;
    unsigned m_connectivityGeneration = 0;
    unsigned m_jobSequence = 1;
    std::array<CameraFrameSnapshot, 3> m_cameras;
    bool CheckDemoApi(const CString& operation);
};
