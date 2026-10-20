#pragma once
#include <afxstr.h>

struct ApiResponse
{
    bool success = false;
    int statusCode = 0; // 0 = no HTTP response, never fabricated 200.
    CString body;
    CString error;
};

// HTTP adapter extension seam. Demo UI uses CDataManager simulation methods;
// it does not treat these stubs as successful network calls.
class CApiClient
{
public:
    void SetBaseUrl(const CString& url);
    const CString& BaseUrl() const;
    ApiResponse CheckHealth();
    ApiResponse Get(const CString& path);
    ApiResponse Post(const CString& path, const CString& jsonBody);

private:
    CString m_baseUrl = L"http://127.0.0.1:5000"; // Suggested local development URL only.
    ApiResponse Unavailable() const;
};
