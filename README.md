# Moble-2nd-Team-Project

<!-- CURRENT_INTEGRATION_START -->
## 현재 통합본과 다음 작업

우지훈 OpenCV·촬영·ASP.NET API / 양승희 MFC API 조회 화면 / 김승환 Flask 조회 웹·DB 자료 / 조민경 보조 단독 시험·함수 연결 준비본를 검토한 범위로 공유한다. **집에서 최신 상태를 볼 때는 [HANDOFF](docs/HANDOFF.md) → [STATUS](PROJECT_STATUS.md) → [통합 후속 작업](docs/INTEGRATION_FOLLOWUPS.md)** 순서로 읽는다. 실제 main 반영 상태/공유 PR은 후속 작업 표에서 확인한다.

| 위치 | 역할 | 실행 시작점 |
| --- | --- | --- |
| PC | C++ MFC 관리자·C++ YOLO/OpenCV·3 USB수집, Python은YOLO학습 | 각 mfc/vision README |
| Mega1대 | 메인/보조 장비와 유일한 전체 공정 FSM | arduino/WORK_REPORT.md. 보조 단독 시험은 통합 전 자료 |
| Pi5 | ASP.NET Core API·Flask 조회 웹·MySQL 최종 배치 | 현재 API는PC 시험, Pi 이전은후속. API5000/Flask5001 |

현재 메인 정상2경로 현장 확인과 YOLO 독립 예제는 유지한다. 모듈을 공유한 상태이며 실제 검사→MCU→보조→DB 저장의 전체 AUTO가 완료된 상태는 아니다. MFC STOP 우선 처리·실COM/검사 호출·보조 단일 펌웨어 결합·API 저장/이미지·목록/통계/알림은 후속이다. 역할과 미정 정책은 임의 변경하지 않는다.

팀원은 담당 feature에서 commit/push·작업 보고까지, 팀장 이성민은 검토·수정 요청·PR/merge commit 병합을 담당한다. 이번 순차 병합은 사용자의 명시 위임으로 진행한다. 원본 feature와 현장 성공본은 보존하며 강제 푸시·장비 실행은 하지 않는다.
<!-- CURRENT_INTEGRATION_END -->

## 김승환 Flask·DB 진행 — 2026-10-21

후속으로 최근 품질 현황·점검 알림 GET과 작업 기록·회차별 분석/기준 버전·서비스 진단을 연결했다. 웹의 알림 확인·조치 입력·해제와 규칙 편집 영역은 제거하고 MFC 역할을 유지한다. [탭별 동작/연동 대기와 변경 전후](server/flask_app/docs/WORKSPACE_FUNCTIONS_2026-10-21.md). 후속 소스는 아직 Pi 미적용이며 가상 기록·통계·장비 상태를 만들지 않았다. 아래 eac8b09는 이전 UI의 실제 배포다.

feature/flask에 심플한 모니터링 UI·메뉴와 날짜별 가상 CSV를 준비했다.
Pi에는 `inspection_api`와 요청한 7개 테이블 권한을 준비했고, 실제 점검에서 기존9테이블·105컬럼·데이터·권한의 이상 후보가 없었다.
[오늘 변경·검증/남은 일](server/flask_app/docs/WORK_SUMMARY_2026-10-21.md) ·
[Flask 실행·미리보기/실제 화면 구분](server/flask_app/README.md) ·
[DB 계정·실제 점검 결과](server/database/README.md).
10/20의 **Pi Flask → PC API → Pi DB 회차1 조회 성공**과 구분한다.
최신 UI는 Pi `~/flask_web_eac8b09`에 실제 적용했고 PC에서 HTML·정적 파일 일치·가상 경로404를 확인했다.
[현재 Pi 배포 결과](server/flask_app/docs/PI_UI_DEPLOYMENT_2026-10-21.md). Pi 실행본에는 가상 데이터/미리보기 CSV 모듈을 배포하지 않았다.
실제 이력 CSV는 날짜별 목록 API와 Flask 연결이 남아 있고, 새 계정으로 실제 검사 저장/이미지 공동 시험·API Pi 이전·최종 통합은 후속이다.

<details>
<summary>이전 시점의 안내·공유 이력 원문</summary>

## TOP YOLO 1차 통합 기준 — 2026-10-20 19:01 KST

모델·데이터·독립 C++ 검사 예제를 공유한다. [TOP 작업 보고](vision/top_yolo/WORK_REPORT.md)에서 이전 요청 반영·빌드/저장 사진 검증·남은 실제 자동 연결을 확인한다. Arduino 정상2경로 성공본은 유지한다. 실제 Git 반영 여부는 PROJECT_STATUS/공유 PR을 따른다.

## Arduino 메인 작업 정리 — 2026-10-20 17:33 KST

카메라 모듈·MCP 정상품 두 경로의 메인 벤치 연동 동작을 사용자 확인했다. [이성민 Arduino 작업 보고](arduino/WORK_REPORT.md)에 업로드할 파일·현장 설정·재현 명령·검증 근거·MFC/보조 연결 작업을 정리했다. 실제 AI 대신 TEST 입력을 쓴 결과이며 팀원 기능 소스 전체 통합/저장은 별도다. Git 반영 여부는 PROJECT_STATUS를 따른다.

**집에서 이어서 작업할 때 먼저 읽을 문서: [docs/HANDOFF.md](docs/HANDOFF.md)**

"최신 GitHub 진행 내용 확인해봐"라고 요청하면 HANDOFF → PROJECT_STATUS 순서로 현재 팀원 제출물·문제·논의할 사항을 확인한다.

**레시피 기반 AI 품질검사 및 제조설비 자동제어 시스템** — 6인 팀 프로젝트. 상위 주제는 제조 데이터 관리 및 전송이다.

작업자가 MCP3008 또는 Raspberry Pi 카메라 모듈을 한 개씩 투입하면, 센서 감지 이후 검사·이송·분류를 자동 수행하고 검사 결과와 설비 동작을 같은 회차로 기록하는 시스템을 개발한다. AI 판정이 실제 검사 단계와 장비 동작에 반영되는 것이 목표다.

현재는 **최신 센서 스탑 타이밍 시험과 사용자 확인 결과를 기준으로 장비 검증·TOP YOLO 공동 작업을 진행하고, 팀원 제출물의 통합 차이를 검토하는 단계**다. 구체적인 타이밍 설정·측정값은 별도 기록한다. 예전D24 단일 센서 로그는 대체된 임시본이며 업로드 대기가 아니다. 정식 AUTO·MFC·AI·Flask/DB 통합이 완료된 상태가 아니다. 이 저장소는 기존 개인 프로젝트에서 필요한 자료를 선별한 새 팀 저장소이며 기존 개인 저장소의 원본·Git 이력은 변경하지 않았다.

## 김승환 Flask·DB 진행 — 2026-10-20

feature/flask에서 **Pi Flask → 우지훈 PC API → Pi MySQL**의 가상 회차 1 조회·웹 표시를 확인했다.
Flask와 MySQL은 Pi에서 실행하고 API의 Pi 이전은 다음 단계다.
[Flask 실행·현재 기능](server/flask_app/README.md) · [DB 9테이블·시험 자료](server/database/README.md) ·
[오늘 작업·검증/남은 일](server/flask_app/docs/WORK_SUMMARY_2026-10-20.md).
실제 검사 저장·전체 이력·통계·장비 통합 완료와 구분한다.

## 먼저 읽을 문서

**집에서 이어갈 때는 [집 인계·팀원 제출 현황과 논의할 사항](docs/HANDOFF.md)을 먼저 읽는다.** main 공통 기준과 각 feature의 고유 소스, 확인/미확인 범위를 구분해 정리했다.

1. [현재 진행 현황](PROJECT_STATUS.md): 실제 완료·시험·문제·다음 작업
2. [프로젝트 배경](docs/PROJECT_CONTEXT.md) / [범위·계획](docs/PROJECT_PLAN.md) / [결정 기록](docs/DECISIONS.md)
3. [팀원 커밋·푸시 / 팀장 PR·병합 절차](docs/GITHUB_WORKFLOW.md) / [역할·작업 보고·검토 기준](docs/TEAM_MANAGEMENT.md)
4. [공통 인터페이스](docs/INTERFACES.md) / [핀·전원·실측](docs/HARDWARE_LAYOUT.md) / [하드웨어 시험 기록](docs/HARDWARE_TEST_LOG.md)
5. [보존 수동 시험 코드·명령](arduino/bench/guide_belt_test/README.md) / [보조 가이드 기구](sorting/SORTING_MECHANISM.md)
6. [조민경 코드 인계](sorting/CODE_HANDOFF.md) / [보조 전용 단일 가이드 시험](sorting/bench/aux_guide_manual_test/README.md)
7. [TOP YOLO 자료 분석·LabelImg 라벨링 안내](docs/YOLO_LABELING_GUIDE.md)

## 검사와 6개 수거 경로

| 제품 | 상부 YOLO | 좌우 OpenCV | 정상 경로 |
| --- | --- | --- | --- |
| MCP3008 | 품종·라벨 누락 | 좌측·우측 핀 누락 | 메인 MCP 정상 서보 → 전용 상자 |
| Raspberry Pi 카메라 모듈 | 품종·렌즈 누락 | NOT_REQUIRED | 메인 카메라 정상 서보 → 전용 상자 |

정상 2경로 외에 HOLD 1경로, 불량 3경로가 있다. HOLD는 슈트를 거쳐 보조 정회전 끝단으로 수거한다. 불량 MCP_LABEL_MISSING / MCP_PIN_MISSING / CAM_LENS_MISSING은 보조 역회전 단일 가이드의 좌/우 분기와 끝단으로 수거하는 최신 우선안이다. **불량별 좌우 대응은 미정**이다. 총3서보(메인2+보조1) 우선안이며 상자는 고정한다.

HOLD는 품질 불확실 제품의 자동 처분이고 FAULT는 장비·통신·공정 오류다. 검사 PASS, 실제 배출 확인, DB·이미지 저장 완료는 따로 기록한다.

## 구성과 기술

| 실행 위치 | 역할·기술 | 확인 상태 |
| --- | --- | --- |
| Windows PC | C++ MFC 운전 관리자, Python YOLO/OpenCV, USB 카메라 3대 수집 | 역할 배치 기준. 실제 앱 연결·동시 촬영 성능 검증 필요 |
| Arduino Mega | C++·Servo, 센서·모터·서보, 전체 공정 상태 머신 | 수동 시험 코드 존재. AUTO 구현·센서 통합은 별도 |
| Raspberry Pi 5 | Flask 웹·MySQL, 최종 ASP.NET Core API 배치 예정 | feature/flask에서 Pi 웹·DB와 PC API 조회 확인. API Pi 이전·통계/알림·전체 통합은 후속 |

MFC는 작업·레시피·운전 요청을 관리하고 **MCU만 전체 공정 상태 전이와 출력 허용을 결정**한다. AI나 Flask가 모터를 독립적으로 구동하지 않는다. pc_bridge는 공통 연동 영역이며 별도 서비스를 반드시 만들기로 확정한 것이 아니다.

## 폴더와 담당

| 담당자 | 브랜치 | 영역 |
| --- | --- | --- |
| 이성민 | feature/arduino | arduino/, 전체 MCU·통합, tests/integration/ 공동 관리 |
| 양승희 | feature/mfc | mfc/ |
| 조민경 | feature/sorting | sorting/, 보조 기구·가이드·시험 자료 |
| 홍석민·이성민 공동 참여 | feature/yolo | vision/top_yolo/, 촬영/라벨링·학습 자료 공동 작업 |
| 우지훈 | feature/opencv | vision/camera/, vision/side_opencv/ |
| 김승환 | feature/flask | server/flask_app/, server/database/ |

pc_bridge/ 담당자는 관련 담당자가 합의한 뒤 지정한다. docs/INTERFACES.md는 영향을 받는 담당자의 합의 없이 변경하지 않는다.

## 실행 방법과 개발 규칙

실행 대상은 [센서2개 정지 타이밍 시험](arduino/bench/sensor_stop_timing_test/README.md)과 [보존된4서보 수동 시험](arduino/bench/guide_belt_test/README.md)이다. 새 타이밍 시험은 메인만 제어하며3서보·검사·연속AUTO는 아직 구현되지 않았다. Arduino IDE에서 Mega2560·실제 포트를 선택한다. 새 타이밍 시험은 기본Arduino만 사용하며 Servo는 기존4서보 시험에만 필요하다. 구형 가이드2=-1은 그대로 보존한다. 최신 단일 가이드에 맞춰 억지로 두 번째 핀을 채우지 않는다. 개인 Project2에는 D24 센서1개 로그 미커밋 수정이 별도로 있다. 이 작업에서는 업로드·실물 구동을 수행하지 않는다.

정식 앱의 실행 명령·의존성·설정 예시는 각 담당 폴더 README에 실제 구현 후 기록한다. 현재 README만 있는 영역을 구현 완료로 표시하지 않는다.

- 담당 기능을 모듈로 분리하고 다른 팀원이 재현할 실행 방법·필수 설정·검증 범위를 남긴다.
- **팀원:** 본인 feature에서 개발·검증 → 파일별 변경 확인 → commit/push → 브랜치·커밋·검증 결과 보고. PR 생성은 팀원의 필수 작업이 아니다.
- **팀장 이성민:** 담당 브랜치 검토 → 수정 필요 시 같은 브랜치에 수정·재푸시 요청 → 재검토 → 적합할 때 직접 PR 생성·최종 확인·main 병합. merge commit을 사용하고 feature는 유지한다. main 직접/강제 push와 검토 없는 일괄 병합은 하지 않는다.
- 다른 담당 영역 수정은 먼저 협의하고 사유·영향을 작업 보고에 남긴다. 팀장이 해당 내용을 PR에 반영한다. 공통 형식/DB 변경은 [변경 절차](docs/TEAM_MANAGEMENT.md)를 따른다.
- 수동 벤치 코드와 AUTO 구현을 분리하고 핀·전원은 실제 결선과 대조한다. 검사 회차 ID로 데이터를 연결하며 Flask 단절·저장 실패와 물리 처리를 구분한다.
- 비밀번호·토큰·개인 PC 경로·환경·빌드·운영 DB·대용량 데이터/모델은 제외한다. 설정 예시·의존성 목록·작은 테스트 자료·문서는 공유할 수 있다.

홍석민 GitHub 계정 hsm1824는 초대 수락·Write 권한을 확인했다. 이 권한은 담당 브랜치만의 접근 제한이 아니며 main 보호는 현재 미적용이다. 각자 담당 브랜치만 푸시하고 팀장만 PR·병합하는 팀 규칙을 따른다. 로컬 CLI 로그인만으로 다른 PC·클라우드의 접근이 자동 설정되지는 않는다. 현재 GitHub 설정의 실제 지원 범위와 초기 구축 상태는 [STATUS](PROJECT_STATUS.md)에 기록한다.

## 2026-10-19 최신 확인과 다음 작업

슈트 설치·메인→보조 실제 전달, 위쪽 IR 센서2개 제품 검출, 단일 가이드 좌/우 배출을 사용자가 확인했다. 각도·검증 경계는 [배치](docs/HARDWARE_LAYOUT.md), 실제 기록은 [로그](docs/HARDWARE_TEST_LOG.md)에 있다. 메인 서보1은 TOP 정상 카메라 즉시 배출, 서보2는 SIDE 이후 추가이송 정상MCP 배출이다.

**현재는 최신 센서 스탑 타이밍 시험 코드와 사용자 확인 결과를 기준으로 진행한다.** TOP/SIDE 지연·서보2 추가이송·정확도의 구체적인 수치/조건은 별도 기록한다. [Arduino 코드 분석/다음설계](docs/ARDUINO_NEXT_STEPS.md)와 [10월23일 첫시연 준비 시험계획](docs/HARDWARE_TEST_PLAN.md)을 먼저 본다. main을 공통 공유 기준으로 사용한다. 팀원은 본인 feature에 커밋·푸시·보고하고, 팀장 검토 후 PR·main 병합을 진행한다. 이번에는 팀장이 본인 변경의 main 반영과 전체 feature 최신화를 명시 위임했다.

홍석민의 feature/yolo에 학습 자료·모델 업로드(e145fa3)가 확인됐다. 이번 작업에서는 그 브랜치를 병합하거나 학습·추론·정확도·실물 통합을 검증하지 않았다. 현재 브랜치의 안내 폴더와 팀원의 원격 작업 상태를 구분한다.

## 보조 담당 코드 인계

사용자 요청으로 보조 벨트1대+단일 가이드1개 수동 시험 코드를 별도 분리하고 원본 코드 대응·명령·개발할 일을 정리했다. 메인·센서·AI·전체AUTO는 제어하지 않는다. 실제 신호 핀은 -1 미설정이며 컴파일/호스트 검증과 실물 미검증을 구분한다. 상세는 위 인계 문서를 따른다. 인계 코드·사용법·호스트 시험을 이번 사용자 승인 공유 범위에 포함한다. 로컬 tmp의 ZIP·라벨링 연습 사진은 Git 공유 대상에서 제외한다.

## 팀원이 지금까지 한 작업을 전달하는 방법

| 담당자 | 전용 브랜치 | 올릴 위치·내용 |
| --- | --- | --- |
| 조민경 | feature/sorting | sorting/: 보조 벨트·단일 가이드 코드, 별도 시험, 실제 핀/각도/조건·결과와 README |
| 김승환 | feature/flask | server/flask_app/: Flask/API·웹·의존성·실행법, server/database/: 스키마·SQL·가상 시험 자료 |

초대 수락 → 팀 저장소 clone → 본인 브랜치 선택 → 담당 폴더에 필요한 파일/실행법 반영 → 변경 파일별 검토 → commit/push → 브랜치 주소·커밋·변경·실제 검증/미검증·문제 보고 순서다. 팀원은 PR 생성·main 병합을 하지 않는다. 비밀번호/토큰·실제 .env·가상환경·빌드·운영 DB는 올리지 않는다. 다른 담당 영역·공통 계약 변경은 먼저 협의한다.

원격 브랜치가 최신화되어도 팀원 PC의 미커밋 파일은 자동 변경되지 않는다. 본인 변경을 보존·커밋한 뒤 `git fetch origin`과 본인 브랜치의 `git pull --ff-only`로 받는다. 실패/충돌 시 강제 초기화·force push 대신 팀장에게 현재 상태를 전달한다. 사용자 보고상 조민경·김승환은 초대했으며 계정별 수락/권한·PC 실행은 별도 확인 사항이다.

## 집에서 확인할 팀원 작업

TOP YOLO 원본은 feature/yolo, 새 Flask 웹/API·MySQL9테이블 초안은 feature/flask, C++ 측면/상부 수집·ASP.NET API 제출물은 feature/opencv에 있다. 이번 main은 코드 구조·학습 기록·담당 검증 보고·팀 규약 차이와 직접 소스 링크를 [HANDOFF](docs/HANDOFF.md)에 공유한다. 팀원 고유 기능의 main 병합 승인과 공통 문서 최신화는 구분한다. 미제출 작업은 담당자의 개인 진행이 없다고 단정하지 않는다.

</details>
