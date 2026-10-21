# Arduino 시험 인계 — arduino_test

갱신: 2026-10-21 16:02 KST. **현재 실물에 업로드한 INT-02 통합본과 미해결 문제를 전달하는 시험 브랜치다. 정상 수거까지 검증된 완성본이 아니다.**

로컬에서 처음 받거나 최신 내용을 갱신할 때는 **[Clone·Pull·Arduino 사용 방법](docs/GETTING_STARTED.md)**을 먼저 읽어야 됨.

## 1. 현재 어디까지 했는가

- Mega1대가 메인·보조 공정과 장비를 제어한다. 실제 AI 대신 시리얼 TEST 판정을 사용하는 하드웨어 통합 시험 단계다.
- 기존 메인 단독 코드의 정상 카메라/MCP 실물 성공 이력은 보존한다. **새 통합본에서 정상2종 수거 재검증은 완료되지 않았다.**
- 통합본을 Mega COM4에 업로드해53,292bytes 기록 검증, v0.1 부팅, STATUS/LINK_STATUS와 STOP/HALT 응답을 확인했다. COM4는 현재 시험PC 값이다.
- 실제 로그에서 TOP 감지→5ms 필터→회차1 생성→670ms 뒤 출력OFF를 확인했다. 전압·물리 정지 오차·상자 도착은 별도 관측이다.
- 실제 오류는 **UNEXPECTED_SIDE_BEFORE_SIDE_MOVE**였다. 이미 FAULT라서 TEST CAM_PASS가 거절됐다.
- 사용자는 별도로 **S1이 배출하러 움직이다 중간에 멈춰 제품을 끝까지 못 밀고 복귀도 못 하는 현상**을 보고했다. 해당 시도의 최신 HALT 원문은 미확보다. 막대가TOP 센서에 걸리는 경우를 특히 강조했다.
- 코드상 TOP 재감지나 SIDE 조기 감지는 S1의 배출/복귀도 중단시킨다. 이 문제는 **아직 수정하지 않았다.** 모의 재현과 실물 원인 확정은 구분해야 한다.
- 통합47그룹·기존 메인96그룹 통과는 장비 없는 시험이다. 이것이 센서·막대·제품이 얽힌 실제 동작의 성공을 뜻하지 않는다.

## 2. 읽을 순서

1. 이 파일: 현재 상태, 코드 구조, 문제, 남은 작업.
2. [실제 결과와 원문 증거](docs/ARDUINO_TEST_RESULTS_20261021.md).
3. [전체 시험 순서와 명령](docs/INT02_HARDWARE_TEST_GUIDE.md).
4. [통합 코드 사용법](arduino/integration/main_aux_sorting/README.md).
5. [원본 재사용·조민경 전달 보고](docs/MAIN_AUX_INTEGRATION_REVIEW_20261021.md), [상세 변경 기록](docs/INTEGRATION_CHANGELOG.md).

## 3. 코드 구조와 책임

| 위치 | 역할 / 읽을 부분 |
| --- | --- |
| arduino/integration/main_aux_sorting/main_aux_sorting.ino | 실제 업로드 대상. 전역 setup/loop 각1개 |
| 같은 폴더 MainAuxController.cpp/.h | 원본 직접 포함, 공통Serial, 메인 소유 전달 하위상태, STOP/FAULT·비움 연결 |
| 같은 폴더 Settings.h | TOP/SIDE 전달시간·불량 경로의 초기값. 아직0/UNSET·-1/UNSET |
| 같은 폴더 compile.ps1 | 원본 참조 경로를 지정하는 컴파일 전용 helper. 업로드 안 함 |
| arduino/bench/main_sorting_test/main_sorting_test.ino | 메인 원본v1.4. 센서/FSM/검사·회차/정상S1·S2/정지·기한·수동교정 |
| sorting/bench/aux_sensorless_main_bridge_D11/ | 조민경 보조 원본 .ino와 AuxConveyor.h의 2파일. 준비/출력/8초 종료/취소/작업자 비움 |
| tests/bench/main_sorting/ | 기존 메인96그룹과 장비 스텁 |
| tests/integration/main_aux_sorting/ | 통합47그룹 및 센서/서보 문제 재현CPP |

두 원본을 MainCore/AuxCore 이름 공간 안에서 직접 참조한다. 알고리즘을 복사하거나 새로 작성하지 않았다. 각 원본 setup은 초기화 helper로 호출하고 loop는 호출하지 않는다. 통합층이 메인serviceControl과 보조auxUpdate를 주기적으로 호출한다. 메인이 유일한 전체 공정 결정자이고, 보조는 자기 장치 순서만 관리한다.

메인setup→보조setup 순서다. 메인의 D5/D6/D10 LOW 초기화 뒤 보조가 D5/D6/D11을 맡는다. 부팅 시 자동 attach/왕복/벨트 구동은 없다. 공통RX 하나에서 메인 parser와 통합 명령을 처리하며, 양쪽 로그는 완전한 줄 단위로 공유 전송한다. 검사 결과는 session/passage/request와 대조한다.

## 4. 핀·전원·유지할 설정

| 장치 | 코드 핀/설정 |
| --- | --- |
| 메인 드라이버 A-1A/A-1B | D2/D3, 단방향, PWM128 |
| 보조 드라이버 A-1A/A-1B | D5/D6, 불량-192/HOLD+192 |
| TOP / SIDE IR | D22/D24, LOW감지, FILTER5ms·CLEAR100ms |
| 메인 S1 | D12, HOME180°→EJECT0°→HOME180°, 명령 변화율220°/s |
| 메인 S2 | D13, HOME0°→EJECT180°→HOME0°, 명령 변화율220°/s |
| 보조 가이드 | D11, 중앙5°/좌60°/우160°, 명령 변화율60°/s |
| 정지/추가이송 | TOP670ms/SIDE900ms/정상MCP 추가2500ms |
| 보조 시간 | 가이드 안정화400ms·모터 실제 출력부터8초 |
| 제한 | 센서 대기5초·BENCH 검사 대기120초·모터 연속10초·재출력 공백1초 |

사용자가 실제 회로 전체 확인을 보고했다. 센서2개는 Mega5V, 모터는 모터용 외부5V3A, 서보는 별도 외부5V3A이며 공통GND 구성이다. 외부+5V를 Mega5V/다른 전원+5V와 임의로 묶지 않는다. 전류·최대부하 검증은 별도다. 배선 변경은 전체 전원 차단 후 수행한다. 확인된 회로를 다시 미확인으로 되돌리지 말고, 새 현장 작업의 실제 변경 유무를 확인한다.

Servo1.3.0의 Mega Timer5 첫그룹3개와 모터PWM Timer3/4는 정적으로 겹치지 않는다. 실제 파형·장시간 안정성 보장은 아니다. 과거 가이드52°/142°와 이번 조민경 제출값5°/60°/160°를 혼동하지 않는다.

## 5. 공정 흐름

- START는 메인 벨트를 먼저 구동해 WAIT_PRODUCT/INPUT_ALLOWED1이 된다.5초 안에 제품1개를 수동 투입한다. TOP 유효LOW→회차 생성→670ms→출력 정지→300ms 안정화→WAIT_TOP_RESULT/INSPECT VIEW=TOP.
- 카메라 정상: TEST CAM_PASS→S1 배출(EJECT_OUT)→안정화/유지→복귀(EJECT_HOME)→안정화→WAIT_CLEAR. 보조는 자동 구동하지 않는다.
- MCP 정상: TEST MCP_PASS→SIDE 이동/감지/900ms 정지/안정화→WAIT_SIDE_RESULT→TEST SIDE_PASS→2500ms 추가 이송→S2 배출/복귀→WAIT_CLEAR.
- 불량/HOLD: WAIT_AUX_READY→출발점·시간·매핑 확인→mainAuxOnClassified/auxPrepare→준비/안정화→auxStart1회→실제 보조PWM 확인→메인 전달→메인 구간 종료→보조 종료→WAIT_OPERATOR_EMPTY.
- 보조8초는 선구동부터 흐르므로 메인 재출발 대기·전달시간도 포함한다. 제품 도착을 자동 감지하거나8초를 재시작하지 않는다. 시간 부족 시 원본을 바꾸기 전에 측정과 최소 변경안을 보고해야 한다.
- 보조 완료는 출력 종료다. 실제 경로가 비었음을 확인한 뒤 VERIFYEMPTY→CLEAR가 필요하다. 정상 메인만 끝난 경우는 경로·센서 비움 확인 후 CLEAR를 사용한다.

## 6. 먼저 해결할 서보·센서 충돌

원본 serviceControl은 처리 회차 중 TOP sequence가 새로 증가하면(제품 대기 제외) UNEXPECTED_TOP_REENTRY로 FAULT를 만든다. TOP 처리 및 카메라 S1 배출·유지·복귀·안정화 중 새SIDE 감지가 생기면 UNEXPECTED_SIDE_BEFORE_SIDE_MOVE다. halt→freezeAxes는 moving=false, target=현재 소프트웨어output으로 고정한다.

따라서 다음 상황은 **복귀뿐 아니라 배출 도중에도** 발생할 수 있다.

> 제품이 TOP에서 빠짐 → 필터를 통과한 HIGH → 막대가 TOP에 다시 잡혀 LOW → 새 제품 재투입으로 판단 → FAULT → S1이0°에 도달하기 전 중간 명령 각도에 멈춤 → 제품 배출 미완료·복귀도 취소

카메라부터 막대까지 TOP이 계속 LOW이면 새감지가 아니므로 이 TOP 재진입 조건만으로는 FAULT가 나지 않는다. 필터는5ms다. 정상 서보 동작의 감지와 실제 추가 투입을 구분해야 한다.

해야 할 일:

1. TEST 수락·STATE EJECT_OUT/EJECT_HOME·센서LOW/HIGH·HALT를 같은 영상/로그로 확보해야 됨.
2. 막대가 TOP/SIDE 중 어느 감지 영역을 지나는지, 배출 도중인지 복귀 도중인지 확인해야 됨.
3. 실물 원인을 확인한 뒤 센서 시야/배치 또는 품종·배출 단계에 맞춘 감시 조건의 최소 수정안을 보고해야 됨.
4. 센서 감시/FAULT를 통째로 끄거나 무조건 HOME으로 복귀시키면 안 됨. 실제 추가 투입·통신/시간 초과·위치 불명 정지와 명시 복구는 유지해야 됨.
5. 검토/승인 후 수정했다면 파일·이유·전후 차이·원본 변경 여부를 기록하고 컴파일/회귀/실물 재시험해야 됨. 기준 펌웨어는 아직 수정하지 않았음.

실제로 받은 FAULT는 SIDE 조기 감지다. TOP 막대 접촉은 사용자가 강조한 상황/질문이며, 해당 TOP 재진입HALT 원문은 아직 미수신이다. 모의 재현을 실물 원인 확정으로 쓰지 않는다.

## 7. 빌드·업로드·기본 조작

이 시험 브랜치의 전체 폴더 구성이 필요하고 현재 helper는 공백 없는 체크아웃 경로를 요구한다. 통합.ino만 복사하거나 IDE 기본 검증 버튼만 사용하면 원본 include 경로를 못 찾는다. 기존 Arduino CLI/AVR1.8.8/Servo1.3.0으로 검증했다.

저장소 루트 PowerShell에서 컴파일만:

```powershell
$buildDir = Join-Path $env:TEMP 'arduino-test-mega'
& .\arduino\integration\main_aux_sorting\compile.ps1 -BuildPath $buildDir
```

현장 담당자가 업로드를 시작하기로 한 뒤에만, 구동부 외부전원 분리/USB유지·MFC/시리얼모니터 종료·실제COM 확인 후:

```powershell
$cli = Join-Path $env:LOCALAPPDATA 'Programs\Arduino IDE\resources\app\lib\backend\resources\arduino-cli.exe'
& $cli upload --fqbn arduino:avr:mega --port COM4 --input-file (Join-Path $buildDir 'main_aux_sorting.ino.hex') --verify .\arduino\integration\main_aux_sorting
```

COM4는 현재PC 값이며 다른PC에서는 실제 값으로 바꾼다. 일반HEX 업로드이며 부트로더 굽기는 아니다. 기존 정상 메인/보조 원본은 저장소에 보존되어 필요시 현장 판단 후 별도 스케치로 복원할 수 있다.

시리얼115200/Newline, 한 줄씩 상태를 보고 입력한다. MFC/다른 시리얼 프로그램과 포트를 동시에 열지 않는다. STATUS/LINK_STATUS는 조회, STOP/!는 양쪽 출력·예약 취소, DETACH는3서보 신호도 해제한다. 신호 해제 시 유지 토크가 사라질 수 있다.

FAULT/STOP 복구는 실제 구동 정지·제품/슈트 정리·센서 비움 확인 후:

```text
VERIFYEMPTY
RESUME
CLEAR
```

이후 필요시 HOME1 완료→HOME2 완료→HOME_READY1 확인 후 새START다. 복구만으로 자동 재개하지 않는다. TIMEOUT/FAULT 후에는 검사 대기가 아니므로 TEST를 반복해도 거부된다.

## 8. 남은 시험 우선순위

| 순서 | 해야 할 일 | 완료 근거 |
| --- | --- | --- |
| 1 | S1 배출/복귀 중 센서 감지 충돌 원인 확인·최소안 검토 | STATE·센서·HALT·영상이 같은 시점으로 연결됨 |
| 2 | 통합 정상 카메라 S1 재시험 | 정상 상자 도착·180→0→180 완료·보조 무동작 |
| 3 | 통합 정상 MCP S2 재시험 | TOP/SIDE 정지·추가2500ms·S2 0→180→0·상자 도착 |
| 4 | TOP/SIDE→보조 시간 각각 실측 | 출발점별 연속 이송·PWM/제품/시작·도착 기록 |
| 5 | 불량1종의 임시 경로 선택 후 분류 | 준비→실제PWM→전달→상자 도착→종료·비움 |
| 6 | 메인/보조/예약 대기 중 STOP | 물리 정지·출력/예약0·추가 서보 명령 없음·자동 재기동 금지 |
| 7 | 오류/추가 투입/통신 기한·복구 | FAULT/HOLD 구분·비움 전 차단·명시 재개 |
| 후속 | 나머지 불량2종/HOLD 반복·장시간/전원/스택 | 횟수·성공/실패·손상/잔류·반복성 기록 |

TOP/SIDE 전달시간은0/UNSET, 불량3코드↔LEFT/RIGHT/END는-1/UNSET이다. HOLD만 원본AUX_HOLD를 유지한다. LABEL_POLICY/CHOOSE는 명시 벤치 선택이며 MCP 라벨불량 후SIDE·복수불량 우선순위는 미정이다.

수동 측정TOP/SIDE/MOVE2와 전체START/TEST를 구분한다. **MOVE2 숫자는 정상MCP 추가 이송 설정도 바꾸므로 측정 후 SET_MOVE2 2500으로 복원해야 한다.** 조각 이동의 합을 연속 전달시간으로 확정하지 않는다. 전체 명령과 단계는 연결된 시험표에 있다.

## 9. 기록·Git·범위

시험ID·펌웨어/설정·실제 명령·Arduino원문·물리 동작·성공/실패/미실행/확인불가·후속 담당을 남겨야 됨. 출력0/서보 명령 도달/8초 종료와 물리 정지/수거/비움/DB저장은 각각 다름. 확인하지 않은 항목을 완료로 기록하면 안 됨.

이 브랜치의 현재 파일 구성은 통합 시험 코드·직접 의존하는 메인/보조 원본·모의 시험·시험 인계 문서뿐이다. MFC/비전/서버/일반 프로젝트 문서는 제외했다. 기존 커밋 이력을 지우지 않는 후속 정리 커밋이므로 과거 이력에는 전체 프로젝트 파일이 남아 있다. main과 다른 담당 브랜치·로컬 작업은 유지한다. AI호출·MFC/서버 연결·DB저장을 여기서 구현하지 않는다.

**이 브랜치 전체를 main에 병합하면 제외한 파일의 삭제가 main에 반영될 수 있으므로 그대로 병합하면 안 됨.** 시험 후 필요한 코드와 기록만 팀장이 검토해서 별도 반영해야 됨.

담당자는 arduino_test에 수정/시험 기록을 commit/push·보고하고, 팀장은 검토/수정요청·PR/main병합을 담당하는 운영을 유지한다. 이번 요청은 시험 인계 브랜치 생성/게시이며 PR/main병합·팀원 메시지 송신 승인이 아니다. 새 현장 작업은 그때의 사용자 지시를 따른다.
