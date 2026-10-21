# 집에서 이어서 작업할 때 먼저 읽을 문서

## 먼저 읽을 최신 MFC 공유 내용 — 2026-10-22

양승희 최신417589f의 화면·작업/알람 관리와 기존 PC 비전·모의 Serial 연결을 결합했다. PC 모드에서 검사 소유권과 currentInspection을 통일해 실제 PASS/검사 ID/사진 표시, UNKNOWN/HOLD와 실행 오류 구분을 수정했다. 기본 MFC 기능과 STOP/회차 제한을 유지하고 통합은 명시 설정으로만 활성화한다. 현재 공유 대상은 feature/mfc이며 main 병합과 실제 장비/운영 서버 검증은 수행하지 않았다.

[파일별 수정·검증/미검증](MFC_INTEGRATION_FIX_20261022.md) → [MFC 작업 보고](../mfc/WORK_REPORT.md) → [빌드·모의 검증](../integration/pc/README.md)

검증은 장비 없는 빌드/모의 시험이며 실제 COM·카메라·서버/API·DB·Pi·모터/서보·업로드는 미실행이다. 아래 과거의 미연결/미공유 기록은 작성 시점의 이력이며 이번 수정 범위는 위 보고를 따른다.

## 양승희 MFC 인계 버전부터 확인 — 2026-10-21 10:54 KST

[양승희 MFC 작업요청](양승희_MFC_작업요청_20261021.md) → [현재 STATUS](../PROJECT_STATUS.md) → [통합 변경/실물 시험 기록](INTEGRATION_CHANGELOG.md) 순서로 읽는다. 이 문서와 함께 제공되는 INT-01 수정본은 기존 main5095e91에 실제 COM/상태·센서/검사 요청 수신·우선 STOP과 기존 화면 표시를 연결했다. 실제 AUTO/MANUAL·AI 결과 송신은 후속이다.

사용자가 feature/mfc에 코드/문서 commit·push를 명시 승인했다. main 병합·다른 feature 게시·별도 비전 시험본 게시·구동/업로드는 이번 범위가 아니다. 실제 공유 커밋은 feature/mfc 이력과 팀장 보고로 확인한다. 사용자 USB 시험의 재연결 실패는 최종 정상 보고와 함께 보존하며, 현 이슈를 다음 개발의 필수 선행 해결로 삼지 않는 방침이다. 아래 이전 미커밋/게시 금지는 당시 이력이다.

## INT-01 비구동 USB 실물 결과·재연결 재시험 정상 — 2026-10-21 10:32 KST

[현재 시험 결과·양승희 전달 보고](INTEGRATION_CHANGELOG.md)를 먼저 읽는다. USB-00~08은 통과했다. USB-09는 처음에 STOP 후 재연결에서 상태 미수신/추가 STOP 기한 초과가 있었고, 이후 COM4 재선택 후 회복 및 STOP→해제→재연결도 정상이라는 사용자 보고를 받았다. **재시험 정상과 초기 실패 이력을 함께 보존하며, COM4 재선택이 근본 해결이라고 확정하지 않는다.**

이번 실물 시험 중 코드/펌웨어를 수정하거나 업로드·커밋·푸시·PR·병합을 하지 않았다. 원본620줄·담당 코드·미커밋 통합 작업을 보존했다. 재발 시 원시 송수신/포트 선택·연결 세대 진단 보완을 검토할 수 있지만 소스 변경 전 사용자 승인이 필요하다. 실제 구동·AI·전체 AUTO·실물 STOP 경합/물리 정지는 미검증이다. 새 진단 코드나 다음 통합을 시작하지 않고 다음 지시를 기다린다. 아래 미시험/사용자 시작 대기 문구는 과거 이력이다.

## INT-01 표시 보완 완료·사용자 실물 시작 대기 — 2026-10-21 02:50 KST

[통합 변경 기록](INTEGRATION_CHANGELOG.md) 최상단의 승인3파일 보완 결과를 먼저 읽는다. TOP/SIDE·요청/송신/HALT를 표시하고 주기 조회와 마지막 STOP 기록을 분리했다. 과거 HALT와 현재 MCU 보고를 구분한다. Debug/Release·숨김UI/조회74 assertion·기존 통신94개·MCU96그룹 통과다. 포트/센서/STOP 실물 시험은 아직 하지 않았다. 사용자 시작 지시 전에는 연결·구동을 하지 않으며 추가 코드 개선을 반복하지 않는다. 누적21파일은 미커밋/미푸시이고 기존620줄·담당 작업물·refs는 보존했다.

## 먼저 읽을 현재 로컬 통합 결과 — 2026-10-21 02:19 KST

[통합 변경 기록](INTEGRATION_CHANGELOG.md)과 [현재 STATUS](../PROJECT_STATUS.md)를 먼저 읽는다. 사용자 승인으로 main5095e91에서 codex/integration-main-mega 하나를 만든 별도 작업 폴더다. 기존 미승인620줄은 원 폴더/보존 사본에 유지하고 이번 통신본에 가져오지 않았다.

MFC 실제 COM 코드·상태/INSPECT 수신·우선 STOP만 구현했다. Debug/Release x64·모의94개(API파서7예시 포함)·기존MCU96그룹 통과다. 실제 COM/UI/장비/AI/서버 시험은 하지 않았다. Mega는 장치 목록에서 현재COM4이며 앞선 미식별은 전원/USB 미연결이었다는 사용자 확인이다.

기존 Arduino·정상 경로 교정값·YOLO/SIDE·보조·서버를 수정하지 않았다. 실행 가능한 송신은 STATUS/HELP/정지뿐이며 START/검사 결과 송신·자동 재개는 미지원이다. 실제 COM 열기는 사용자 시험 시작 후에만 진행한다. 현재 모든 변경은 로컬 미커밋이며 GitHub main에 새 결과가 올라간 상태가 아니다. 양승희 전달문과 실제 시험 순서도 변경 기록에 포함했다.

## 조민경 보조 단독 시험·함수 연결 준비본를 이어볼 때 — 2026-10-20 21:22 KST

ZIP원본4파일을별도보조시험폴더로공유한다. Mega/Uno·호스트15그룹근거이며 현재main성공본을대체하지않는다. 초기화/중복함수/실패반환을정리해최종한Mega펌웨어로합치는작업은후속이다. 실제main반영상태는공유PR을확인한다. [통합 후속 작업](INTEGRATION_FOLLOWUPS.md)에서다음연결과미정정책을먼저읽고 [현재STATUS](../PROJECT_STATUS.md)와대조한다. 아래이전시점의미제출/미검증이력을최신구현전체에적용하지않는다.

## 김승환 Flask 조회 웹·DB 자료를 이어볼 때 — 2026-10-20 21:20 KST

ASP.NET API만 사용하는 조회 웹·기존MySQL자료를 공유한다. 담당자Pi조회/브라우저성공 보고와 독립 구문검증을 구분하며 전체목록/통계/알림·저장/사진은후속이다. 실제main반영상태는공유PR을확인한다. [통합 후속 작업](INTEGRATION_FOLLOWUPS.md)에서다음연결과미정정책을먼저읽고 [현재STATUS](../PROJECT_STATUS.md)와대조한다. 아래이전시점의미제출/미검증이력을최신구현전체에적용하지않는다.

## 양승희 MFC API 조회 화면를 이어볼 때 — 2026-10-20 21:18 KST

API 검사/3이미지 조회 화면을 공유한다. 원본 Debug/Release·계약7건 근거를 유지하며 실제Serial은미구현, pending중STOP거부는실장비연결전수정필수다. 실제main반영상태는공유PR을확인한다. [통합 후속 작업](INTEGRATION_FOLLOWUPS.md)에서다음연결과미정정책을먼저읽고 [현재STATUS](../PROJECT_STATUS.md)와대조한다. 아래이전시점의미제출/미검증이력을최신구현전체에적용하지않는다.

## 우지훈 OpenCV·촬영·ASP.NET API를 이어볼 때 — 2026-10-20 21:14 KST

C++ 촬영/SIDE 검사·ASP.NET 조회/검증 API를 공유한다. 실제 YOLO 콜백·MCU 회차·저장/이미지·Pi 배포는 후속이며 새 로컬 결과 헤더는 제출되지 않았다. 실제main반영상태는공유PR을확인한다. [통합 후속 작업](INTEGRATION_FOLLOWUPS.md)에서다음연결과미정정책을먼저읽고 [현재STATUS](../PROJECT_STATUS.md)와대조한다. 아래이전시점의미제출/미검증이력을최신구현전체에적용하지않는다.

## YOLO 통합본을 GitHub에서 이어볼 때 — 2026-10-20 19:05 KST

[공유 PR #5](https://github.com/smlee11-hash/Moble-2nd-Team-Project/pull/5)에서 실제 main 반영 상태/병합 커밋을 확인하고 [TOP 공동 작업 보고](../vision/top_yolo/WORK_REPORT.md)를 읽는다. 모델·데이터·수동 C++ 예제를 공유하며 자동 연결은 명시한 후속 작업이다. 기존 [Arduino 정상2종 기준](../arduino/WORK_REPORT.md)과 두 담당의 작업 기록을 함께 보존했다. 원본 feature/yolo에는 쓰지 않고 통합 브랜치에서 제출했다. 아래 이력의 미공유/미구현 설명을 현재 공유 범위 전체의 상태로 읽지 않는다.

## TOP YOLO 독립 검사 예제 통합 — 2026-10-20 19:01 KST

검토한44eb2e2의 모델·데이터·수동 C++ 검사 예제를 공유한다. [TOP 작업 보고](../vision/top_yolo/WORK_REPORT.md)에 독립 빌드/저장 사진12장 결과와 사진 입력·회차 결과·공통 카메라·이미지 보존 후속 작업을 남겼다. 기존 [Arduino 정상2종](../arduino/WORK_REPORT.md)은 유지한다. 원본 feature/yolo와 다른 feature는 변경하지 않으며 실제 main 반영은 공유 PR을 기준으로 확인한다.

## GitHub에서 본인 Arduino 작업을 이어갈 때 — 2026-10-20 17:43 KST

[공유 PR #4](https://github.com/smlee11-hash/Moble-2nd-Team-Project/pull/4)에서 실제 병합 상태와 최종 main 커밋을 확인한 뒤 [이성민 Arduino 작업 보고](../arduino/WORK_REPORT.md) → [PROJECT_STATUS](../PROJECT_STATUS.md)를 읽는다. 본인19파일은 feature/arduino에 커밋·푸시했으며 이 문서는 해당 PR에 포함된다. main_sorting_test v1.4의 정상2경로 사용자 확인, 670/900/2500ms·PWM128·FILTER5ms·S1/S2 각도와96그룹 검증을 인계한다. 실제 AI/MFC/보조/DB 전체 통합은 별도다. 아래 과거 로컬전용/미푸시/미검증 문구를 현재 정상2경로 확인 상태로 되돌려 읽지 않는다. 다른 담당 feature는 이번 공유에서 변경하지 않는다.

## 이성민 작업을 이어받을 때 — 2026-10-20 17:33 KST

현재 성공본은 main_sorting_test v1.4다. [Arduino 작업 보고](../arduino/WORK_REPORT.md)에서 정상2종 재현·핀/시간·검사 요청 접점·남은 통합 작업을 먼저 확인한다. Arduino README와 벤치 README도 최신 결과 중심으로 정리했다. .ino는 현장 성공 보고 후 변경하지 않았으며 기존96그룹/Mega 검증본과 일치한다. 이번 정리는 로컬 준비이고 아직 커밋·푸시·PR·main 병합을 하지 않았다.

## 최신 실물 결과 — 2026-10-20 17:20 KST

사용자가 메인 정상품 두 경로(카메라 TOP→S1, MCP TOP→SIDE→추가2500ms→S2)의 START/정상 판정 입력 벤치 시험이 모두 잘 동작했다고 확인했다. 상세는 PROJECT_STATUS.md와 HARDWARE_TEST_LOG.md의 최신 절을 읽는다. 이전 수동 교정 이력과 구분하며 두 정상품을 다시 시험 전 상태로 되돌리지 않는다. 실제 AI/MFC/불량·HOLD 보조/DB 전체 통합과 반복 성능은 별도다. 이번 기록은 로컬 문서에만 반영했고 커밋·푸시는 하지 않았다.

## 로컬 최신 보완 — 2026-10-20 17:11 KST

main_sorting_test v1.4에 센서 감지/CLEAR 필터 통일과 START 조건별 진단을 반영했다. 현재 FILTER5ms·빈 상태100ms이며 과거 FILTER1ms 실물 이력은 보존한다. Mega 컴파일·호스트96그룹만 완료했고 업로드/실물 반복·Git 커밋/푸시는 미수행이다. 집에서 GitHub를 볼 때 이 로컬 수정이 이미 반영됐다고 가정하지 않는다. 상세는 PROJECT_STATUS와 메인 시험 README를 확인한다.

## 로컬 코드 갱신 v1.3 — 2026-10-20 16:50 KST

메인 시험의 초기값을 코드 상단 USER SETTINGS로 옮겼다. HOME1/HOME2 → 준비 확인 → START로 BENCH 정상 시험을 수행하며 SET/SESSION 재입력을 생략한다. [STATUS](../PROJECT_STATUS.md)와 팀 main_sorting_test 사용법을 확인한다. Mega/호스트86그룹만 검증했고 새 펌웨어 실물/원격 반영은 하지 않았다. 앞선 교정값/수거 확인은 유지한다.

## 로컬 최신 현장값 — 2026-10-20 16:33 KST

메인 정상2경로의 상자 수거를 사용자 확인했다. TOP670/SIDE900/추가2500ms, S1 180→0·S2 0→180, V1/V2=220, PWM128·FILTER1ms다. [현재 STATUS](../PROJECT_STATUS.md)·[교정값](HARDWARE_LAYOUT.md)·[실물 기록](HARDWARE_TEST_LOG.md)을 먼저 읽는다. 이번 새 기록은 **로컬 저장만 했고 아직 GitHub에 푸시하지 않았다.** 아래 고정 커밋/이전 미측정 문구는 해당 시점 기록이다.

- 작성 기준: 2026-10-19 23:52 KST. 아래 커밋은 **검토한 자료의 고정 시점**이며 이후 브랜치 HEAD와 다를 수 있다.
- 집에서 "최신 GitHub 진행 내용 확인해봐", "집에서 이어서 하자"라고 요청하면 **이 문서를 먼저 읽고 PROJECT_STATUS.md로 현재 상태를 대조한다.** 이후 범위는 PROJECT_PLAN, 결정은 DECISIONS, 상세 배경은 PROJECT_CONTEXT를 읽는다.
- 공유 이력: [집 인계 PR #3](https://github.com/smlee11-hash/Moble-2nd-Team-Project/pull/3). 실제 main 반영·최종 브랜치 수신 확인은 이 PR의 병합 상태와 마지막 원격 검증 기록에서 확인한다.
- 이번 공유: YOLO 공동 작업·모델 분석·예전 D24 로그 대체 내용을 포함한 최신 문서와 팀원 제출물 검토 현황. 애플리케이션 기능/핀/통신/DB를 새로 확정하지 않는다.
- 팀원의 기능 코드는 각 feature에 남아 있다. **main은 최신 공통 설계/현황·Arduino 시험·인계 문서를 포함하지만 YOLO·Flask·OpenCV/ASP.NET의 고유 소스를 아직 승인 병합한 상태가 아니다.**

## 1. 지금 만드는 것

수동으로 MCP3008 또는 Pi 카메라 모듈1개를 투입하면 Mega가 센서 감지·이송/정지·검사 요청·분류를 관리한다. PC의 TOP YOLO와 MCP 좌우 OpenCV가 검사하고, C++ MFC는 작업·레시피·운전 요청을 관리한다. Pi5의 Flask·DB는 저장·조회·품질 통계/알림을 담당하는 방향이다. 전체 공정의 상태 전이/출력 허용은 Mega 한 곳이 결정한다.

- MCP: TOP 품종/라벨 누락 + LEFT/RIGHT 핀 누락. 카메라 모듈: TOP 품종/렌즈 누락, SIDE NOT_REQUIRED.
- 정상2경로는 메인 서보2개로 품종별 수거. HOLD와 불량3경로는 슈트·보조 벨트·단일 가이드 우선안으로 처리한다. 총3서보이며 상자는 고정한다.
- HOLD는 품질 처분, FAULT는 장비·통신·위치/공정 오류다. 검사 결과·출력 명령·실제 배출·DB/이미지 저장을 구분한다.
- 작업은 아직 정식 전체 AUTO·실시간 검사·MFC·Pi 저장까지 연결된 상태가 아니다.

## 2. 현장 결과와 소프트웨어 검증의 경계

| 항목 | 지금까지 확인 | 집에서 임의로 확정하지 않을 것 |
| --- | --- | --- |
| 메인→보조 | 기존 슈트 설치·실제 제품 전달 사용자 확인 | 두 제품 반복 수량·손상/잔류·전체AUTO 성공 |
| 단일 가이드 | 52° 좌/142° 우 배출·카메라 마찰재 보완 후 배출 사용자 확인 | 최종 실제 신호핀·좌우 불량 매핑·0° 양방향 끝단 경로·장시간 반복 |
| IR2개 | TOP D22·SIDE D24·감지LOW, 제품 검출 사용자 확인 | 신호 계측·정지 정확도·반복/부하 성능 |
| 센서 타이밍 | 사용자는 최신 시험 코드에서 확인한 결과를 기준으로 진행한다고 최신 정정 | 구체적인 지연/PWM·반복 수·위치 오차 수치는 미기록이며 추정값으로 채우지 않음 |
| 시험 코드 | 센서 .ino 기존 Mega컴파일/호스트35그룹, 보조 .ino 두 구성컴파일/유효28그룹·미설정/충돌5구성 각13그룹 기록 | 이번 문서 작업에서 재실행/업로드/장비 운전을 했다는 주장 |
| 예전 개인D24 로그16줄 | 최신 스탑 타이밍 시험으로 대체된 임시 수정 | 미완료 개발/업로드 대기로 다시 올리지 않음 |

현재 사용할 시험은 [센서 타이밍](../arduino/bench/sensor_stop_timing_test/README.md), [보조 단일 가이드](../sorting/bench/aux_guide_manual_test/README.md), 원본 대응/다음 구현은 [조민경 인계](../sorting/CODE_HANDOFF.md)다. 실제 미제공 핀·시간을 과거 예시로 확정하지 않는다.

## 3. 누가 어디까지 공유했는가

검토 시점 main 기준은941a0f3이다. 이후 이번 문서 PR·정상 동기화로 공통 기준이 갱신된다. 브랜치에 추가 푸시가 없다는 것은 담당자의 개인 작업이 없다는 뜻이 아니다.

| 영역·담당 | 제출 자료·검토 기준 | 확인 범위와 남은 일 |
| --- | --- | --- |
| 이성민 MCU/통합 | main의 arduino/·시험/기구 문서 | 벤치와 실제 관찰은 위 표. 정식 전체AUTO·검사/장치/DB 연동 별도 |
| TOP YOLO 이성민·홍석민 공동 | feature/yolo 원본e145fa3, 공통 수신86a3b14 | 데이터·학습 코드·모델 정적 분석 완료. 데이터/경로/독립평가·실시간 검사 보강 |
| 김승환 Flask/DB | feature/flask의 c170a67 | 웹/API·MySQL9테이블 초안·테스트·보고 존재. 이번 독립 검토는 정적 확인이며 팀 규약 차이 해결 전 기능 병합 보류 |
| 조민경 보조 기구 | feature/sorting은 검토 시941a0f3, 공통 인계 코드 존재 | 별도의 추가 기구/코드 푸시는 확인되지 않음. 실제 핀/최종각·0° 경로/반복·준비/비움 근거를 보고받을 것 |
| 양승희 MFC | feature/mfc는 검토 시941a0f3 | 담당 영역에는 안내 README. 별도 구현 제출은 확인되지 않음. 개인 작업을 미진행으로 단정하지 않음 |
| 우지훈 SIDE/수집·추가API 제안 | 검토 중 feature/opencv=8f69fb3 신규 제출 확인 | C++ 측면/상부 수집·ASP.NET API·시험·팀장 검토 문서 존재. 아래6절의 별도 구조/통합 차이를 검토 |

## 4. TOP YOLO — 집에서 논의할 근거

[현재 자료](https://github.com/smlee11-hash/Moble-2nd-Team-Project/tree/feature/yolo/vision/top_yolo) · [학습 코드 고정본](https://github.com/smlee11-hash/Moble-2nd-Team-Project/blob/e145fa3e50dc10c9fb3362c788824fc294356023/vision/top_yolo/train.py) · [코드 구조/공동 작업 README](../vision/top_yolo/README.md) · [라벨링 방법/사진 짝 문제](YOLO_LABELING_GUIDE.md)

사진120장+정답120개 → data.yaml → train.py → best.pt, 별도 내보내기 결과best.onnx가 있다. Python 실행 소스는 train.py1개다. 학습 전 사진/라벨 존재·행5열/클래스0~3 확인, GPU 가능 시GPU0/아니면CPU, YOLO26n·최대50epoch·640·batch4·patience15·seed42다. 현재 스크립트는 새 학습이며 best.pt 이어 학습/실시간 predict/카메라·MFC/MCU 연동/자동export가 없다.

| 클래스 | 의미 | 정답 수 |
| --- | --- | --- |
| mcp_normal | MCP 상부 정상 | 40 |
| mcp_missing | MCP 상부 라벨 누락 | **0** |
| camera_normal | 카메라 모듈 정상 | 40 |
| camera_lens_missing | 렌즈 누락 샘플 | 40 |

박스는 제품 전체 외곽이며 품종+상부 상태를 함께 학습한다. MCP 상부 정상은 좌우 핀·최종 PASS가 아니다. 정상/누락 샘플 정의와 클래스 순서는 두 공동 작업자가 맞춰야 한다. 실제 개별 촬영·라벨링·학습자의 수량은 기록되지 않아 임의 배정하지 않는다.

정적 모델 메타데이터에서 CPU·Ultralytics8.4.182·epoch1~49의49행·저장 mAP50=0.995/mAP50-95=0.9821을 읽었다. ONNX에는640×640·batch1·같은4클래스·내보내기 기록이 있다. **이는 재실행/독립test·실제 공정 정확도 확인이 아니다.** MCP 라벨 누락0장과 높은 저장 지표는 반드시 함께 설명한다.

먼저 논의할 문제:

1. MCP 라벨 누락 샘플 기준·사진/라벨·별도 평가 표본 확보와 공동 세트 분담.
2. train/val의 MCP 사진2장에 대응하는 라벨이 반대 폴더에 있음. 실제 이름은 라벨링 안내에 보존했다.
3. train.py/YAML은 개인 절대 경로이며 모델 내부 데이터 경로도 다름. 실행한 데이터/모델 버전·환경·명령을 맞춰 재현한다.
4. 사진·프레임을 넣고 품종/TOP 항목 결과·점수·inspection_id/모델 버전을 반환하는 검사 호출 기능은 다음 구현이다. 임계값·검사 정책·통신 형식은 아직 확정하지 않는다.

## 5. Flask·DB — 새로 공유된 제출물

[고정 제출 커밋 c170a67](https://github.com/smlee11-hash/Moble-2nd-Team-Project/commit/c170a6781bb2f3059441340db3d4522250e9cc7f) · [현재 코드](https://github.com/smlee11-hash/Moble-2nd-Team-Project/tree/feature/flask/server) · [실행 안내](https://github.com/smlee11-hash/Moble-2nd-Team-Project/blob/c170a6781bb2f3059441340db3d4522250e9cc7f/server/flask_app/README.md) · [담당 작업 보고](https://github.com/smlee11-hash/Moble-2nd-Team-Project/blob/c170a6781bb2f3059441340db3d4522250e9cc7f/server/flask_app/WORK_REPORT.md) · [팀 규약과의 차이](https://github.com/smlee11-hash/Moble-2nd-Team-Project/blob/c170a6781bb2f3059441340db3d4522250e9cc7f/server/flask_app/TEAM_COMPATIBILITY.md)

### 현재 구조와 실제 코드

Flask 앱 생성 → API/웹/관리 Blueprint 등록 → SQLAlchemy로DB 저장·조회 → Waitress 실행 구조다. run.py는 기본127.0.0.1:5000을 사용한다. 설정은 .env.example, 의존성/시험/실행 스크립트와 별도 사용법/API/Postman 문서가 있다. 실제 Pi·장비가 없어도 가상 데이터로 웹·API를 검토할 수 있게 구성한 초안이다.

| 파일·구역 | 구현된 내용 |
| --- | --- |
| app/api.py | 상태/DB 준비, 작업·회차 생성/조회, 검사 저장/조회, 외부 최종 판정 저장·통계 |
| app/dashboard.py + templates/static | 검사 현황·공정 모니터링·이력·불량 분석·알림/조치·설비 이벤트·기준7개 화면 경로, CSV/가상 시나리오 |
| app/management.py | 작업 수정·분류 결과·설비 이벤트·알림 규칙·요청 시 규칙 평가 |
| app/services.py | request_id와 내용 해시로 동일 재전송 재사용/다른 내용409, 회차 기준 통계 |
| app/models.py + database/schema.sql | 9개 업무 테이블과 관계. MySQL 초안이며 팀 전체 최종 DB 선택은 아님 |
| tests/ + 작은 JSON | 자동 시험과 3회차·검사7건 등 임의20행. 실제 운영 DB 덤프가 아님 |

API 저장 흐름은 작업→확정 품종으로 회차 생성→검사 기록→외부 최종 판정→분류/설비 이벤트 기록·조회다. 서버가 MCU를 대신해 검사·모터/서보 공정을 진행시키지 않는다. 주요 경로는 /api/work-orders, /api/passages, /api/inspections, /api/passages/<id>/finalization, /api/sort-results, /api/equipment-events다. 화면은 /와 /operations·/inspections·/analytics·/alerts·/equipment·/criteria다.

| 테이블 | 목적 |
| --- | --- |
| work_orders / passages | 작업 / 이번 통과 회차 |
| inspection_results / defect_details | 카메라별 검사 / 원본 불량 상세 |
| sort_results / equipment_events | 분류 처리 기록 / 설비 이벤트 |
| alert_rules / alerts / alert_actions | 점검 규칙 / 발생 알림 / 관리자 조치 |

### 검증을 누가 무엇까지 했는가

- **담당 작업 보고:** SQLite53 passed/2 skipped, 격리MySQL8.2에서55 passed, 별도Waitress HTTP 저장/최종 판정/통계 확인. 담당자 보고이며 이 인계 작업에서 재실행한 결과가 아니다.
- **이번 독립 확인:** Python30파일 AST 구문 오류0, 모델/SQL의9테이블 명칭 일치, 실제 라우트·검증/최종 판정·재전송·알림 코드와 호환성 문서 대조. 애플리케이션·DB·브라우저·Pi를 실행하지 않았다.
- **미검증/미연결:** 실제 Pi 설치/실행, YOLO/OpenCV·MCU/MFC 수신, 실물 품질/배출·부하·이미지 업로드와 배포 운영. 알림은 평가 요청 API가 있으며 자동 주기 실행은 확인되지 않았다.

### 집에서 먼저 합의할 차이

| 차이 | 현재 코드에서 확인 | 논의할 방향 — 아직 최종 규약 아님 |
| --- | --- | --- |
| TOP 불량 | TOP 검사에 불량 상세가 있으면 거부 | MCP 라벨/카메라 렌즈 누락을 TOP에서 받도록 카탈로그·입력 검증·웹·시험을 함께 맞출 것 |
| 판정/품종/불량 코드 | OK/NG/UNDECIDABLE, RASPBERRY_PI_CAMERA_MODULE, LABEL/PIN/LENS_MISSING | PASS/DEFECT/HOLD·현재3불량과 의미/원본/호환성을 합의. 일괄 문자열 치환으로 확정하지 않음 |
| 회차 시작/ID | 생성 시 품종 필수·서버 정수ID, request_id 재전송 처리 | MCU 감지 시점의 passage·UNKNOWN과 각 ID/부팅 세션·순번 관계 |
| MCP 필수 검사 | 검사1건만 있어도 외부 최종 판정 저장 가능 | 좌우 필수 정보·기한/미검사·불량/최종정상 일관성 검증 |
| 상태·경로 | NOT_REQUIRED 실행 상태가 없고 A/B/C/D/REJECT/HOLD 등 경로 코드 | 미실행/생략/실패와 판정 분리, 정상2+불량3+HOLD 경로 대응 |
| 통계/알림 | 최종 판정 수량 KPI, 회차 포함 여부로 중복을 줄이는 쿼리 | 실제 배출 확인 수량과 분리, 유효 검사 분모·좌우 핀의 같은회차 중복 제외·표본/창/임계값 합의 |

초안의 MySQL 선택과 담당 문서의 ASP.NET Core 대안 언급은 팀 전체 확정 결정이 아니다. MFC 유지 원칙은 그대로이며 새로운 프레임워크/서비스를 이번 작업에서 선택·설치하지 않는다. 현재는 자료 공유/재현 검토 가능 상태와 **그대로 팀 통합에 병합해도 되는 상태**를 구분한다. 보강·검증 후 팀장이 기능 PR 병합을 판단한다.

## 6. OpenCV/C++·ASP.NET — 검토 중 추가로 올라온 제출물

[검토 커밋8f69fb3](https://github.com/smlee11-hash/Moble-2nd-Team-Project/commit/8f69fb34c88f8f639535c5c5273f4b5f3fa000cc) · [현재 비전 코드](https://github.com/smlee11-hash/Moble-2nd-Team-Project/tree/feature/opencv/vision) · [비전 README](https://github.com/smlee11-hash/Moble-2nd-Team-Project/blob/8f69fb34c88f8f639535c5c5273f4b5f3fa000cc/vision/README.md) · [서버 README](https://github.com/smlee11-hash/Moble-2nd-Team-Project/blob/8f69fb34c88f8f639535c5c5273f4b5f3fa000cc/server/README.md) · [통합 검토 요청](https://github.com/smlee11-hash/Moble-2nd-Team-Project/blob/8f69fb34c88f8f639535c5c5273f4b5f3fa000cc/docs/팀장검토_통합방향_20261019.md)

현재 main 대비63파일 변경이며 C++ 소스·독립 ASP.NET API·시험/예제·통합 검토를 포함한다. 개인 문서7개는 공유 대상에서 제외된 상태다. 작성 중 담당자가 제출 이력을 정리해 현재8f69fb3을 기준으로 고정했다. 앞서 검토한 코드와 차이는 공통 결정 문서 정리뿐이며 제외된 개인 자료는 복원하지 않는다.

| 영역 | 제출 코드에서 확인한 내용 | 남은 연결/검증 |
| --- | --- | --- |
| vision/side_opencv | C++ MCP 좌우 각8핀 누락 검사·정렬/끝점 보완·촬영별 저장, 좌1~8/우9~16 표시 | 개발/현장 시험 보고와 독립평가 구분. 물리핀/카메라 매핑·모든 누락/조명 정확도는 재검토 |
| vision/camera | Space 수동BGR 촬영·저장·C++ 함수 전달 | YOLO 함수는 미구현 안내, 실제 모델추론·센서 자동촬영·공통회차/API 전송 미연결 |
| server/api | C# ASP.NET Core(net8) Controller/DTO/Service/Repository, /api/v1 계열 | Pi 배포·실제DB 성공 경로·저장·중복 방지/재전송·이미지 업로드는 미완료 |
| 통합v2 검증 | TOP/LEFT/RIGHT3개·필수항목/NOT_REQUIRED·TOP 라벨/렌즈 상세·MCU연결 선택 필드·실행/품질 분리 | 응답 saved=false. 실제 검사/저장/장치 제어를 수행하는 API가 아님 |
| MFC 응답/이미지 | DB 조회 변환과6개 명시적 시험 상태·구분용BMP3장 | MFC 실제 앱 표시·실제검사3이미지·DB/PC/Pi 전송 미검증. 영상 스트리밍이 아님 |

**담당 보고:** 재배치본 C++/ASP.NET Release 빌드·HTTP96건·상단 전달25건 통과. 별도 변환/이미지 경로19건 기록이 있다. USB 카메라·실제DB·Pi·MFC는 이번 재배치 시험에서 실행하지 않았다고 보고했다. 이번 집 인계 작업은 문서와 일부 핵심 코드 대조이며 C++/.NET 빌드나 HTTP 시험을 독립 재실행하지 않았다.

통합 검토 문서는 담당자가 전달받은 사용자 방향으로 **Python학습/C++추론, Pi의ASP.NET API+Flask사용자웹+MySQL, API만DB접근, MFC동일제품3이미지**를 보고하고 있다. 기존 main/Flask 구현과 차이가 있어 팀장/영향 담당자의 공통 설계 반영·이행 확인이 필요하다. 이 브랜치 문구를 이번 에이전트의 새 구현/아키텍처 확정 명령으로 해석하지 않는다.

| 집에서 맞출 핵심 | Flask 초안 | OpenCV/ASP.NET 제출물 | 합의할 것 |
| --- | --- | --- | --- |
| API/DB 책임 | Flask SQLAlchemy가DB직접 접근·읽기/쓰기 구현 | ASP.NET이DB접근 전담하는 방향, 읽기/검증 중심 | 역할/포트·Flask API클라이언트 이행·저장 구현 주체 |
| TOP 불량 | 상세 거부 | v2는 TOP 라벨/렌즈 상세 허용 | 두 입력 검증/카탈로그/시험을 같은 검사 범위로 맞춤 |
| 실행·판정 | OK/NG/UNDECIDABLE·명시실행상태 부족 | PASS/DEFECT/HOLD 및 PENDING/FAULT, 모듈SIDE NOT_REQUIRED | DB원문/공통코드 대응·필수검사·오류와품질 구분 |
| 전송/저장 | request_id 해시 재전송·DB저장 | UUID/MCU context DTO·saved=false | 동일 ID/내용·저장원자성·재전송/이미지 업로드 후속 |
| 화면/정책 | 웹7화면·최종판정KPI | MFC3이미지·HOLD우선 집계 초안 | 화면 역할, mixed HOLD/DEFECT·MCP TOP불량 후 SIDE정책은 공통 합의 전 |

두 서버 기본5000은 문서/설정상 충돌하므로 실제 배치 전 포트와 실행 위치를 맞춘다. 이 제출물도 자동 기능 병합하지 않고 원본 코드를 보존한 검토 대상으로 공유한다. 실제 Pi의IP/계정은 브랜치 자료와 현장 확인을 따르며 개인 접속 정보를 이 인계 문서에 복제하지 않는다.

## 7. 집에서 논의를 시작하는 순서

1. 이 문서의 팀원 제출 현황과 각 고정 커밋/WORK_REPORT를 읽고 무엇이 코드·담당 보고·독립 검토·실물 관찰인지 구분한다.
2. YOLO: 공동 샘플 정의·MCP 라벨 누락 보강·짝/경로 정리·평가를 의논한다.
3. Flask와OpenCV/ASP.NET: API/DB단독접근·C++추론·MFC3이미지 방향의 공통 반영부터 확인하고 TOP 불량·필수검사·회차/코드/경로·저장책임을 맞춘다. 각 초안을 전체 통합 완료로 가정하지 않는다.
4. 공통: COM 단일 소유자·PC 검사 호출·MCU 회차/기한·불확실/실행실패 처리·DB/이미지 저장 경계를 합의한다.
5. 다른 담당은 본인 feature에 코드/실행법/검증과 미검증을 올리고 보고한다. 아직 제출되지 않은 개인 작업의 완료/미완료를 추정하지 않는다.

개발/촬영 분담이나 코드 변경은 집에서 다음 요청 범위를 정한 후 진행한다. 팀원에게 대신 메시지를 보내거나 기능 PR을 자동 병합하는 절차가 아니다. 팀원 commit/push·보고 → 팀장 검토/수정 요청 → 팀장 PR·merge commit 원칙은 유지한다.

## 8. 자료 접근·제외·동기화

- main 문서만으로 목적·현재 현황·분석 근거·검토할 차이를 읽을 수 있다. 실제 팀원 소스는 위 각 feature/고정 커밋 링크에 있다. main만 clone했다고 그 고유 소스까지 들어오는 것은 아니다.
- 이번 사용자 요청은 현재 문서 commit/push·main 반영과6개 feature 최신화를 허용한다. 정상merge/fast-forward로 팀원 고유 커밋을 보존한다. 강제push·브랜치삭제·기존 개인 저장소 변경은 하지 않는다.
- 원격 동기화는 각자 PC의 미커밋 작업을 바꾸지 않는다. 본인 변경을 보존/커밋한 뒤 본인 브랜치에서 fetch·pull하고 분기/충돌은 협의한다.
- 참고 원본PDF/영상·tmp ZIP/연습사진/메타데이터 사본·환경·빌드·운영DB·비밀정보는 로컬 제외 자료다. 필요한 사실/한계는 이 문서와 README에 남겼다.
- 로컬LabelImg 연습3장은 기존 자료 사본이며 새 학습 표본으로 중복 추가하지 않는다. 새 라벨 저장은 확인되지 않았다.
- GitHub Private 저장소에 접근할 수 있는 환경에서 이 자료를 이용한다. 집의 계정/클라우드 연결·실행 환경이 자동 인증/설치됐다는 뜻은 아니다.
