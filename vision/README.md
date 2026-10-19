# 비전 검사 개발 상태

업데이트: **2026-10-19 / 우지훈 / feature/opencv**

| 폴더 | 구현 상태 |
| --- | --- |
| camera | C++ 상단 수동 촬영·저장·함수 전달. 실제 YOLO 추론 미연결 |
| side_opencv | C++ MCP3008 좌우 각각 8핀 누락 검사. 좌측 1~8·우측 9~16 표시 |
| top_yolo | 홍석민 담당. 이번 업로드에서 변경하지 않음 |

현장 사용자 시험에서 약간 틀어진 제품 검출 개선을 확인했지만 모든 각도·위치·조명 정확도를 보장하지 않는다. 측면은 바디·라벨 검사를 하지 않는다. 자동 촬영은 센서/정지 타이밍 확정 후 상단·측면을 함께 개발한다. 검사 프로그램 API 전송·MFC 직접 연동은 아직 없다.

## Windows 빌드·실행

Visual Studio 2022 C++ 도구·CMake와 OpenCV 4.13.0 SDK를 별도로 준비한다. SDK·DLL·모델·대량 사진은 Git 제외다. 저장소 루트에서 다음 명령을 사용한다.

```powershell
cmake -S vision -B build/vision -A x64 -DOpenCV_DIR="설치한SDK의/OpenCVConfig.cmake폴더"
cmake --build build/vision --config Release
cd vision/side_opencv
../../build/vision/Release/inspect_images.exe --check-runtime
../../build/vision/Release/inspect_images.exe --camera 1
```

--camera 1은 좌측 역할, --camera 2는 우측 역할, --top은 상단 수동 촬영이다. 실제 장치 번호는 side_opencv/camera_config.ini에서 변경한다. 현재 1/0/2는 예시이므로 다른 PC에서 화면을 확인한다. 작업 폴더는 vision/side_opencv다. OpenCV DLL은 CMake가 실행 파일 옆에 복사하고 MSVC 런타임도 필요하다.

사진 일괄 검사는 side_opencv/MCP3008_측면데이터/left 또는 right의 normal·pin_missing에 PNG를 준비해야 한다. 대량 표본은 업로드하지 않았다. 현장 카메라 검사는 별도 표본 없이 실행한다.

[촬영](camera/README.md) · [측면](side_opencv/README.md) · [통합 검토](../docs/팀장검토_통합방향_20261019.md)


## 공유 폴더 재배치 검증 — 2026-10-19

새 팀 구조로 재배치한 파일에서 C++ 검사 Release 빌드·실행 의존성 확인, 상단 전달25건(checks=25 errors=0), ASP.NET Core Release 빌드 경고0·오류0, HTTP96건을 다시 통과했다. USB 카메라·실제 DB·Pi·MFC 앱은 실행하지 않았다. SDK/패키지는 기존 로컬 설치·캐시를 사용했으며 신규 PC 다운로드부터의 검증은 아니다.
