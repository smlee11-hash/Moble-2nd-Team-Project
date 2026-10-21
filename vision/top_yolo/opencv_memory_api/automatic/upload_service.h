#pragma once
#include "outbox.h"
#include "http_result_client.h"
class UploadService {
public:
    UploadService(std::filesystem::path root,HttpOptions options);
    SendResult submit(const CycleResult&);
    // 재시작 복원은 카메라/Arduino와 무관하게 원래 요청만 전송한다.
    SendResult replay();
private:
    SendResult deliver(const std::filesystem::path&,const FrozenSubmission&);
    Outbox box_;
    HttpResultClient http_;
    bool validation_;
    std::optional<FrozenSubmission> frozen_;
    std::filesystem::path path_;
};
