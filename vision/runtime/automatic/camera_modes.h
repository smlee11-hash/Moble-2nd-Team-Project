#pragma once
#include <string>
#include <vector>

struct CaptureMode { int width=0,height=0,fourcc=0; double fps=0; };
inline constexpr int COMMON_CAPTURE_WIDTH=1600,COMMON_CAPTURE_HEIGHT=1200;
inline constexpr double COMMON_CAPTURE_FPS=30.0;
inline constexpr int COMMON_CAPTURE_FOURCC=('M'|('J'<<8)|('P'<<16)|('G'<<24));
struct CaptureDevice { int index=-1; std::string name; std::vector<CaptureMode> modes; std::string error; };
// 드라이버가 실제 광고한 모드만 사용한다. 16:9를 잘라 최대4:3이라고 부르지 않는다.
CaptureMode highest_four_three(const std::vector<CaptureMode>&);
// 2026-10-23 사용자 확정: 장치별 최대가 아닌 세 대 공통1600x1200/MJPEG/30fps.
CaptureMode common_capture_mode(const std::vector<CaptureMode>&);
std::vector<CaptureDevice> camera_capabilities(); // 프레임/미리보기/장비 명령을 시작하지 않음.
CaptureDevice camera_capabilities(int index);
