#include "pch.h"
#include "CInspectionReader.h"
#include "CApiClient.h"
#include "CInspectionParser.h"
#include <chrono>
#include <stdexcept>

CInspectionReader::~CInspectionReader()
{
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        m_terminate = true; m_enabled = false;
        if (m_config.cancelled) m_config.cancelled->store(true);
        m_inbox.clear();
    }
    m_wake.notify_all();
    if (m_worker.joinable()) m_worker.join();
}

std::uint64_t CInspectionReader::Start(const CString& base)
{
    return StartRequest(base, 0);
}

std::uint64_t CInspectionReader::Start(const CString& base, std::int64_t passageId)
{
    if (passageId <= 0) throw std::invalid_argument("DB passage ID must be positive");
    return StartRequest(base, passageId);
}

std::uint64_t CInspectionReader::StartRequest(const CString& base, std::int64_t passageId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_config.cancelled) m_config.cancelled->store(true);
    m_config = {base, ++m_generation, std::make_shared<std::atomic_bool>(false), passageId};
    m_enabled = true; m_inbox.clear();
    if (!m_worker.joinable()) m_worker = std::thread(&CInspectionReader::Run, this);
    m_wake.notify_all();
    return m_generation;
}

std::uint64_t CInspectionReader::Stop()
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_config.cancelled) m_config.cancelled->store(true);
    m_enabled = false; m_inbox.clear(); ++m_generation;
    m_wake.notify_all();
    return m_generation;
}

bool CInspectionReader::TryPop(ApiReadEvent& event)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (m_inbox.empty()) return false;
    event = std::move(m_inbox.front()); m_inbox.pop_front(); return true;
}

void CInspectionReader::Emit(const RequestConfig& config, ApiReadEvent event)
{
    if (config.cancelled->load()) return;
    std::lock_guard<std::mutex> lock(m_mutex);
    if (!m_enabled || m_terminate || m_generation != config.generation) return;
    event.generation = config.generation;
    // A UI that is temporarily busy only needs the latest cycle, never a backlog.
    if (!m_inbox.empty() && m_inbox.back().requestSequence != event.requestSequence) m_inbox.clear();
    m_inbox.push_back(std::move(event));
}

void CInspectionReader::Run()
{
    std::unique_lock<std::mutex> lock(m_mutex);
    while (!m_terminate)
    {
        m_wake.wait(lock, [&] { return m_terminate || m_enabled; });
        if (m_terminate) break;
        const RequestConfig config = m_config;
        const auto sequence = ++m_sequence;
        m_busy.store(true);
        lock.unlock();
        try { ReadCycle(config, sequence); }
        catch (...)
        {
            ApiReadEvent event; event.requestSequence = sequence;
            event.error = L"검사 결과 수신 중 내부 오류 · 최신 정보 확인 불가";
            Emit(config, std::move(event));
        }
        m_busy.store(false);
        lock.lock();
        m_wake.wait_for(lock, std::chrono::seconds(1), [&] {
            return m_terminate || !m_enabled || m_generation != config.generation;
        });
    }
    m_busy.store(false);
}

void CInspectionReader::ReadCycle(const RequestConfig& config, std::uint64_t sequence)
{
    CApiClient client; client.SetBaseUrl(config.base);
    const auto eventFor = [&](ApiReadEvent::Kind kind, const ApiResponse& response)
    {
        ApiReadEvent event; event.kind = kind; event.requestSequence = sequence;
        event.success = response.success; event.httpStatus = response.statusCode;
        event.error = response.error; return event;
    };
    const auto health = client.CheckHealth(config.cancelled.get());
    Emit(config, eventFor(ApiReadEvent::Kind::Health, health));
    if (!health.success || config.cancelled->load()) return;
    CString path(LatestPath);
    if (config.passageId) path.Format(L"/api/v1/mfc/inspections/%lld", static_cast<long long>(config.passageId));
    const auto response = client.Get(path, config.cancelled.get());
    if (config.cancelled->load()) return;
    if (!response.success)
    {
        // Only the backend's explicit empty-DB code is a normal empty result.
        // Other 404 responses still indicate a bad route or failed lookup.
        if (!config.passageId && response.statusCode == 404 && ApiServerErrorCode(response.body) == L"NO_INSPECTIONS")
            Emit(config, eventFor(ApiReadEvent::Kind::NoInspection, response));
        else Emit(config, eventFor(ApiReadEvent::Kind::Failure, response));
        return;
    }
    ApiInspectionSnapshot snapshot; CString error;
    if (!ParseInspectionJson(response.body, snapshot, error))
    {
        auto event = eventFor(ApiReadEvent::Kind::Failure, response);
        event.success = false; event.error = L"검사 응답 형식 오류 · " + error;
        Emit(config, std::move(event)); return;
    }
    if (snapshot.dataSource != L"DATABASE" || !snapshot.passageId)
    {
        auto event = eventFor(ApiReadEvent::Kind::Failure, response);
        event.success = false; event.error = L"실제 검사 응답이 아닙니다. DATABASE와 회차 번호를 확인해 주세요.";
        Emit(config, std::move(event)); return;
    }
    // Reject a wrong record before publishing it or downloading its images.
    if (config.passageId && *snapshot.passageId != config.passageId)
    {
        auto event = eventFor(ApiReadEvent::Kind::Failure, response);
        event.success = false; event.error = L"요청 회차와 응답 회차 불일치 · 결과와 이미지를 적용하지 않습니다.";
        Emit(config, std::move(event)); return;
    }
    for (auto& camera : snapshot.cameras)
    {
        camera.imageBytes.reset(); camera.imageError.Empty();
        if (camera.status == L"NOT_REQUIRED") camera.imageState = L"NOT_REQUIRED";
        else if (camera.status == L"PENDING") camera.imageState = L"WAITING";
        else if (camera.status == L"ERROR") { camera.imageState = L"ERROR"; camera.imageError = camera.reason; }
        else if (camera.imageUrl.IsEmpty()) camera.imageState = L"NONE";
        else camera.imageState = L"WAITING";
    }
    auto inspection = eventFor(ApiReadEvent::Kind::Inspection, response);
    inspection.inspection = std::make_shared<const ApiInspectionSnapshot>(snapshot);
    Emit(config, std::move(inspection)); // UI clears previous images before any download finishes.
    for (auto& camera : snapshot.cameras)
    {
        if (config.cancelled->load()) return;
        if (camera.imageUrl.IsEmpty() || camera.status == L"PENDING" || camera.status == L"NOT_REQUIRED" || camera.status == L"ERROR") continue;
        auto image = client.GetBinary(camera.imageUrl, config.cancelled.get());
        if (config.cancelled->load()) return;
        if (image.success)
        {
            camera.imageState = L"READY";
            camera.imageBytes = std::make_shared<const std::vector<BYTE>>(std::move(image.bytes));
        }
        else
        {
            camera.imageState = image.statusCode == 404 ? L"MISSING" : L"ERROR";
            camera.imageError = image.statusCode == 404 ? CString(L"이미지 없음 (HTTP 404)") : image.error;
        }
    }
    auto images = eventFor(ApiReadEvent::Kind::Images, response);
    images.inspection = std::make_shared<const ApiInspectionSnapshot>(std::move(snapshot));
    Emit(config, std::move(images));
}
