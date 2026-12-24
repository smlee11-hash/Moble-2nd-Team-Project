# Arduino C++ 기반 제조 품질 검사·분류 시스템

> 팀 프로젝트 원래 이름: AI 비전 기반 제조 품질검사 및 자동분류

전자부품(MCP3008, Pi 카메라 모듈)의 라벨·핀·렌즈 누락을 카메라로 검사하고, 결과에 따라 컨베이어에서 제품을 자동으로 분류하는 시스템입니다. 모블교육센터 「융합_머신비전을 활용한 AI 기반의 첨단 제조 분야 제어 SW 개발과정」 2차 팀 프로젝트입니다.

![MFC 운전 화면](docs/images/mfc-merge-20261024/operation.png)

| 항목 | 내용 |
|---|---|
| 기간 | 2026.10.16 ~ 2026.10.28 |
| 인원 | 6명 (팀장 이성민) |
| 내 역할 | 팀장 · Arduino Mega 장비 제어 · 검사 시스템 통합 |
| 내 담당 기술 | Arduino Mega(C/C++), USB 시리얼(115200bps), C++ MFC 연동 |
| 팀 전체 기술 | Arduino Mega(C/C++), USB 시리얼, C++ MFC, YOLO, OpenCV, ASP.NET Core API, Flask, MySQL |

## 내가 한 일 (이성민)

- **컨베이어·센서·서보 제어 (Arduino Mega)**
  - IR 센서 감지 뒤 벨트를 멈추는 시간을 실물로 반복 시험해 상부 검사 위치 670ms, 측면 검사 위치 900ms로 정했습니다.
  - 측면 검사 뒤 배출 서보 앞까지의 이송 시간은 약 10회 시험으로 2,500ms를 찾고, 다시 약 10회 돌려 오류가 없는지 확인했습니다.
  - 코드: [arduino/integration/main_aux_sorting/](arduino/integration/main_aux_sorting/)
- **전원·배선 설계**
  - 메인 컨베이어 쪽 센서·벨트·서보 배선을 직접 설계하고 만들었습니다.
  - Arduino의 5V 단자는 센서에만 쓰고, 컨베이어 벨트 2개와 서보모터에는 각각 5V 2A 외부 전원을 따로 연결했습니다.
- **PC 프로그램(MFC)과 Mega 연동**
  - 115200bps USB 시리얼로 검사 요청과 결과(상부·측면)를 주고받고, 요청 번호를 대조해 이전 제품의 결과가 섞이지 않게 했습니다. 정해진 시간 안에 응답이 없으면 오류로 처리합니다.
  - 관리자 프로그램에서 버튼만 있고 동작이 비어 있던 부분을 연결했습니다.
- **고장 원인 찾기**
  - 벨트가 역방향으로 돌지 않을 때 벨트와 모터 드라이버를 하나씩 바꿔 원인을 좁혔습니다.
  - 기능을 처음 합친 날 센서 값이 이상하게 들어오는 문제를 배선을 하나씩 확인해 점프선 접촉 불량으로 찾았습니다.
  - IR 센서 감지가 날마다 달라지는 문제는 코드 필터 값보다 센서의 가변저항으로 감도를 맞춰 해결했습니다.
- **상부 YOLO 검사 연동**: YOLO 검사 코드는 홍석민 님이 맡았습니다. 저는 Arduino가 보낸 검사 요청과 PC의 판정 결과를 분류 동작에 연결했습니다.
- **팀장 업무**: 팀원 브랜치 검토와 main 통합을 맡았습니다.

## 결과

- 실제 장비 시연에서 제품 약 10개를 올려 서보 배출 실패 없이 분류했습니다.
- 잘못 분류된 2개는 YOLO 판정 문제로, 장비 제어 문제와 나눠 원인을 확인했습니다.

## 시스템 구조

```
[작업자 1개 투입] → 메인 컨베이어 ─ IR 센서 감지·정지 ─ 상부 카메라(YOLO) ─ 측면 카메라 2대(OpenCV)
                         │                                    │
                  Arduino Mega  ◀──── USB 시리얼 ────▶  PC: C++ MFC 운전 프로그램
                  (벨트·서보 제어,                        │
                   전체 공정 상태)                         ▼
                         │                         ASP.NET Core API · MySQL · Flask 조회 웹
                         ▼
          정상: 메인 서보 2개로 품종별 배출 / 보류·불량: 보조 벨트로 수거
```

| 검사 대상 | 상부 (YOLO) | 측면 (OpenCV) |
|---|---|---|
| MCP3008 | 품종·라벨 누락 | 좌/우 핀 누락 |
| Pi 카메라 모듈 | 품종·렌즈 누락 | - |

## 팀 구성과 역할

| 이름 | 담당 | 폴더 |
|---|---|---|
| 이성민 (팀장) | 메인 컨베이어·전체 MCU 제어, MFC 시리얼 연동, 시스템 통합 | `arduino/`, `integration/pc/` |
| 조민경 | 보조 컨베이어·가이드 | `sorting/` |
| 홍석민 | 상부 YOLO | `vision/top_yolo/`, `vision/runtime/automatic/` |
| 우지훈 | 측면 OpenCV·카메라 촬영·API | `vision/runtime/`, `server/api/` |
| 양승희 | MFC 운전 프로그램 | `mfc/` |
| 김승환 | Flask 웹·DB | `server/flask_app/`, `server/database/` |

담당별 실제 소스 위치는 [docs/SOURCE_LAYOUT.md](docs/SOURCE_LAYOUT.md)에 있습니다.

## 실행 방법

- MFC 빌드: `powershell -ExecutionPolicy Bypass -File integration/pc/build.ps1 -Configuration Release`
- Mega 펌웨어: `arduino/integration/main_aux_sorting/main_aux_sorting.ino`
- MCU 모의 시험: `cmd /d /c tests\final_handoff\run_checks.cmd`

카메라 번호와 서버 주소는 실행 PC의 설정 파일을 사용합니다. 실제 검사 사진과 개인 설정은 저장소에 포함하지 않았습니다.

## 개발 방식

요구사항과 장비 동작 순서는 직접 정하고, 실물 시험과 하드웨어 원인 확인은 직접 진행했습니다. 코드 작성에는 AI 도구를 활용했고, 만든 코드를 실물에서 검증해 수정했습니다. 날짜별 통합 기록은 [docs/개발기록/](docs/개발기록/)에 보관했습니다.
