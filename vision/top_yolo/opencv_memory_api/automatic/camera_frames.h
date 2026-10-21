#pragma once
#include "../side_inspection/app.h"
#include <memory>
// 각 카메라를 계속 읽고 최신 프레임만 메모리에 유지한다.
class CameraFrames {
public:
    explicit CameraFrames(const CameraSettings&);
    ~CameraFrames();
    cv::Mat fresh(int role);
private:
    struct Stream;
    std::unique_ptr<Stream> streams_[3];
};
