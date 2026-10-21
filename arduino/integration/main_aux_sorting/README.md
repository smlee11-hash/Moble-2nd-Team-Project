# 메인·보조 한 Mega 통합 시험본 — INT-02

2026-10-21 arduino_test 인계본. **컴파일·모의시험과 실물 업로드/부팅은 확인했지만, S1 배출 중단 문제가 남아 정상2종/불량/물리STOP 시험은 완료되지 않았다.** 기존 메인·조민경 보조 원본을 직접 참조하며 두 원본을 대체하거나 수정하지 않는다.

## 파일과 빌드

| 파일 | 역할 |
| --- | --- |
| main_aux_sorting.ino | 전역 setup/loop 각 1개 |
| MainAuxController.cpp / .h | 원본 초기화·주기 호출, 메인 소유 전달 하위상태, 공통 Serial, STOP/복구 연결 |
| Settings.h | TOP/SIDE 전달시간·불량 경로의 미정 초기값 |
| compile.ps1 | 기존 Arduino CLI로 Mega 컴파일만 수행 |

이 폴더만 복사해서는 빌드할 수 없다. **전체 저장소와 원본 두 폴더가 필요하다.** Arduino가 .cpp를 임시 폴더에 복사하므로 IDE의 기본 검증 버튼만으로는 원본 상대 경로를 찾지 못한다. 전역 설정/라이브러리를 변경하지 않고 원래 스케치 경로를 include 경로에 추가하는 아래 스크립트를 사용한다. 현재 스크립트는 공백 없는 저장소 경로를 요구한다.

저장소 루트 PowerShell에서:

```powershell
& .\arduino\integration\main_aux_sorting\compile.ps1
# CLI를 자동으로 못 찾을 때만 기존 실행 파일을 지정:
# & .\arduino\integration\main_aux_sorting\compile.ps1 -CliPath '기존 arduino-cli.exe 절대경로'
```

포트 선택·업로드 기능은 없다. 기존 설치 AVR core 1.8.8 / Servo 1.3.0으로 확인했다. 최종 Mega 빌드: Flash 53,292/253,952 bytes, 전역 SRAM 6,172/8,192 bytes, 잔여 2,020 bytes. 컴파일러의 메모리 여유 경고가 있으며 최대 스택·인터럽트 부하·장시간 안정성은 미검증이다.

## 유지한 원본 기준

- 메인 D2/D3, TOP D22 / SIDE D24 감지 LOW, PWM128, FILTER5ms, TOP670ms / SIDE900ms / 정상 MCP 추가2500ms.
- S1 D12 HOME180°→EJECT0°, S2 D13 HOME0°→EJECT180°, 명령 변화율220°/s. 실제 축 속도 계측값은 아니다.
- 보조 D5/D6, 가이드 D11, 중앙5° / 좌60° / 우160°, 불량-192 / HOLD+192, 보조 실제 PWM 적용부터8초, 명령 변화율60°/s, 준비 안정화400ms. 조민경 원본 그대로다.
- 실물 결선/가이드 방향·각도와 제출값 일치는 다음 장비 시험 전에 확인해야 한다. 과거52°/142° 설정으로 임의 교체하지 않았다.
- 시작 시 모터 출력0·서보 미attach. HOME 명령이나 보조 준비 요청은 사용자가 나중에 명시적으로 시작할 때만 실행한다. 첫 attach의 실제 출발 각도는 알 수 없다.

## 전체 흐름

정상 카메라는 기존 TOP 정지→CAM_PASS→S1 배출, 정상 MCP는 기존 TOP→MCP_PASS→SIDE→SIDE_PASS→2500ms 이송→S2 배출을 그대로 사용한다. 정상 경로에서 보조 가이드/벨트를 자동으로 움직이지 않는다.

불량/HOLD 경로:

1. 메인이 TEST 판정을 받고 WAIT_AUX_READY에 들어간다.
2. 마지막 검사 위치 TOP/SIDE, 해당 전달시간, 해당 불량의 분류 경로를 확인한다. 미정이면 LINK_WAIT_SETTINGS에서 출력 없이 기다린다. 기존 검사 대기 기한은 유지한다.
3. mainAuxOnClassified → auxPrepare로 가이드를 준비하고 기존400ms 안정화를 기다린다.
4. 준비 확인 후 mainAuxOnHandoffEvent → auxStart를 회차당 한 번 호출한다.
5. 보조의 예약 수락만으로 메인을 방출하지 않는다. 실제 보조 PWM 적용을 확인한 뒤 메인의 기존 requestMove/재기동 공백을 거쳐 출발 위치별 시간 동안 이송한다.
6. 메인 구간이 끝나면 WAIT_CLEAR이지만 전체 보조 공정은 계속 처리 중이다. 보조8초 종료를 기다리고 다음 투입/START/CLEAR를 막는다.
7. 작업자가 실제 벨트·슈트·제품 위치를 확인하고 VERIFYEMPTY를 입력해야 한다. 이후 CLEAR→새 START는 각각 명시적으로 수행한다.

**보조8초는 메인 전달 전에 시작한다.** 메인 재기동 대기·전달에 소요된 시간은 보조의 남은 이송시간에서 빠진다. 실제 제품 도착 후 충분한 시간이 남는지 측정해야 한다. 제품 도착부터 다시8초로 바꾸는 것은 이번에 승인된 원본 보존 범위가 아니다.

MAIN_SEQUENCE_DONE은 기존 메인 구간 종료다. LINK_STATUS의 WAIT_OPERATOR_EMPTY를 전체 배출 성공으로 읽으면 안 된다. 타이머 종료·서보 명령 도달은 물리 배출/물리 위치 센서 증거가 아니다.

## 시리얼 명령

115200bps / Newline. 아래는 **향후 사용자가 장비 시험을 시작할 때 사용할 명령 설명**이며 이번 작업에서는 송신하지 않았다.

| 명령 | 동작 / 제한 |
| --- | --- |
| STATUS / LINK_STATUS / HELP | 기존 메인 상태와 통합 전달 상태·미정 설정 확인 |
| HOME1 / HOME2 | 기존 메인 HOME 명령. START 전에 실제 기구 여유를 확인해야 함 |
| START | 기존 메인 START. 센서 감지를 기다리도록 벨트를 구동함. 매 제품 자동 연속 재개는 아님 |
| TEST CAM_PASS / MCP_PASS / SIDE_PASS | 기존 정상 판정 시험 |
| TEST CAM_LENS_MISSING / MCP_LABEL_MISSING | 기존 TOP 불량 판정 시험 |
| TEST LEFT_PIN_MISSING / RIGHT_PIN_MISSING | 기존 SIDE 핀 불량 시험. 최종 경로는 공통 MCP_PIN_MISSING |
| TEST TOP_HOLD / SIDE_HOLD | 기존 검사 불확실 판정. 장비 오류를 HOLD로 바꾸지 않음 |
| SET_TRANSFER_TOP ms | TOP→보조 전달용. 0=UNSET, 최대5000ms |
| SET_TRANSFER_SIDE ms | SIDE→보조 전달용. 0=UNSET, 최대5000ms |
| MAP MCP_LABEL_MISSING LEFT / RIGHT / END / UNSET | 라벨 불량의 RAM 벤치 경로 선택. 공백 기준 마지막 값 하나만 입력 |
| MAP MCP_PIN_MISSING LEFT / RIGHT / END / UNSET | 좌우 핀 불량 공통 경로 선택 |
| MAP CAM_LENS_MISSING LEFT / RIGHT / END / UNSET | 렌즈 불량 경로 선택 |
| LABEL_POLICY DIRECT / SIDE | 기존 벤치 선택. MCP TOP 불량 이후 측면 검사 정책의 최종 합의가 아님 |
| CHOOSE MCP_LABEL_MISSING / MCP_PIN_MISSING | 복수 불량 시 기존 명시 벤치 선택. 자동 우선순위 없음 |
| STOP / ! | 메인·보조 출력/예약 취소, 가이드 명령 변화 중단. 하드웨어 비상정지·즉시 물리 정지 보증은 아님 |
| DETACH | 양쪽 정지 및 서보3개 신호 해제. 유지 토크가 없어질 수 있음 |
| VERIFYEMPTY | 출력 정지 후 실제 비움을 작업자가 확인했다는 신고. 센서 확인을 생성하지 않음 |
| RESUME | 취소 후 VERIFYEMPTY 및 BENCH 정지 조건에서 양쪽 래치 해제. 자동 재출발 없음 |
| CLEAR | 정지/센서/축 및 보조 준비·비움 조건을 만족할 때 기존 회차 정리 |

TOP/SIDE 전달시간과 불량3종 매핑은 기본 미정이다. 값은 Settings.h 또는 위 명령으로 설정하며 RAM 명령은 재시작 시 사라진다. 시험 CPP의 100/200ms·경로 지정은 모의 fixture일 뿐 실물 초기값이 아니다. HOLD는 원본 AUX_HOLD(중앙/+192)만 재사용한다.

외부 AUX_READY·TEST AUX_READY·기존 단일 SET_TRANSFER는 통합본에서 차단한다. 실제 준비 확인과 별도 두 전달시간을 우회하지 못하게 하기 위한 것이다. 단독 원본 스케치의 명령은 바뀌지 않았다. 보조의 단독 apistart/mainhandoff/autoroute 명령은 통합 RX에 공개하지 않는다.

## 오류와 복구

준비/기동 실패·출력 중단·상태 불일치·센서/AI 기한 초과·LIVE heartbeat 단절·추가 TOP 감지·잘못된 회차는 양쪽을 취소하고 FAULT로 남긴다. 보조만 처리 중인 메인 WAIT_CLEAR에서도 추가 투입·LIVE 통신 제한을 유지한다. 기존 FAULT에 STOP을 보내도 정지 상태로 낮추지 않는다.

취소 이후에는 원인/제품/기구 확인 → VERIFYEMPTY → RESUME → 필요한 HOME 재확인 → CLEAR → 새 START 순서다. RESUME/CLEAR만으로 구동하지 않는다. 물리 위치가 불명확하면 제품을 정리한 뒤 다시 시험해야 한다.

## 검증과 다음 확인

- 장비 없는 통합47그룹, 기존 메인96그룹 통과. [시험 범위](../../../tests/integration/main_aux_sorting/README.md), [조민경 전달 보고](../../../docs/MAIN_AUX_INTEGRATION_REVIEW_20261021.md).
- 실물업로드/부팅/조회는확인했다. 정상카메라시험중SIDE조기FAULT 및S1배출중단이보고됐으며완료되지않았다. MCP·보조분류·물리STOP·부하/반복성은아직미완료다. [최신인계](../../../ARDUINO_TEST_HANDOFF.md)를먼저읽는다.
- 먼저 D11/배선·공통GND·전원·제품 간섭을 대조하고 TOP/SIDE 전달시간을 각각 측정해야 한다. 현재0을 임의 시간으로 대체하지 않는다.
- YOLO/OpenCV/MFC 결과 송신·보조 상태 UI·DB 저장은 이번 연결 범위가 아니다. MFC의 기존 조회/STOP 기능과 원본 파일은 보존했다.
