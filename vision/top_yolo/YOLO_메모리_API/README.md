# YOLO 메모리 API 실행·설정 안내

2026-10-21 제공 Windows x64 C++ 실행본입니다. 소스는 옆의 [opencv_memory_api](../opencv_memory_api)에 있습니다.

## 다른 컴퓨터로 옮기기

이 폴더 내용 전체를 C:\검사프로그램에 복사합니다. EXE뿐 아니라 모든 DLL, models/best.onnx, BAT, 설정 파일 3개가 필요합니다.
실행만 할 때 Visual Studio와 Python은 필요하지 않습니다.
기존 운영본을 갱신하면 먼저 종료하고 automation_config.yml·camera_config.ini·yolo_config.yml과 upload_outbox를 보존합니다.

## 설정 파일 수정 방법

파일 우클릭 → 연결 프로그램 → 메모장으로 열고 수정 후 Ctrl+S로 저장합니다.
확장자를 .txt로 바꾸지 말고 .yml/.ini 그대로 유지합니다. YAML의 첫 줄·구분선·항목 이름·따옴표 구조를 유지하세요.

### automation_config.yml — 통신·작업 번호

| 항목 | 제공값 | 변경 기준 |
|---|---|---|
| configured | 0 | Arduino 통신 규격·연결 설정 확인 후 1 |
| serial_port | 빈 문자열 | 실제 장치 관리자 COM 포트. COM3 등은 예시 |
| baud | 115200 | Arduino와 동일하게 설정 |
| station_id | station01 | 검사대 식별자 |
| settle_ms | 2500 | 정지 완료 후 촬영 대기, 2000~3000ms |
| stop_timeout_ms | 10000 | STOPPED 응답 대기 제한 |
| work_order_id | 0 | 서버에서 받은 RUNNING 작업 번호. 임의로 1을 넣지 않음 |
| api_mode | validate | 검증 전용. 실제 저장 활성화 확인 후 store |
| api_url | 개발 서버 검증 주소 | 실제 서버 IP와 모드에 맞는 경로 |
| api_timeout_ms | 30000 | HTTP 각 단계 timeout |
| outbox_dir | upload_outbox | 전송 자료 보관. 쓰기 가능한 경로 |
| token_env | 빈 문자열 | 인증 필요 시 토큰이 든 환경 변수 이름. 비밀번호/토큰 자체를 설정 파일에 쓰지 않음 |
| allow_http | 1 | LAN HTTP 허용. HTTPS만 사용할 때 0 |

현재 검증 주소: http://192.168.0.101:5000/api/v1/inspection-submissions/validate

Pi 이전 예정 IP는 192.168.0.204이며 실제 주소는 담당자에게 확인합니다.
저장 서버 활성화 후 api_mode를 store로, api_url을 http://실제서버IP:5000/api/v1/inspection-submissions 로 함께 바꿉니다.
검증 성공은 DB 저장이 아닙니다. 기본값은 검증 전용으로 유지합니다.

MFC 전달 규격이 미정이므로 현재 작업 번호는 설정 파일로 받습니다. 화면의 번호가 자동 공유되지 않습니다.
새 제품 시작마다 work_order_id만 읽어 고정하며 진행 중 검사·재전송 번호는 바뀌지 않습니다.
다른 설정은 프로그램 종료 후 변경하고 재실행합니다. 작업 종료 전 진행 중 검사와 미전송 자료를 확인합니다.

### camera_config.ini — 카메라 번호

현재 top_device=2, left_device=1, right_device=0, backend=dshow입니다.
다른 PC에서 USB 순서가 바뀔 수 있으므로 실제 TOP/LEFT/RIGHT 화면으로 대조합니다.
상단 크기는 top_width=640, top_height=480입니다.
right_search_top·right_search_bottom·right_max_scale은 측면 검사 범위이며 현장 영상에 맞춰 조정합니다.

### yolo_config.yml — 모델

제공 모델 사용 시 model은 models/best.onnx 그대로 둡니다.
configured=1, input_size=640, confidence=0.35, judgment_confidence=0.60, nms=0.45입니다.
클래스는 0=mcp_normal, 1=mcp_missing, 2=camera_normal, 3=camera_lens_missing입니다.
모델 교체 시에만 경로·입력·클래스 순서/매핑·model_version·판정 기준을 함께 확인하세요.
작업 번호와 API 주소는 이 파일이 아니라 automation_config.yml에서 수정합니다.

## 실행 순서

1. START_DEMO.bat: 검은 가상 프레임을 실제 모델로 검사합니다. 장비/API 연결과 실제 검사 성능 시험은 하지 않습니다.
2. 설정·통신 합의 후 START_AUTO.bat: 기존 미전송 복원 → 센서/정지 신호 → 정지 후 2.5초 → TOP YOLO → MCP 좌우 핀 검사 → 결과 취합 → API 전송.
3. RETRY_UPLOADS.bat: 보관 요청만 재전송합니다. 카메라·Arduino 없이 실행하며 API 설정과 실행 폴더 구성은 유지합니다.
4. 종료는 Ctrl+C입니다. EXE만 더블클릭하면 기존 수동 모드이므로 자동 검사는 BAT를 사용하세요.

현재 PC 수신 규격은 DETECTED/STOPPED/CLEAR 뒤에 공백과 event_id가 붙습니다. PC는 STOP과 저장 확인 후 DONE을 보냅니다.
이는 현재 코드의 규격이며 실제 Arduino와 합의·구현 확인이 필요합니다.
현재 실행본은 TOP 뒤 MCP 좌우를 순서대로 검사합니다. TOP→SIDE 이송과 별도 SIDE 정지 신호·최종 분류 장비 제어는 통합 확인 대상입니다.

## 전송 결과와 오류

촬영/YOLO는 메모리에서 처리하고 검사 후 전송 대기 JSON·표시 PNG만 디스크에 보관합니다.
MCP 한 제품은 한 회차에 세 채널을 묶고, 카메라 모듈은 TOP 검사·좌우 NOT_REQUIRED로 전송합니다.

| 폴더/응답 | 의미·조치 |
|---|---|
| pending | 일시 실패. 동일 작업 번호·UUID·시각·본문으로 재시도 |
| validated | 검증만 완료. DB 저장 아님. 자료 유지·다음 제품 진행 보류 |
| completed | SAVED/ALREADY_SAVED와 ID 확인 후 저장 완료 |
| review | 원본 보관·사용자 확인 대기. 자동 재전송하지 않음 |
| 409 SUBMISSION_CONFLICT | 같은 ID의 내용 충돌. 원본 유지·담당자 확인 |
| 422 WORK_ORDER_NOT_RUNNING | 작업 번호/상태 확인. 다른 번호로 바꿔 재전송하지 않음 |
| 503·통신 실패 | 같은 요청으로 2/5/10/30초 간격 재시도 |

서버 passage_id는 upload_outbox/completed/요청UUID/server_receipt.json에서 확인합니다.
request.bin·metadata.json·PNG를 직접 수정하지 마세요. 미전송 자료까지 이동하려면 종료 후 upload_outbox 전체를 복사합니다.
운영 결과와 토큰은 Git에 올리지 않습니다. DB 저장과 장비 배출 완료는 별개입니다.

## Visual Studio로 빌드할 경우

옆의 opencv_memory_api 전체와 OpenCV 4.13 개발 파일을 준비합니다. 실행본 DLL만으로는 빌드할 수 없습니다.
VS 2022 C++ 데스크톱 개발/CMake 도구가 있는 Developer PowerShell에서 소스 폴더로 이동하고 실행합니다.

    cmake -S . -B build -G "Visual Studio 17 2022" -A x64 -DOpenCV_DIR="C:/opencv/build" -DBUILD_TESTING=OFF

생성된 build/ic_side_inspection.sln을 열고 Release/x64, 시작 프로젝트 inspect_images를 선택합니다.
디버깅 명령 인수는 --auto, 작업 디렉터리는 설정 3개와 models가 있는 소스 폴더입니다.
Ctrl+Shift+B로 빌드, F5로 실행합니다. 장비 없는 확인은 --auto-demo를 사용합니다.

## 검증 범위

제작 시 Windows x64 Release 빌드, 자동 계약 테스트 2개와 로컬 모의 API 시험을 통과했습니다.
작업 번호 고정·재시작 동일 요청·서버 번호 보관·409/422 처리를 확인했습니다.
실제 Arduino·3카메라·MFC·Pi DB 통합은 미검증입니다. 저장 API는 담당 안내상 로컬 구현/기본 비활성 상태입니다.
