#pragma once
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <map>
#include <string>
#include <vector>

namespace integration {
// A request lease mirrors the MCU context. This is not a second equipment FSM.
struct Request {
    std::uint64_t connection=0;
    std::string session,view;
    std::uint32_t passage=0,request=0;
    bool operator==(const Request& rhs) const;
};
struct Options {
    std::filesystem::path model_config;
    int work_order_id=0;
    bool live_cameras=false, camera_mapping_confirmed=false;
    int top_device=-1,left_device=-1,right_device=-1;
    std::filesystem::path top_file,left_file,right_file;
};
struct Upload {
    std::string inspection_id,request_id,metadata,boundary,body;
    std::map<std::string,std::vector<unsigned char>> images;
};
struct Reply {
    Request context;
    std::string inspection_id,command,error,product,top,left,right;
    bool completed=false;
    std::vector<unsigned char> top_png,left_png,right_png;
    std::vector<int> left_pins,right_pins;
    std::shared_ptr<const Upload> upload;
    std::string storage_note;
};
struct UploadReceipt { bool saved=false,validated=false,retryable=false; std::string reason,passage_id; };
UploadReceipt send_upload(const Upload&,const std::wstring& url,bool validate_only=true);
UploadReceipt persist_upload(const Upload&,const std::filesystem::path& outbox,const std::wstring& url,bool validate_only=true);

// Owns a single loaded ONNX model and camera objects. Use on one worker only.
// Frames are requested only for the view requested by the MCU.
class Engine {
public:
    explicit Engine(Options);
    ~Engine();
    Reply inspect(const Request&);
    void reset();
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};

// UI/transport lease gate: STOP, disconnect or timeout invalidates outstanding
// completion and any queued result. Never automatically starts equipment.
class RequestGate {
public:
    bool begin(const Request&,std::uint64_t now,std::uint64_t timeout_ms=25000);
    bool accept(const Request&,std::uint64_t now);
    void cancel();
    bool pending() const { return pending_; }
private:
    Request current_;
    std::uint64_t deadline_=0;
    bool pending_=false;
    std::vector<Request> seen_;
};

class AsyncWorker {
public:
    explicit AsyncWorker(Options);
    ~AsyncWorker();
    bool submit(const Request&);
    void cancel();
    std::vector<Reply> drain();
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
}
