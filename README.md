# Moble-2nd-Team-Project

**레시피 기반 AI 품질검사 및 제조설비 자동제어 시스템** — 6인 팀 프로젝트. 상위 주제는 제조 데이터 관리 및 전송이다.

작업자가 MCP3008 또는 Raspberry Pi 카메라 모듈을 한 개씩 투입하면, 센서 감지 이후 검사·이송·분류를 자동 수행하고 검사 결과와 설비 동작을 같은 회차로 기록하는 시스템을 개발한다. AI 판정이 실제 검사 단계와 장비 동작에 반영되는 것이 목표다.

현재는 **수동 장치 시험·기구 검증 및 통합 준비 단계**다. 정식 AUTO·MFC·AI·Flask/DB 통합이 완료된 상태가 아니다. 이 저장소는 기존 개인 프로젝트에서 필요한 자료를 선별한 새 팀 저장소이며 기존 개인 저장소의 원본·Git 이력은 변경하지 않았다.

## 먼저 읽을 문서

1. [현재 진행 현황](PROJECT_STATUS.md): 실제 완료·시험·문제·다음 작업
2. [프로젝트 배경](docs/PROJECT_CONTEXT.md) / [범위·계획](docs/PROJECT_PLAN.md) / [결정 기록](docs/DECISIONS.md)
3. [팀원별 GitHub 사용법](docs/GITHUB_WORKFLOW.md) / [역할·하루 보고·PR 관리](docs/TEAM_MANAGEMENT.md)
4. [공통 인터페이스](docs/INTERFACES.md) / [핀·전원·실측](docs/HARDWARE_LAYOUT.md) / [하드웨어 시험 기록](docs/HARDWARE_TEST_LOG.md)
5. [현재 수동 시험 코드·명령](arduino/bench/guide_belt_test/README.md) / [보조 가이드 기구](sorting/SORTING_MECHANISM.md)

## 검사와 6개 수거 경로

| 제품 | 상부 YOLO | 좌우 OpenCV | 정상 경로 |
| --- | --- | --- | --- |
| MCP3008 | 품종·라벨 누락 | 좌측·우측 핀 누락 | 메인 MCP 정상 서보 → 전용 상자 |
| Raspberry Pi 카메라 모듈 | 품종·렌즈 누락 | NOT_REQUIRED | 메인 카메라 정상 서보 → 전용 상자 |

정상 2경로 외에 HOLD 1경로, 불량 3경로가 있다. HOLD는 슈트를 거쳐 보조 정회전 끝단으로 수거한다. 불량 MCP_LABEL_MISSING / MCP_PIN_MISSING / CAM_LENS_MISSING은 보조 역회전 가이드 2개와 끝단으로 수거한다. **불량별 가이드 대응은 미정**이다. 총 4서보를 사용하며 상자는 고정한다.

HOLD는 품질 불확실 제품의 자동 처분이고 FAULT는 장비·통신·공정 오류다. 검사 PASS, 실제 배출 확인, DB·이미지 저장 완료는 따로 기록한다.

## 구성과 기술

| 실행 위치 | 역할·기술 | 확인 상태 |
| --- | --- | --- |
| Windows PC | C++ MFC 운전 관리자, Python YOLO/OpenCV, USB 카메라 3대 수집 | 역할 배치 기준. 실제 앱 연결·동시 촬영 성능 검증 필요 |
| Arduino Mega | C++·Servo, 센서·모터·서보, 전체 공정 상태 머신 | 수동 시험 코드 존재. AUTO 구현·센서 통합은 별도 |
| Raspberry Pi 5 | Flask API·웹, DB·품질 통계·점검 알림 | 담당 역할 기준. DB 종류·API·배포 방식 미정 |

MFC는 작업·레시피·운전 요청을 관리하고 **MCU만 전체 공정 상태 전이와 출력 허용을 결정**한다. AI나 Flask가 모터를 독립적으로 구동하지 않는다. pc_bridge는 공통 연동 영역이며 별도 서비스를 반드시 만들기로 확정한 것이 아니다.

## 폴더와 담당

| 담당자 | 브랜치 | 영역 |
| --- | --- | --- |
| 이성민 | feature/arduino | arduino/, 전체 MCU·통합, tests/integration/ 공동 관리 |
| 양승희 | feature/mfc | mfc/ |
| 조민경 | feature/sorting | sorting/, 보조 기구·가이드·시험 자료 |
| 홍석민 | feature/yolo | vision/top_yolo/ |
| 우지훈 | feature/opencv | vision/camera/, vision/side_opencv/ |
| 김승환 | feature/flask | server/flask_app/, server/database/ |

pc_bridge/ 담당자는 관련 담당자가 합의한 뒤 지정한다. docs/INTERFACES.md는 영향을 받는 담당자의 합의 없이 변경하지 않는다.

## 실행 방법과 개발 규칙

현재 실행 대상은 [Arduino 수동 시험](arduino/bench/guide_belt_test/README.md)뿐이다. Arduino IDE에서 Mega 2560·실제 포트를 선택하고 Servo 라이브러리를 확인한다. 아직 가이드2=-1이므로 현장 설정 대조 없이 2가이드 재현을 주장할 수 없다. 이 작업에서는 업로드·실물 구동을 수행하지 않는다.

정식 앱의 실행 명령·의존성·설정 예시는 각 담당 폴더 README에 실제 구현 후 기록한다. 현재 README만 있는 영역을 구현 완료로 표시하지 않는다.

- 담당 기능을 모듈로 분리하고 다른 팀원이 재현할 실행 방법·필수 설정·검증 범위를 남긴다.
- 본인 feature 브랜치에서 개발 → 변경 확인·가능한 컴파일/실행 → commit/push → PR → 팀장 검토·순차 병합으로 운영한다. main 직접/강제 push와 자동 일괄 병합은 사용하지 않는다.
- 다른 담당 영역 수정은 먼저 협의하고 사유·영향을 PR에 적는다. 공통 형식/DB 변경은 [변경 절차](docs/TEAM_MANAGEMENT.md)를 따른다.
- 수동 벤치 코드와 AUTO 구현을 분리하고 핀·전원은 실제 결선과 대조한다. 검사 회차 ID로 데이터를 연결하며 Flask 단절·저장 실패와 물리 처리를 구분한다.
- 비밀번호·토큰·개인 PC 경로·환경·빌드·운영 DB·대용량 데이터/모델은 제외한다. 설정 예시·의존성 목록·작은 테스트 자료·문서는 공유할 수 있다.

Private 저장소의 계정 초대는 별도다. 로컬 CLI 로그인만으로 다른 PC·클라우드의 접근이 자동 설정되지는 않는다. 현재 GitHub 설정의 실제 지원 범위와 초기 구축 상태는 [STATUS](PROJECT_STATUS.md)에 기록한다.
