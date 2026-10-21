# INT-02 실제 하드웨어 전체 시험표

## 인계 시점의 우선 문제

최신 결과는 [실제시험기록](ARDUINO_TEST_RESULTS_20261021.md)과 [전체인계](../ARDUINO_TEST_HANDOFF.md)를 먼저 읽는다. STATUS/STOP 응답과 TOP670ms 로그까지 확인했지만, 정상 카메라 시험은 SIDE 조기FAULT 및 S1 배출 중단으로 완료되지 않았다. 서보 막대의 TOP/SIDE 감지가 배출 도중에도 공정을 정지시킬 수 있어 원인 확인/최소 수정안 검토를 먼저 해야 한다. 아래 전체 절차는 아직 전부 통과한 기록이 아니다.

작성: 2026-10-21 14:22 KST. 사용자가 전체 시험 순서·명령을 한 번에 받아 직접 진행하고, 실패/공동 측정만 에이전트와 진행하는 방식으로 변경했다. 아래 명령은 사용자 실행용 안내다. 에이전트의 자동 송신·재업로드·코드 변경·Git 게시 승인이 아니다.

## 현재 확인 / 아직 미확인

- 확인: Mega COM4 업로드/53,292bytes 기록 검증, 사용자 회로 전체 점검, 센서2개 Mega5V·서보/모터 각 전용전원, 통합 v0.1 시작 도움말 및 TOP/SIDE LOW=0 메시지.
- 부팅 첫 줄 앞에 동일 문구 일부가 겹친 이력1회가 있다. 원인은 미확정이며 이를 펌웨어 오류/재부팅 반복으로 단정하지 않는다.
- 확인추가: STATUS/LINK_STATUS 및STOP/HALT응답, TOP회차1·670ms출력OFF. 미완료: 정상2종수거·실제구동중물리STOP·전달시간/불량경로·수거. 원문은위최신기록을따른다.
- 기본값: BENCH/BENCH_LOCAL, TOP670/SIDE900/MCP추가2500ms, PWM128/FILTER5, S1 HOME180/EJECT0·S2 HOME0/EJECT180/명령속도220. 보조 D11·중앙5/좌60/우160·불량-192/HOLD+192·8초/명령속도60 유지.
- 시리얼 COM4 / 115200 / Newline, MFC는 종료. 명령은 한 줄씩 보내고 동작/대기 상태가 바뀐 뒤 다음 줄을 보낸다. 여러 운전 명령을 묶어 붙여넣지 않는다.

## 1. H01-03 — 전원 분리 상태에서 STATUS와 STOP 응답

아직 모터/서보 외부전원을 분리한 상태에서 각각 입력한다.

```text
STATUS
LINK_STATUS
STOP
```

초기 STATUS 기대값: STATE=IDLE, MODE=BENCH, MAIN_PWM=0, LINK_AUX PWM=0/PENDING=0, 전달시간TOP/SIDE=0(UNSET), MAP_LABEL/PIN/LENS=-1(UNSET). S1/S2 신호OFF·HOME_READY=0은 부팅 직후 정상이다. 빈 센서는 TOP_CLEAR=1/SIDE_CLEAR=1이어야 한다. LOW=0 로그만으로 CLEAR=1을 대신 판정하지 않는다.

STOP 후 HALT REASON=USER_STOP·메인 STOPPED·보조 CANCELLED/STOP_LATCH=1·양쪽 출력0 확인. 이 시험은 전원이 분리돼 있으므로 물리 구동 중 정지 성공으로 기록하지 않는다.

제품/슈트가 비었음을 실제 확인한 뒤 복구:

```text
VERIFYEMPTY
RESUME
CLEAR
```

자동 재출발이 없어야 한다. 상태가 맞지 않으면 STATUS/LINK_STATUS를 보내 로그를 보존한다.

## 2. H02-00 — 구동 전원과 메인 HOME 준비

가이드/서보 팔의 이동 범위에 손·제품·배선이 없는지 보고, 실제 이상 시 바로 분리할 외부전원 커넥터를 확보한다. 고정/배선 변경은 전원 차단 상태에서만 수행한다. 사용자가 모터용·서보용 전원을 연결한다. 전원 인가만으로 벨트가 돌면 다음 시험을 중단한다.

```text
HOME1
```

S1이180°로 가는지 보고 움직임이 끝난 뒤:

```text
HOME2
```

S2가0°로 가는지 보고 1초 이상 기다린 뒤:

```text
STATUS
```

S1/S2 HOME_READY=1·센서CLEAR=1을 확인한다. 첫 attach에서는 실제 출발 각도를 모르므로 첫 이동에 속도 제한이 보장되지 않는다. 보조 가이드/벨트는 이 단계에서 자동 동작하지 않아야 한다.

## 3. H02-01 — 정상 카메라 S1 수거

```text
START
```

메인 벨트가 먼저 움직인다. INPUT_ALLOWED=1 이후5초 안에 카메라 모듈1개 투입. TOP 감지→670ms 뒤 출력OFF→안정화300ms→WAIT_TOP_RESULT 또는 INSPECT ... VIEW=TOP을 기다린다.

```text
TEST CAM_PASS
```

S1 180→0°로 제품을 카메라 정상 상자에 배출→S1 180° 복귀. 보조 모터/가이드는 움직이지 않아야 한다. MAIN_SEQUENCE_DONE과 WAIT_CLEAR를 확인하되 실제 상자 도착은 눈으로 따로 확인한다.

센서/벨트가 비고 팔 복귀가 끝난 뒤:

```text
CLEAR
```

정상 경로에서는 VERIFYEMPTY/RESUME을 매번 입력할 필요가 없다. STOP/FAULT를 거친 경우는 공통 복구 절차를 사용한다.

## 4. H02-02 — 정상 MCP S2 수거

```text
START
```

INPUT_ALLOWED=1 이후5초 안에 MCP1개 투입. TOP 정지/검사 요청을 기다린 뒤:

```text
TEST MCP_PASS
```

자동 재출발→SIDE 감지→900ms 뒤 출력OFF→안정화→WAIT_SIDE_RESULT 또는 INSPECT ... VIEW=SIDE_LEFT_RIGHT를 기다린 뒤:

```text
TEST SIDE_PASS
```

메인이 다시 출발해서 실제 출력 시작 기준2500ms 이동→정지→S2 0→180° 배출→S2 0° 복귀가 예상 동작이다. MCP 정상 상자 도착·S1 불필요 동작 없음·보조 무동작을 확인한다.

```text
CLEAR
```

## 5. H04-01 — 메인 구동 중 STOP

제품 없이 시험한다.

```text
START
```

메인이 돌면5초 센서 기한 전에(예:1초 후):

```text
STOP
```

실제 벨트 정지와 로그 출력0을 각각 확인한다. 새 명령 없이10초 이상 기다려 재출발/서보 추가 명령이 없는지 확인한다. 멈추지 않으면 외부전원을 차단한다.

```text
LINK_STATUS
STATUS
```

양쪽 PWM0·보조PENDING0·STOP_LATCH1을 확인한다. 경로를 확인/정리한 뒤:

```text
VERIFYEMPTY
RESUME
CLEAR
```

복구만으로 모터가 돌면 실패다. 이후 HOME_READY가0이면 HOME1/HOME2를 순서대로 다시 준비한다.

## 6. H03-00 — TOP/SIDE에서 보조까지의 전달시간 측정

이 단계는 아직 값이 없으므로 측정/로그를 공유하면서 정한다. 임의500/1000ms를 확정값으로 넣지 않는다. 정상 시험을 마친 IDLE·보조 준비상태에서 사용한다.

TOP 출발 위치를 만들려면 `TOP`을 입력하고 제품을 투입한다. TOP 감지/670ms 보정 뒤 멈춘다. SIDE 출발 위치는 `SIDE`를 입력하고 제품을 투입해 SIDE 감지/900ms 보정 뒤 멈춘다. 두 출발점은 따로 측정한다. TOP/SIDE는 수동 위치 교정이며 검사나 서보 자동 배출을 하지 않는다.

정지한 제품을 짧게 더 움직이는 명령:

```text
MOVE2 200
```

200ms는 조작 예시이며 실물 채택값이 아니다. 움직임을 보고 짧은 값으로 접근한다. 이때 보조 벨트는 자동으로 돌지 않는다. 슈트/보조에 남은 제품은 구동을 멈추고 정리한다. 작은 이동 여러 번의 합은 가감속/미끄러짐 때문에 연속 전달시간과 같다고 확정하지 않는다.

후보값이 생기면 제품을 다시 동일 TOP 또는 SIDE 정지 위치에 만든 뒤 `MOVE2 후보밀리초`를1회 실행하여 연속 이송으로 검증한다. 숫자만 실제 측정 후보로 치환하며 글자를 그대로 입력하지 않는다. 허용0..5000ms. TOP와SIDE의 이동거리/시간을 혼용하지 않는다.

**MOVE2 숫자는 기존 정상 MCP의 SET_MOVE2도 바꾼다. 측정 종료 후 반드시 복원:**

```text
SET_MOVE2 2500
STATUS
```

측정/합의 후 정지 상태에서 `SET_TRANSFER_TOP 측정밀리초`, `SET_TRANSFER_SIDE 측정밀리초`를 각각 입력한다. 실제 측정하지 않은 쪽은0/UNSET으로 남긴다. 첫 대표 불량을TOP에서 시험하면TOP 값만 있으면 된다. 설정 명령은RAM이며 재부팅하면 초기값으로 돌아간다.

## 7. H03-01 — 대표 불량1종 메인→보조 분류

MCP 라벨/복수 불량 정책을 결정하지 않고 시험하기 위해 단일 렌즈 불량 TEST를 우선 후보로 제시한다. 실제 제품/경로 선택은 사용자가 한다. 현재 물리 상자 위치를 보고 LEFT/RIGHT/END 중 한 경로를 선택한다. 예를 들어 끝단을 렌즈 시험 경로로 정한 경우에만:

```text
MAP CAM_LENS_MISSING END
```

LEFT면 같은 명령의 끝을LEFT, RIGHT면RIGHT로 사용한다. 기본은미정이며 예시를 최종 팀 매핑으로 간주하지 않는다. END는원본중앙5°, LEFT60°, RIGHT160°와 불량방향-192를 쓴다. 가이드 이동 범위에 간섭이 없어야 한다. 기존8초/PWM/각도는 변경하지 않는다.

측정한 TOP 전달시간 설정·제품/센서 비움·HOME_READY·IDLE를 확인한 뒤:

```text
START
```

카메라 모듈1개 투입→TOP 검사 대기에서:

```text
TEST CAM_LENS_MISSING
```

예상: 가이드 준비→400ms 안정화→보조 -192 적용→메인 전달→메인 정지→보조8초 종료→WAIT_OPERATOR_EMPTY. S1/S2 정상 배출은 실행하지 않아야 한다.

기록: 보조 PWM시작(AUX_API_PWM_ON AT_MS), 메인 실제 시작(MOTOR_OUTPUT_ON_AT_MS), 제품 보조 도착(육안/영상), 실제 상자 도착(육안/영상), 보조 종료(AUX_API_DONE). 영상 프레임/초시계를 쓰면 관측기준을 함께 기록한다. 보조8초는 보조 PWM부터여서 메인 대기·전달시간이 포함된다. 상자 도착 전에 보조가 꺼지면 성공으로 기록하지 말고 로그/영상을 공유한다.

양쪽 출력이 정지하고 제품이 정리된 뒤 `CLEAR`를 한 번 입력하면, 아직 작업자 비움 확인이 없으므로 거부돼야 한다. 새 제품을 올리지 말고 실제 경로가 비었음을 확인한 뒤:

```text
VERIFYEMPTY
CLEAR
```

자동으로 다시 출발하면 안 된다. 새 START는 별도다. 원본 AUX_PREPARE 로그의 `no AUX outputs in this sketch`는 단독 메인에서 보존된 문구다. 실제 통합 진행은 LINK/보조 PWM 로그로 본다. 이 문구만 보고 보조 미연결로 판정하지 않는다.

## 8. H04-02 — 보조/양쪽 구동 중 STOP과 예약 취소

대표 불량 시험을 한 번 더 준비한다. TEST CAM_LENS_MISSING 뒤 보조/메인 전달이 실제로 진행 중일 때 STOP을 입력한다. 양쪽 동시 구동을 확인하려면 메인 전달이 끝나기 전에 보내야 한다. 메인이 이미 끝난 뒤 STOP이면 보조 정지만 확인한 것으로 기록한다.

```text
STOP
LINK_STATUS
STATUS
```

물리 벨트 정지·양쪽 PWM0·보조 PENDING0·가이드 명령의 추가 진행 없음·10초 이상 자동 재기동 없음을 확인한다. 서보는 마지막 명령 각도의 유지 토크가 남을 수 있으며 즉시 물리 정지를 보증하지 않는다. 비움 확인 전 CLEAR/START가 거부돼야 한다. 경로를 정리한 뒤 VERIFYEMPTY→RESUME→필요시 HOME 준비→CLEAR를 수행한다. 새 START 없이 움직이면 실패다.

예약 취소는 별도 반복에서 보조 준비/메인 재기동 대기 중 STOP을 넣어 확인할 수 있다. 타이밍을 못 잡으면 미실행으로 남기고 함께 진행한다. 이미 구동 중인 정지 성공만으로 예약 취소까지 성공이라고 쓰지 않는다.

## 막힐 때와 보고할 내용

| 메시지/현상 | 대응 |
| --- | --- |
| START_NOT_READY | 다음 READY 줄에서0인 항목 확인. S1/S2_HOME이면 HOME1/2 후 기다림, TOP/SIDE_CLEAR면 감지 상태 확인 |
| AUX_NOT_READY_OR_EMPTY_UNCONFIRMED / stop latch | 제품/기구 확인 후 VERIFYEMPTY→RESUME→CLEAR. 정상 보조 완료만 거쳤다면 VERIFYEMPTY→CLEAR |
| TEST_REQUIRES_CURRENT_INSPECTION_WAIT | TOP/SIDE 검사 대기 이후 해당 TEST 사용. 명령을 한꺼번에 붙여넣지 않음 |
| SENSOR_TIMEOUT / CAL_SENSOR_TIMEOUT | START/TOP/SIDE 후5초 내 감지되지 않음. 제품/검출 확인 후 공통 복구. 임의 기한 변경은 하지 않음 |
| LINK_WAIT_SETTINGS | 해당 출발점 전달시간/불량 매핑 미정. 설정을 결정하기 전 추가 자동 구동 안 함 |
| 전원 인가만으로 구동 / STOP 미작동 / 걸림 | 외부 전원 차단, 명령/로그/실제 동작 공유. 코드 즉시 수정하지 않음 |

각 시험별로 성공/실패/미실행/확인 불가, 입력 명령, 로그, 실제 제품이 간 상자, 복귀·잔류 여부를 보고한다. 우선 보고 예: 정상 카메라/S1 성공; 정상 MCP/S2 성공; 메인 STOP 성공; TOP 전달시간 후보; 렌즈 불량 임시 END 경로 성공/실패; 보조 STOP 성공. 없는 결과는 추정하지 않는다.
