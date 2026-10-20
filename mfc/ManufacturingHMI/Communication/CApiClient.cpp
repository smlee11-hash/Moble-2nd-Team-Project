#include "pch.h"
#include "CApiClient.h"

void CApiClient::SetBaseUrl(const CString& url) { m_baseUrl = url; }
const CString& CApiClient::BaseUrl() const { return m_baseUrl; }
ApiResponse CApiClient::Unavailable() const
{
    ApiResponse response;
    response.error = L"실제 HTTP 클라이언트 미구현 · API 경로/필드 합의 후 비동기 연결 필요";
    return response;
}
ApiResponse CApiClient::CheckHealth() { return Unavailable(); }
ApiResponse CApiClient::Get(const CString&) { return Unavailable(); }
ApiResponse CApiClient::Post(const CString&, const CString&) { return Unavailable(); }
